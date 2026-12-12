"""Small real copy/ZIP tests. No Native build, SDK load, or platform claim."""
from pathlib import Path
import tempfile
import hashlib
import unittest
import zipfile
from package_sdk import safe, copy_exact, zip_exact, exported


def record(path):
    return dict(path=str(path),bytes=path.stat().st_size,sha256=hashlib.sha256(path.read_bytes()).hexdigest())


class PackageTests(unittest.TestCase):
    def test_source_pin_binds_actual_copy_and_zip_payload(self):
        with tempfile.TemporaryDirectory(prefix='sdk-parity-zip-') as directory:
            root=Path(directory);source=root/'source';source.write_bytes(bytes(range(256))*1024)
            expected=record(source);pulse=[]
            copy_exact(expected,root/'copied',lambda:pulse.append(1))
            self.assertEqual((root/'copied').read_bytes(),source.read_bytes())
            zip_exact(root/'source.zip',[('source/data.bin',expected)],lambda:pulse.append(1))
            with zipfile.ZipFile(root/'source.zip') as archive:
                self.assertEqual(archive.namelist(),['source/data.bin'])
                self.assertEqual(archive.read('source/data.bin'),source.read_bytes())
            self.assertTrue(pulse)
            source.write_bytes(b'changed')
            with self.assertRaises(ValueError):copy_exact(expected,root/'bad-copy',lambda:None)
            with self.assertRaises(ValueError):zip_exact(root/'bad.zip',[('data',expected)],lambda:None)

    def test_archive_path_and_case_collisions_fail_before_publication(self):
        for name in ['/absolute','../escape','a/../b','a//b','C:/escape','a\\b','a\0b']:
            with self.subTest(name=name),self.assertRaises(ValueError):safe(name)
        with tempfile.TemporaryDirectory(prefix='sdk-parity-names-') as directory:
            root=Path(directory);p=root/'data';p.write_bytes(b'x');value=record(p)
            with self.assertRaises(ValueError):zip_exact(root/'bad.zip',[('A',value),('a',value)],lambda:None)

    def test_dynamic_abi_comparison_excludes_only_undefined_imports(self):
        before='1: 0000 10 FUNC GLOBAL DEFAULT 2 public_fn\n2: 0000 0 FUNC GLOBAL DEFAULT UND imported\n'
        after='5: 0000 10 FUNC GLOBAL DEFAULT 2 public_fn\n6: 0000 0 FUNC GLOBAL DEFAULT UND imported\n'
        self.assertEqual(exported(before),exported(after))
        self.assertNotEqual(exported(before),exported(after.replace('public_fn','missing')))


if __name__ == '__main__':unittest.main()
