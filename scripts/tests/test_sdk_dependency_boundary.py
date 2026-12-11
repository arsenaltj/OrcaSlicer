import hashlib
import importlib.util
from pathlib import Path
import tempfile
import unittest
import subprocess
import sys

def module(name):
    p=Path(__file__).resolve().parents[1]/(name+'.py')
    spec=importlib.util.spec_from_file_location(name,p);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m

resolver=module('resolve_sdk_dependencies')
boundary=module('check_sdk_source_delivery')

class ExternalInputsTest(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory();self.root=Path(self.temp.name);self.file=self.root/'deps_src/header.h';self.file.parent.mkdir();self.file.write_bytes(b'canonical source\n')
        (self.root/'resolved-components.json').write_text('{"components":["core"]}')
        self.lock={'resolvedFiles':[{'path':'deps_src/header.h','bytes':self.file.stat().st_size,'sha256':hashlib.sha256(self.file.read_bytes()).hexdigest()}]}
    def tearDown(self):self.temp.cleanup()
    def test_exact_external_source(self):resolver.verify(self.root,self.lock)
    def test_changed_bytes_rejected(self):
        self.file.write_bytes(b'tampered source\n')
        with self.assertRaises(RuntimeError):resolver.verify(self.root,self.lock)
    def test_missing_source_rejected(self):
        self.file.unlink()
        with self.assertRaises(RuntimeError):resolver.verify(self.root,self.lock)
    def test_extra_inputs_rejected(self):
        (self.root/'build.ninja').write_text('generated')
        with self.assertRaises(RuntimeError):resolver.verify(self.root,self.lock)
    def test_unsafe_path(self):
        for value in ['../outside','/absolute','dir\\escape','C:/outside','./relative','']:
            with self.assertRaises(RuntimeError):resolver.relative(value)
    def test_source_rules_preserve_geometry_and_build_recipes(self):
        good=['tests/data/model.obj','deps/Boost/Boost.cmake','cmake/patches/local.patch','src/SDK.cpp','LICENSES/sdk/COPYING']
        self.assertEqual(boundary.violations(good),[])
        bad=['deps_src/foo/source.cpp','deps/GMP/gmp/lib/gmp.dll','out/CMakeCache.txt','out/build.ninja','out/compile_commands.json','obj/main.obj']
        self.assertEqual(boundary.violations(bad),bad)
    def test_legacy_distribution_clis_refuse_without_creating_output(self):
        root=Path(__file__).resolve().parents[2]
        output=self.root/'forbidden-package'
        commands=[
            [sys.executable,'-B',str(root/'src/orca_model_sdk/tools/package_sdk.py'),'--windows-build','absent','--android-build','absent','--output',str(output)],
            [sys.executable,'-B',str(root/'tools/sdk_candidate/package_android.py'),'--binding','absent','--binding-sha256','0'*64,'--go','absent'],
        ]
        for cmd in commands:
            p=subprocess.run(cmd,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
            self.assertNotEqual(p.returncode,0)
            self.assertIn(b'retired',p.stdout+p.stderr)
            self.assertFalse(output.exists())

if __name__=='__main__':unittest.main()
