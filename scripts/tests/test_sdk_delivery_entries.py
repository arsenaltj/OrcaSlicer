"""Behavior regressions for CI input preparation and portable source export."""
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import shutil
import stat
import subprocess
import sys
import tarfile
import tempfile
import unittest
from unittest.mock import patch
import zipfile

SCRIPTS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SCRIPTS))


def load(name):
    spec = importlib.util.spec_from_file_location(name, SCRIPTS / (name + '.py'))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


ci = load('prepare_sdk_ci')
exporter = load('package_sdk_source')
flatpak = load('prepare_flatpak_sdk_inputs')


def git(root, *args, data=None):
    return subprocess.check_output(['git', '-C', str(root), '-c', 'user.name=SDK Fixture',
                                    '-c', 'user.email=sdk-fixture@example.invalid', *args], input=data).strip()


class SourceArchiveTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name) / 'source'
        self.root.mkdir()
        git(self.root, 'init', '-q')
        git(self.root, 'config', 'core.autocrlf', 'false')
        git(self.root, 'config', 'core.symlinks', 'false')
        self.script = b'#!/bin/sh\nprintf "sdk-source-entry-ok\\n"\n'
        (self.root / 'build.sh').write_bytes(self.script)
        (self.root / 'notes.txt').write_bytes(b'ordinary source\n')
        git(self.root, 'add', '.')
        git(self.root, 'update-index', '--chmod=+x', 'build.sh')
        git(self.root, 'commit', '-qm', 'source fixture')

    def test_exact_revision_bytes_crc_and_unix_modes(self):
        output = Path(self.temp.name) / 'source.zip'
        revision = exporter.export_source(self.root, output)
        self.assertEqual(revision, git(self.root, 'rev-parse', 'HEAD').decode())
        with zipfile.ZipFile(output) as archive:
            self.assertIsNone(archive.testzip())
            self.assertEqual(archive.read('build.sh'), self.script)
            self.assertEqual(archive.read('notes.txt'), b'ordinary source\n')
            for name, permission in [('build.sh', 0o755), ('notes.txt', 0o644)]:
                info = archive.getinfo(name)
                self.assertEqual(info.create_system, 3)
                self.assertTrue(stat.S_ISREG(info.external_attr >> 16))
                self.assertEqual(stat.S_IMODE(info.external_attr >> 16), permission)

    @unittest.skipUnless(os.name == 'posix' and shutil.which('unzip'), 'Real Unix unzip/exec unavailable')
    def test_unix_extractor_runs_entry_directly(self):
        output = Path(self.temp.name) / 'source.zip'
        exporter.export_source(self.root, output)
        extracted = Path(self.temp.name) / 'unpacked'
        subprocess.run(['unzip', '-q', str(output), '-d', str(extracted)], check=True)
        self.assertEqual(subprocess.check_output([str(extracted / 'build.sh')]), b'sdk-source-entry-ok\n')

    def test_symlink_rejected_before_archive_creation(self):
        (self.root / 'link').write_bytes(b'notes.txt')
        oid = git(self.root, 'hash-object', '-w', '--stdin', data=b'notes.txt').decode()
        git(self.root, 'update-index', '--add', '--cacheinfo', '120000,' + oid + ',link')
        git(self.root, 'commit', '-qm', 'link fixture')
        output = Path(self.temp.name) / 'rejected.zip'
        with self.assertRaisesRegex(ValueError, 'Unsupported source Git mode'):
            exporter.export_source(self.root, output)
        self.assertFalse(output.exists())

    def test_dirty_source_and_dependency_payload_rejected(self):
        (self.root / 'notes.txt').write_text('changed')
        with self.assertRaisesRegex(ValueError, 'Frozen clean'):
            exporter.export_source(self.root, Path(self.temp.name) / 'dirty.zip')
        git(self.root, 'add', '.')
        (self.root / 'deps_src').mkdir()
        (self.root / 'deps_src/header.h').write_text('dependency')
        git(self.root, 'add', '.')
        git(self.root, 'commit', '-qm', 'forbidden dependency')
        output = Path(self.temp.name) / 'rejected.zip'
        with self.assertRaisesRegex(ValueError, 'Source boundary rejected'):
            exporter.export_source(self.root, output)
        self.assertFalse(output.exists())


class CiPreparationTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.base = Path(self.temp.name)
        self.root = self.base / 'source'
        self.root.mkdir()
        (self.root / 'scripts').mkdir()
        shutil.copyfile(SCRIPTS / 'resolve_sdk_dependencies.py', self.root / 'scripts/resolve_sdk_dependencies.py')
        upstream = self.base / 'upstream'
        upstream.mkdir()
        git(upstream, 'init', '-q')
        git(upstream, 'config', 'core.autocrlf', 'false')
        content = {'deps_src/header.h': b'upstream\n', 'deps/GMP/gmp/include/gmp.h': b'windows input\n',
                   'tools/msgfmt.exe': b'tool fixture\n'}
        for name, data in content.items():
            path = upstream / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        git(upstream, 'add', '.')
        git(upstream, 'commit', '-qm', 'pinned inputs')
        patch_data = b'diff --git a/deps_src/header.h b/deps_src/header.h\n--- a/deps_src/header.h\n+++ b/deps_src/header.h\n@@ -1 +1 @@\n-upstream\n+sdk local\n'
        (self.root / 'cmake').mkdir()
        (self.root / 'cmake/local.patch').write_bytes(patch_data)
        def inventory(values):
            return [{'path': n, 'bytes': len(d), 'sha256': hashlib.sha256(d).hexdigest()} for n, d in sorted(values.items())]
        self.lock = {'origin': upstream.as_posix(), 'commit': git(upstream, 'rev-parse', 'HEAD').decode(),
                     'trees': [{'path': p, 'tree': git(upstream, 'rev-parse', 'HEAD:' + p).decode()}
                               for p in ('deps_src', 'deps', 'tools')],
                     'patch': {'path': 'cmake/local.patch', 'sha256': hashlib.sha256(patch_data).hexdigest()},
                     'upstreamFiles': inventory(content),
                     'resolvedFiles': inventory({**content, 'deps_src/header.h': b'sdk local\n'})}
        self.lock_path = self.root / 'cmake/sdk-external-inputs.lock.json'
        self.lock_path.write_text(json.dumps(self.lock), encoding='utf8')

    def test_clean_prepare_all_os_components_and_full_lock_namespace(self):
        real = subprocess.check_output
        for runner, components in [('Linux', 'core'), ('macOS', 'core'), ('Windows', 'core,tools,windows')]:
            with self.subTest(runner=runner), patch.dict(os.environ, {'ORCA_EXTERNAL_DEPS_ROOT': 'untrusted-preseed'}):
                with patch.object(ci.subprocess, 'check_output', wraps=real) as calls:
                    output = ci.prepare(self.root, self.base / 'cache', runner)
                self.assertEqual(json.loads((output / 'resolved-components.json').read_text())['components'], components.split(','))
                digest = hashlib.sha256(self.lock_path.read_bytes()).hexdigest()
                self.assertEqual(output.parent.name, 'sdk-inputs-' + digest + '-' + components.replace(',', '-'))
                argv = calls.call_args_list[0].args[0]
                self.assertEqual(argv[argv.index('--components') + 1], components)
                self.assertNotIn('--git-database', argv)  # A real fixed-origin fetch, not a copied/preseeded tree.
                self.assertEqual((output / 'deps_src/header.h').read_bytes(), b'sdk local\n')
                self.assertEqual((output / 'tools/msgfmt.exe').exists(), runner == 'Windows')

    def test_missing_or_tampered_immutable_cache_rejected(self):
        for variant in ('missing', 'tampered'):
            output = ci.prepare(self.root, self.base / variant, 'Linux')
            file = output / 'deps_src/header.h'
            if variant == 'missing':
                file.unlink()
            else:
                file.write_bytes(b'changed\n')
            with self.assertRaises(subprocess.CalledProcessError):
                ci.prepare(self.root, self.base / variant, 'Linux')

    def test_cli_publishes_only_verified_root_in_clean_environment(self):
        shutil.copyfile(SCRIPTS / 'prepare_sdk_ci.py', self.root / 'scripts/prepare_sdk_ci.py')
        github_env = self.base / 'github-env'
        env = dict(os.environ)
        env.pop('ORCA_EXTERNAL_DEPS_ROOT', None)
        env['RUNNER_TEMP'] = str(self.base / 'runner-temp')
        env['GITHUB_ENV'] = str(github_env)
        output = subprocess.check_output([sys.executable, str(self.root / 'scripts/prepare_sdk_ci.py'),
                                          '--runner-os', 'Linux'], env=env, text=True).strip()
        self.assertEqual(github_env.read_text(), 'ORCA_EXTERNAL_DEPS_ROOT=' + output + '\n')
        self.assertTrue(Path(output).is_dir())

    def test_flatpak_archives_verify_from_actual_isolated_sandbox_layout(self):
        inputs = ci.prepare(self.root, self.base / 'cache', 'Linux')
        (self.root / 'deps').mkdir()
        (self.root / 'deps/CMakeLists.txt').write_text('# recipe\n')
        template = self.root / 'manifest.yml'
        template.write_text('sources:\n  - type: file\n    path: deps.tar\n  - type: file\n    path: __ORCA_SDK_INPUTS_ARCHIVE__\n', encoding='utf8')
        git(self.root, 'init', '-q')
        git(self.root, 'add', '.')
        git(self.root, 'commit', '-qm', 'source recipes')
        output = flatpak.prepare(self.root, inputs, template, self.base / 'scratch/manifest.yml')
        self.assertNotIn('__ORCA_', output.read_text())
        sandbox_source, sandbox_app = self.base / 'sandbox-source', self.base / 'sandbox-app'
        sandbox_source.mkdir()
        sandbox_app.mkdir()
        with tarfile.open(output.parent / 'deps-recipes.tar') as archive:
            names = archive.getnames()
            self.assertIn('cmake/sdk-external-inputs.lock.json', names)
            self.assertIn('scripts/resolve_sdk_dependencies.py', names)
            self.assertIn('deps/CMakeLists.txt', names)
            self.assertFalse(any(n.startswith('deps_src/') for n in names))
            archive.extractall(sandbox_source, filter='data')
        with tarfile.open(output.parent / 'sdk-inputs.tar') as archive:
            self.assertTrue(all(n.startswith('sdk-external-inputs/') for n in archive.getnames()))
            archive.extractall(sandbox_app, filter='data')
        subprocess.run([sys.executable, str(sandbox_source / 'scripts/resolve_sdk_dependencies.py'),
                        '--verify', str(sandbox_app / 'sdk-external-inputs')], check=True)
        (sandbox_app / 'sdk-external-inputs/deps_src/header.h').write_bytes(b'tampered')
        result = subprocess.run([sys.executable, str(sandbox_source / 'scripts/resolve_sdk_dependencies.py'),
                                 '--verify', str(sandbox_app / 'sdk-external-inputs')], capture_output=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn(b'Dependency content differs', result.stderr)

    def test_in_tree_cache_or_unknown_os_rejected(self):
        with self.assertRaisesRegex(ValueError, 'outside'):
            ci.prepare(self.root, self.root / 'cache', 'Linux')
        with self.assertRaisesRegex(ValueError, 'Unsupported runner'):
            ci.prepare(self.root, self.base / 'cache', 'unknown')


if __name__ == '__main__':
    unittest.main()
