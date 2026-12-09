"""Compile the real NSIS association macros and exercise them in a private HKCU tree.

Run on Windows with NSIS_MAKENSIS set to a makensis.exe path (or NSIS on PATH).
CMake and CPack on PATH also exercise the real production hook wiring.
"""

import json
import os
import re
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
import uuid

if os.name == "nt":
    import winreg

ROOT = Path(__file__).resolve().parents[1]
PRODUCT = json.loads((ROOT / "config/product.json").read_text(encoding="utf-8"))["display_name"]
EXE = f"{PRODUCT}.exe"
APP = rf"Applications\{EXE}"
FORMATS = ("obj", "glb", "stl", "3mf")
SUPPORTED_TYPES = tuple(re.findall(r'"(\.[a-z0-9]+)"',
    re.search(r"external_model_extensions\s*\{([^}]+)\}",
              (ROOT / "src/libslic3r/Format/ExternalModelFileTypes.hpp").read_text(encoding="utf-8"))[1]))
MAKENSIS = os.environ.get("NSIS_MAKENSIS") or shutil.which("makensis.exe")
CMAKE = shutil.which("cmake.exe")
CPACK = shutil.which("cpack.exe") or (str(Path(CMAKE).with_name("cpack.exe")) if CMAKE else None)


@unittest.skipUnless(os.name == "nt" and MAKENSIS, "Windows NSIS compiler required")
class AssociationTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix="honor-file-assoc-")
        self.addCleanup(self.temp.cleanup)
        self.directory = Path(self.temp.name)
        self.registry = rf"Software\HonorForgeFileAssociationTest-{uuid.uuid4().hex}"
        self.addCleanup(self.delete_test_registry)
        self.install = self.directory / "测试 安装目录"
        self.install.mkdir()
        (self.install / EXE).touch()
        template = (ROOT / "cmake/WindowsModelFileAssociations.nsh.in").read_text(encoding="utf-8")
        supported = "".join(
            rf'  !insertmacro ${{OP}} ${{ROOT}} ${{HANDLE}} "${{BASE}}" "${{HFA_APP}}\SupportedTypes" "{suffix}" ""' + "\n"
            for suffix in SUPPORTED_TYPES
        )
        (self.directory / "association.nsh").write_text(
            template.replace("@HONOR_PRODUCT_NAME@", PRODUCT).replace("@HONOR_PRODUCT_EXE@", EXE)
            .replace("@HONOR_MODEL_ASSOC_SUPPORTED_TYPES@", supported),
            encoding="utf-8",
        )
        for action in ("Register", "Unregister"):
            nsi = self.directory / f"{action}.nsi"
            nsi.write_text(
                f'''Unicode true
RequestExecutionLevel user
Name "Honor test fixture"
OutFile "{action}.exe"
SilentInstall silent
InstallDir "C:\\HonorFixture"
!include "association.nsh"
Section
  !insertmacro Honor{action}ModelFileAssociations HKCU 0x80000001 "{self.registry}"
  IfErrors 0 +2
  SetErrorLevel 10
SectionEnd
''',
                encoding="utf-8",
            )
            result = subprocess.run([MAKENSIS, "/V2", str(nsi)], cwd=self.directory,
                                    capture_output=True, text=True, timeout=60)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def delete_test_registry(self):
        # The only filesystem/registry cleanup is this run's UUID test namespace.
        def delete(key):
            try:
                with winreg.OpenKey(winreg.HKEY_CURRENT_USER, key, 0,
                                    winreg.KEY_READ | winreg.KEY_WOW64_64KEY) as handle:
                    children = [winreg.EnumKey(handle, i) for i in range(winreg.QueryInfoKey(handle)[0])]
            except FileNotFoundError:
                return
            for child in children:
                delete(key + "\\" + child)
            winreg.DeleteKeyEx(winreg.HKEY_CURRENT_USER, key, winreg.KEY_WOW64_64KEY)
        delete(self.registry)

    def set_value(self, key, name, value, kind=0):
        with winreg.CreateKeyEx(winreg.HKEY_CURRENT_USER, self.registry + "\\" + key, 0,
                                winreg.KEY_WRITE | winreg.KEY_WOW64_64KEY) as handle:
            winreg.SetValueEx(handle, name, 0, kind or winreg.REG_SZ, value)

    def values(self):
        def walk(relative):
            result = {}
            key = self.registry + ("\\" + relative if relative else "")
            try:
                with winreg.OpenKey(winreg.HKEY_CURRENT_USER, key, 0,
                                    winreg.KEY_READ | winreg.KEY_WOW64_64KEY) as handle:
                    children, count, _ = winreg.QueryInfoKey(handle)
                    for index in range(count):
                        name, data, kind = winreg.EnumValue(handle, index)
                        result[(relative, name)] = (data, kind)
                    names = [winreg.EnumKey(handle, index) for index in range(children)]
            except FileNotFoundError:
                return result
            for child in names:
                result.update(walk(relative + "\\" + child if relative else child))
            return result
        return walk("")

    def run_action(self, action, directory=None, expected=0):
        # NSIS /D= consumes the rest of the unquoted Windows command line.
        command = f'"{self.directory / (action + ".exe")}" /D={directory or self.install}'
        result = subprocess.run(command, cwd=self.directory, timeout=30)
        self.assertEqual(result.returncode, expected)

    def expected_values(self, directory=None):
        exe = (directory or self.install) / EXE
        command = f'"{exe}" "%1"'
        values = {
            (APP, "FriendlyAppName"): PRODUCT,
            (APP + r"\shell\open\command", ""): command,
        }
        for suffix in SUPPORTED_TYPES:
            values[(APP + r"\SupportedTypes", suffix)] = ""
        for ext in FORMATS:
            progid = "HonorForgeStudio." + ext.upper()
            values[(progid, "")] = ext.upper() + " 3D Model"
            values[(progid, "FriendlyTypeName")] = ext.upper() + " 3D Model"
            values[(progid + r"\DefaultIcon", "")] = f'"{exe}",0'
            values[(progid + r"\shell\open\command", "")] = command
            values[("." + ext + r"\OpenWithProgids", progid)] = ""
        return {key: (value, winreg.REG_SZ) for key, value in values.items()}

    def test_registration_idempotence_and_uninstall_preserve_other_values(self):
        for ext in FORMATS:
            self.set_value("." + ext, "", "Other.Program")
            self.set_value("." + ext + r"\OpenWithProgids", "Other.Program", "")
        self.set_value(APP, "UnrelatedValue", "preserve")
        before = self.values()
        self.run_action("Register")
        self.assertEqual(self.values(), before | self.expected_values())
        self.run_action("Register")
        self.assertEqual(self.values(), before | self.expected_values())
        self.run_action("Unregister")
        self.assertEqual(self.values(), before)
        self.run_action("Unregister")
        self.assertEqual(self.values(), before)

    def test_install_directory_change_after_owned_uninstall(self):
        other = self.directory / "升级 新目录"
        other.mkdir()
        (other / EXE).touch()
        self.run_action("Register")
        self.run_action("Unregister")
        self.run_action("Register", other)
        self.assertEqual(self.values(), self.expected_values(other))
        self.run_action("Unregister", other)
        self.assertEqual(self.values(), {})

    def test_missing_executable(self):
        self.set_value(".stl", "", "Other.Program")
        before = self.values()
        self.run_action("Register", self.directory / "missing", expected=10)
        self.assertEqual(self.values(), before)

    def test_late_conflict_rolls_back_only_new_values(self):
        # A conflict occurs after the earlier formats have already been written.
        self.set_value(APP + r"\shell\open\command", "", f'"{self.install / EXE}" "%1"')
        self.set_value("HonorForgeStudio.3MF", "FriendlyTypeName", "Do not replace me")
        self.set_value(".glb", "", "Other.Program")
        before = self.values()
        self.run_action("Register", expected=10)
        self.assertEqual(self.values(), before)

    def test_unexpected_registry_type_is_not_overwritten(self):
        self.set_value("HonorForgeStudio.3MF", "FriendlyTypeName", 42, winreg.REG_DWORD)
        before = self.values()
        self.run_action("Register", expected=10)
        self.assertEqual(self.values(), before)

    def test_different_existing_install_is_preserved(self):
        self.run_action("Register")
        before = self.values()
        other = self.directory / "other"
        other.mkdir()
        (other / EXE).touch()
        self.run_action("Register", other, expected=10)
        self.assertEqual(self.values(), before)
        self.run_action("Unregister", other, expected=10)
        self.assertEqual(self.values(), before)

    def test_uninstall_preserves_changed_metadata_and_foreign_candidate(self):
        self.run_action("Register")
        self.set_value("HonorForgeStudio.OBJ", "FriendlyTypeName", "Changed")
        self.set_value(".obj" + r"\OpenWithProgids", "Other.Program", "")
        self.set_value("HonorForgeStudio.GLB" + r"\shell\open\command", "", '"D:\\Other\\App.exe" "%1"')
        before = self.values()
        self.run_action("Unregister", expected=10)
        remaining = {key: value for key, value in before.items()
                     if key[0].startswith("HonorForgeStudio.GLB") or key == (".glb\\OpenWithProgids", "HonorForgeStudio.GLB")}
        remaining[("HonorForgeStudio.OBJ", "FriendlyTypeName")] = ("Changed", winreg.REG_SZ)
        remaining[(".obj\\OpenWithProgids", "Other.Program")] = ("", winreg.REG_SZ)
        self.assertEqual(self.values(), remaining)


