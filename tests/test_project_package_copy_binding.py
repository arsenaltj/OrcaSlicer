"""Copy-boundary fault fixtures; real producer replay is separate evidence."""
import hashlib
from pathlib import Path
import shutil
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from package_project_geometry_producer import copy_bound, verify_staged


class StagedBindingTest(unittest.TestCase):
    def test_copy_window_variants_are_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source, target, fixture = (root / p for p in ('source', 'target', 'fixture'))
            source.write_bytes(b'proof-bound original')
            fixture.write_bytes(b'transient differing read')
            expected = hashlib.sha256(source.read_bytes()).hexdigest()
            real_copy = shutil.copyfile
            for kind in ('public-header', 'elf', 'proof', 'dependency-header', 'source-overlay-input'):
                with self.subTest(kind=kind):
                    with patch('package_project_geometry_producer.shutil.copyfile',
                               side_effect=lambda s, t: real_copy(fixture, t)):
                        with self.assertRaisesRegex(ValueError, 'STAGED_COPY_PROOF_MISMATCH'):
                            copy_bound(source, target, expected)
                    self.assertEqual(hashlib.sha256(source.read_bytes()).hexdigest(), expected)

    def test_unchanged_and_later_staged_mutation(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source, target = root / 'source', root / 'target'
            source.write_bytes(b'original')
            expected = hashlib.sha256(source.read_bytes()).hexdigest()
            copy_bound(source, target, expected)
            verify_staged(root, {'target': expected})
            target.write_bytes(b'changed after copy')
            with self.assertRaisesRegex(ValueError, 'STAGED_FINAL_PROOF_MISMATCH'):
                verify_staged(root, {'target': expected})


if __name__ == '__main__':
    unittest.main()
