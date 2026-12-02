"""Control parsing/argv tests; no dependency inventory or Native launch."""
from pathlib import Path
import tempfile
import unittest
import json
from native_build import frozen_json, approval, digest, commands, TASK


class ControlTests(unittest.TestCase):
    def test_frozen_json_parses_only_exact_pinned_bytes(self):
        with tempfile.TemporaryDirectory(prefix='sdk-parity-controls-') as directory:
            path=Path(directory)/'control.json';raw=b'{"one":1}';path.write_bytes(raw)
            value,record=frozen_json(path,digest(raw))
            self.assertEqual(value,{'one':1});self.assertEqual(record['bytes'],len(raw))
            with self.assertRaises(ValueError):frozen_json(path,'0'*64)
            with self.assertRaises(ValueError):frozen_json(path,digest(raw),maximum=3)
            raw=b'{"one":1,"one":2}';path.write_bytes(raw)
            with self.assertRaises(ValueError):frozen_json(path,digest(raw))

    def test_gate_requires_exact_source_plan_role_and_independent_agent(self):
        good=dict(schema='sdk-parity-build-gate-v1',task=TASK,role='review',outcome='pass',
                  planSha256='a'*64,codeCommit='b'*40,agent='/root/native_review')
        with tempfile.TemporaryDirectory(prefix='sdk-parity-gates-') as directory:
            path=Path(directory)/'review.json'
            def check(value):
                raw=json.dumps(value).encode();path.write_bytes(raw)
                return approval(path,digest(raw),'review','a'*64,'b'*40)
            self.assertEqual(check(good)[0],good)
            for field,value in [('schema','old-go'),('task','old-producer'),('role','qa'),('outcome','blocked'),
                                ('planSha256','c'*64),('codeCommit','d'*40),('agent','/root')]:
                with self.subTest(field=field),self.assertRaises(ValueError):check(dict(good,**{field:value}))

    def test_commands_build_both_components_with_pinned_sources_and_single_worker(self):
        keys=('boost','cereal','eigen','libnoise','nlopt','tbb','png','zlib','cgal','expat')
        original={'dependencies':{key:{'root':'D:/readonly/'+key} for key in keys}}
        tools={key:{'path':'C:/fixed/'+key+'.exe'} for key in ('cmake','ninja','ndkToolchain')}
        plan=dict(tools=tools,source={'commit':'a'*40},outputRoot='D:/Codex/tmp/'+TASK+'/native-aaaaaaaaaaaa-r1',
                  tbbRuntime={'path':'D:/readonly/approved/libtbb.so'})
        table=commands(plan,original)
        self.assertEqual([row['label'] for row in table],[
            'model-configure','model-build','model-observe-commands','model-observe-graph','model-observe-deps',
            'slicing-configure','slicing-build','slicing-observe-commands','slicing-observe-graph','slicing-observe-deps'])
        for row in table:
            self.assertIsInstance(row['argv'],list)
            self.assertNotIn('task-20261202-v13-sdk-producer',' '.join(row['argv']))
            if row['label'].endswith('-build'):
                self.assertEqual(row['argv'][-3:],['--parallel','1','--verbose'])
            elif row['label'].endswith('-configure'):
                self.assertIn('-DFETCHCONTENT_FULLY_DISCONNECTED=ON',row['argv'])
                self.assertIn('-DANDROID_ABI=arm64-v8a',row['argv'])
        self.assertIn('-DORCA_MODEL_REPAIR_CORE=ON',table[0]['argv'])
        self.assertIn('-DORCA_MOBILE_REAL_TRIANGULATION=ON',table[5]['argv'])


if __name__ == '__main__':unittest.main()
