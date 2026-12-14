"""Isolated proof-policy negative tests; fixtures do not claim real builds."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from project_build_proof import VERSIONS, layout, input_paths, capture, digest_map, validate, sha


class ProofBindingTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name) / 'repo'
        self.build = self.root / '.tmp/dev/android'
        self.build.mkdir(parents=True)
        self.header = self.root / 'src/orca_mobile_slicing_sdk/include/orca/mobile/slicing_sdk_c.h'
        self.header.parent.mkdir(parents=True)
        self.header.write_text('original header')
        self.source = self.root / 'src/non_dirty.cpp'
        self.source.write_text('original tracked compilation input')
        for d in ('deps', 'deps_src', 'mobile-slicing', 'resources', 'cmake', 'scripts', 'tests', 'Docs/mobile-slicing'):
            (self.root / d).mkdir(parents=True, exist_ok=True)
        for f in ('CMakeLists.txt', 'tools/package_project_geometry_producer.py', 'tools/project_build_proof.py', 'tools/freeze_project_producer.py'):
            p = self.root / f
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text('fixture')
        self.ndk = self.root / 'ndk'
        (self.ndk / 'build/cmake').mkdir(parents=True)
        (self.ndk / 'source.properties').write_text('Pkg.Revision = 28.2.13676358')
        (self.ndk / 'build/cmake/android.toolchain.cmake').write_text('toolchain')
        self.compiler = self.ndk / 'bin/clang.exe'
        self.compiler.parent.mkdir()
        self.compiler.write_text('compiler')
        values = {'CMAKE_HOME_DIRECTORY': str(self.root / 'mobile-slicing'), 'ANDROID_ABI': 'arm64-v8a',
                  'ANDROID_PLATFORM': 'android-24', 'CMAKE_BUILD_TYPE': 'Release',
                  'CMAKE_TOOLCHAIN_FILE': str(self.ndk / 'build/cmake/android.toolchain.cmake'),
                  'CMAKE_MAKE_PROGRAM': str(self.build / 'ninja.exe'), 'CMAKE_COMMAND': str(self.build / 'cmake.exe'),
                  'CMAKE_CACHE_MAJOR_VERSION': '4', 'CMAKE_CACHE_MINOR_VERSION': '4', 'CMAKE_CACHE_PATCH_VERSION': '4'}
        for name in VERSIONS:
            if name == 'android-ndk':
                continue
            d = self.root / 'deps' / name
            d.mkdir(parents=True)
            (d / 'source.h').write_text(name)
            values['ORCA_MOBILE_CGAL_INCLUDE' if name == 'cgal' else 'FETCHCONTENT_SOURCE_DIR_' + name.upper()] = str(d)
        for f in ('build.ninja', 'ninja.exe', 'cmake.exe', *['CMakeFiles/4.4.4/CMake' + n + 'Compiler.cmake' for n in ('ASM', 'C', 'CXX')]):
            p = self.build / f
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text('fixture')
        self.generated_source = self.build / 'generated/MeshParameterization.cpp'
        self.generated_header = self.build / '_deps/expat-build/expat_config.h'
        self.ninja_rules = self.build / 'CMakeFiles/rules.ninja'
        for p in (self.generated_source, self.generated_header, self.ninja_rules):
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text('original generated compiler input')
        (self.build / 'CMakeCache.txt').write_text('\n'.join(k + ':STRING=' + v for k, v in values.items()))
        roots, self.deps, configs, outputs = layout(self.root)
        for f in outputs:
            f.write_text('original output')
        before = capture(input_paths(roots, self.deps, configs))
        rows = []
        for name, d in self.deps.items():
            entries = {str(Path(p).relative_to(d)): h for p, h in before.items() if Path(p).is_relative_to(d)}
            rows.append(dict(name=name, root=str(d), version=VERSIONS[name], fileCount=len(entries), treeSha256=digest_map(entries)))
        self.proof = dict(schemaVersion=3, state='passed', buildExitCode=0, changedInputs=[], before=before,
                          after=copy.deepcopy(before), inputSnapshotSha256=digest_map(before),
                          inputRoots=list(map(str, roots)), buildConfigs=list(map(str, configs)), dependencies=rows,
                          command=[str(configs[-1]), '--build', str(self.build), '--target', 'orca_mobile_slicing_sdk',
                                   'orca_mobile_slicing_json_gate', 'orca_mobile_slicing_session_gate', '--parallel', '1'],
                          outputs={str(p): sha(p) for p in outputs})

    def test_unchanged_complete_fixture_is_accepted(self):
        validate(self.proof, self.root)

    def test_changed_inputs_are_rejected_before_bundle_creation(self):
        for path in (self.header, self.source, self.deps['boost'] / 'source.h',
                     self.build / 'CMakeCache.txt', self.compiler, self.build / 'cmake.exe',
                     self.generated_source, self.generated_header, self.ninja_rules):
            with self.subTest(path=path):
                old = path.read_bytes()
                try:
                    path.write_bytes(old + b'\nchanged')
                    with self.assertRaises(ValueError):
                        validate(self.proof, self.root)
                    out = Path(self.temp.name) / 'output'
                    proof_file = Path(self.temp.name) / 'proof.json'
                    proof_file.write_text(json.dumps(self.proof))
                    cmd = [sys.executable, str(Path(__file__).resolve().parents[1] / 'tools/package_project_geometry_producer.py'),
                           '--root', str(self.root), '--proof', str(proof_file), '--output-parent', str(out),
                           '--host-manifest', str(self.root / 'absent-host.json'), '--readelf', str(self.compiler)]
                    result = subprocess.run(cmd, capture_output=True, text=True)
                    self.assertNotEqual(result.returncode, 0)
                    self.assertIn('PROOF_CURRENT_INPUT_CHANGED', result.stderr)
                    self.assertFalse(out.exists())
                finally:
                    path.write_bytes(old)

    def test_incomplete_tampered_or_wrong_root_proofs_are_rejected(self):
        variants = []
        p = copy.deepcopy(self.proof); p['after'][str(self.header)] = '0' * 64; variants.append(p)
        p = copy.deepcopy(self.proof); p['inputSnapshotSha256'] = '0' * 64; variants.append(p)
        p = copy.deepcopy(self.proof); del p['before'][str(self.header)]; p['after'] = copy.deepcopy(p['before']); p['inputSnapshotSha256'] = digest_map(p['before']); variants.append(p)
        p = copy.deepcopy(self.proof); p['inputRoots'][0] = str(self.root / 'wrong'); variants.append(p)
        p = copy.deepcopy(self.proof); p['dependencies'][0]['root'] = str(self.root / 'wrong'); variants.append(p)
        p = copy.deepcopy(self.proof); p['outputs'] = {str(self.root / 'wrong.so'): '0' * 64}; variants.append(p)
        p = copy.deepcopy(self.proof); p['command'][2] = str(self.root / 'wrong'); variants.append(p)
        p = copy.deepcopy(self.proof); p['dependencies'][0]['treeSha256'] = '0' * 64; variants.append(p)
        p = copy.deepcopy(self.proof); next(r for r in p['dependencies'] if r['name'] == 'android-ndk')['root'] = str(self.root / 'wrong-ndk'); variants.append(p)
        p = copy.deepcopy(self.proof); p['buildExitCode'] = False; variants.append(p)
        p = copy.deepcopy(self.proof); p['outputs'][next(iter(p['outputs']))] = '0' * 64; variants.append(p)
        variants.append({})
        for index, p in enumerate(variants):
            with self.subTest(case=index):
                with self.assertRaises(ValueError):
                    validate(p, self.root)
        missing = self.header.read_bytes()
        self.header.unlink()
        with self.assertRaises(ValueError):
            validate(self.proof, self.root)
        self.header.write_bytes(missing)

    def test_missing_generated_input_is_rejected(self):
        for path in (self.generated_source, self.generated_header, self.ninja_rules):
            with self.subTest(path=path):
                old = path.read_bytes()
                try:
                    path.unlink()
                    with self.assertRaises(ValueError):
                        validate(self.proof, self.root)
                finally:
                    path.write_bytes(old)


if __name__ == '__main__':
    unittest.main()
