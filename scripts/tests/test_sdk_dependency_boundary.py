import hashlib
import importlib.util
from pathlib import Path
import tempfile
import unittest
import subprocess
import sys
import ast
import re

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
    def test_production_portable_name_gate_preserves_unicode_device_names(self):
        root=Path(__file__).resolve().parents[2]
        folder=root/'tools/sdk_candidate'
        spec=importlib.util.spec_from_file_location('boundary_real_adapter',folder/'adapter.py')
        adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
        tree=ast.parse((folder/'package_android.py').read_text(encoding='utf8'))
        function=next(node for node in tree.body if isinstance(node,ast.FunctionDef) and node.name=='archive_name')
        namespace={'a':adapter,'need':adapter.require,'re':re}
        exec(compile(ast.Module(body=[function],type_ignores=[]),'production_archive_name','exec'),namespace)
        check=namespace['archive_name']
        for name in ['COM\u00b9.txt','LPT\u00b2.log','com\u00b3','lPt\u00b9.extra.ext','COM1','COM9.h','lpt2','NUL.txt','con','AUX','conin$.txt','COM\u00b9.TXT','dir/LPT\u00b2.data']:
            with self.subTest(reject=name):
                with self.assertRaises(ValueError):check(name)
        for name in ['COM\u9e7f.txt','LPT\u865e.log','COM10.txt','LPT0','\u666e\u901a\u6587\u4ef6.txt','dir/COM\u9e7f.txt','company.hpp']:
            with self.subTest(accept=name):self.assertEqual(check(name),name)

if __name__=='__main__':unittest.main()