@unittest.skipUnless(os.name == "nt" and MAKENSIS and CMAKE and CPACK,
                     "Windows NSIS and CMake/CPack required")
class CPackHookTests(unittest.TestCase):
    def test_actual_cmake_hook_compiles_with_cpack(self):
        # Compile a payload-only fixture using the production CMake include. The
        # resulting HKLM installer is not executed on the registered host.
        with tempfile.TemporaryDirectory(prefix="honor-cpack-hook-") as temporary:
            source = Path(temporary)
            build = source / "build"
            (source / EXE).touch()
            helper = (ROOT / "cmake/WindowsModelFileAssociations.cmake").as_posix()
            (source / "CMakeLists.txt").write_text(f'''cmake_minimum_required(VERSION 3.20)
project(FileAssociationFixture NONE)
set(CMAKE_SIZEOF_VOID_P 8)
set(HONOR_PRODUCT_NAME "{PRODUCT}")
set(HONOR_PRODUCT_EXE "{EXE}")
install(FILES "{EXE}" DESTINATION .)
set(CPACK_PACKAGE_NAME "HonorFileAssociationFixture")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "HonorFileAssociationFixture")
set(CPACK_GENERATOR NSIS)
include("{helper}")
include(CPack)
''', encoding="utf-8")
            env = os.environ | {"PATH": str(Path(MAKENSIS).resolve().parent) + os.pathsep + os.environ["PATH"]}
            for command in ([CMAKE, "-S", str(source), "-B", str(build)],
                            [CPACK, "--config", str(build / "CPackConfig.cmake"), "-G", "NSIS"]):
                result = subprocess.run(command, cwd=source, env=env, capture_output=True,
                                        text=True, timeout=120)
                self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            nsi = next(source.rglob("project.nsi")).read_text(encoding="utf-8-sig", errors="replace")
            self.assertIn("!insertmacro HonorModelAssociationInstallHook", nsi)
            self.assertIn("!insertmacro HonorModelAssociationUninstallHook", nsi)
            self.assertTrue(list(source.glob("HonorFileAssociationFixture*.exe")))


if __name__ == "__main__":
    unittest.main(verbosity=2)
