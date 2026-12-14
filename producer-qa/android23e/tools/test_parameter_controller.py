"""Offline adversarial controls. No ADB or SDK calls."""
import contextlib,io,json,os,pathlib,subprocess,sys,tempfile,time,unittest,uuid
from unittest.mock import patch
import parameter_device_runner as runner
import parameter_guarded_lease as guard
import parameter_plan
import check_parameter_results as oracle
class ControllerTests(unittest.TestCase):
 def test_uid_legal_lf_crlf_and_exclusive_unique(self):
  for end in ['\n','\r\n']:
   text='package:'+runner.PACKAGE+' uid:10123'+end+'package:'+runner.TEST+' uid:10124'+end
   self.assertEqual(runner.uid_rows(text,runner.PACKAGE),10123);self.assertEqual(runner.uid_rows(text,runner.TEST),10124)
  for text in ['package:'+runner.PACKAGE+' uid:1\npackage:'+runner.PACKAGE+' uid:2\n','package:foreign.app uid:1\n','package:'+runner.PACKAGE+' uid:1\r','package:'+runner.PACKAGE+' uid:not-int\n','package:'+runner.PACKAGE+' uid:1\x0b','package:'+runner.PACKAGE+' uid:1\x0c','package:'+runner.PACKAGE+' uid:1\x00','package:'+runner.PACKAGE+' uid:1\u2028','package:'+runner.PACKAGE+' uid:01\n']:
   with self.assertRaises(ValueError):runner.uid_rows(text,runner.PACKAGE)
 def test_install_exact_frames(self):
  for text in ['Success\n','Success\r\n','Performing Streamed Install\nSuccess\n','Performing Streamed Install\r\nSuccess\r\n']:runner.install_success(text)
  for text in ['Failure Success\n','Success\nSuccess\n','unknown\nSuccess\n','Success\r','Success\x00']:
   with self.assertRaises(ValueError):runner.install_success(text)
 def test_default_import_validation_no_process(self):
  with patch('subprocess.Popen',side_effect=AssertionError('unexpected process')):
   with contextlib.redirect_stdout(io.StringIO()):self.assertEqual(runner.main([]),0)
   plan=runner.validate_plan(dict(producerSdkSha256=oracle.SDK,apks=dict(target=dict(applicationId=runner.PACKAGE),instrumentation=dict(applicationId=runner.TEST))),'a',['run-20261116T000000-%08x'%i for i in range(6)])
   self.assertEqual(len(plan['instrumentationCommands']),6)
   with self.assertRaises(ValueError):runner.validate_plan({},'a',['foreign'])
 def test_real_cli_exit_and_owned_timeout(self):
  source=pathlib.Path(runner.__file__)
  completed=subprocess.run([sys.executable,'-B',str(source),'--definitely-invalid'],capture_output=True,timeout=10);self.assertNotEqual(completed.returncode,0)
  completed=subprocess.run([sys.executable,'-B',str(source)],capture_output=True,timeout=10);self.assertEqual(completed.returncode,0);self.assertFalse(json.loads(completed.stdout)['deviceUsed'])
  with tempfile.TemporaryDirectory() as temp:
   child=runner.Child()
   with self.assertRaisesRegex(ValueError,'OWN_CLIENT_TIMEOUT'):
    child.run([sys.executable,'-c','import time;time.sleep(30)'],pathlib.Path(temp)/'child',.1)
   self.assertIsNone(child.process);self.assertFalse(child.unknown);proof=json.loads((pathlib.Path(temp)/'child/child.json').read_text());self.assertTrue(proof['joined']);self.assertIsNotNone(proof['exitCode'])
 def test_deadline_and_command_caps_share_one_origin(self):
  with patch('time.monotonic',return_value=100):clock=runner.Clock()
  with patch('time.monotonic',return_value=1001):
   with self.assertRaises(ValueError):clock.admit()
   self.assertEqual(clock.remaining(True),89)
  clock.commands=96
  with patch('time.monotonic',return_value=101):
   with self.assertRaises(ValueError):clock.admit(True)
 def test_archive_and_exact_sha_rows(self):
  import tarfile,hashlib
  path='/data/app/owned/base.apk';digest='a'*64
  for end in ['\n','\r\n']:self.assertEqual(runner.installed_sha(digest+'  '+path+end,path),digest)
  for value in [digest+'  /foreign/base.apk\n',digest+'  '+path+'\n'+digest+'  '+path+'\n']:
   with self.assertRaises(ValueError):runner.installed_sha(value,path)
  with tempfile.TemporaryDirectory() as temp:
   root=pathlib.Path(temp);subrun='run-20261116T000000-00000000';data=b'{"passed":true}';inventory=json.dumps([dict(path='summary.json',bytes=len(data),sha256=hashlib.sha256(data).hexdigest())]).encode()
   for name,extra in [('good',None),('traversal','../escape'),('duplicate','summary.json'),('unlisted','other')]:
    archive=root/(name+'.tar')
    with tarfile.open(archive,'w') as tar:
     rows=[('summary.json',data),('files.json',inventory)]+([(extra,b'bad')] if extra else [])
     for rel,content in rows:
      item=tarfile.TarInfo(subrun+'/'+rel);item.size=len(content);tar.addfile(item,io.BytesIO(content))
    if extra:
     with self.assertRaises((ValueError,FileExistsError)):runner.collect_tar(archive,root/name,subrun)
    else:self.assertTrue((runner.collect_tar(archive,root/name,subrun)/'summary.json').exists())
 def test_exact_job_waits_for_owned_descendant_after_launcher_exit(self):
  import build
  with tempfile.TemporaryDirectory() as temp:
   output=pathlib.Path(temp)/'job.log';command=[sys.executable,'-c','import subprocess,sys;subprocess.Popen([sys.executable,"-c","import time;time.sleep(.2)"])'];build.run_parameter_job(command,output,None,10)
   facts=json.loads(pathlib.Path(str(output)+'.child.json').read_text(encoding='utf8'));self.assertTrue(facts['jobAssignedBeforeResume']);self.assertTrue(facts['allOwnedExited']);self.assertGreaterEqual(facts['totalOwnedProcesses'],2);self.assertEqual(facts['activeOwnedProcesses'],0);self.assertFalse(facts['unknown'])
 def test_parameter_repo_has_no_unbound_residual_members(self):
  import build
  with tempfile.TemporaryDirectory() as temp:
   previous=build.PARAMETER_REPO;build.PARAMETER_REPO=pathlib.Path(temp)
   try:
    item=pathlib.Path(temp)/'known.jar';item.write_bytes(b'known');expected={'known.jar':{'sha256':parameter_plan.sha(item)}};build.verify_parameter_repo(expected)
    extra=pathlib.Path(temp)/'residual.jar';extra.write_bytes(b'unknown')
    with self.assertRaises(RuntimeError):build.verify_parameter_repo(expected)
    extra.unlink();item.write_bytes(b'changed')
    with self.assertRaises(RuntimeError):build.verify_parameter_repo(expected)
   finally:build.PARAMETER_REPO=previous
 def test_guard_stale_and_accepted_revocation_wins(self):
  with tempfile.TemporaryDirectory() as temp:
   path=pathlib.Path(temp)/'device-use-fixture.json';original=dict(status='granted',owner='fixture',runId=str(uuid.uuid4()));path.write_bytes(guard.encoded(original));self.assertEqual(guard.snapshot(path),original)
   revoked=dict(original,status='revoked');guard.compare_exchange(path,original,revoked)
   with self.assertRaises(guard.LeaseConflict):guard.compare_exchange(path,original,dict(original,status='released'))
   self.assertEqual(guard.snapshot(path),revoked)
   guard.mark_unknown(path)
   with self.assertRaises(guard.LeaseUnknown):guard.snapshot(path)
 def test_fixed_plan_topology_counts_and_refs(self):
  for suite,total,episodes in [('a',87,10),('b',200,16)]:
   plan=parameter_plan.generate(suite);self.assertEqual(plan['executeCalls'],total);self.assertEqual(plan['creates'],episodes)
   for case in plan['cases']:
    indices=case['indices']
    if 'coldReopen' in indices:self.assertEqual(indices['close']+1,indices['coldReopen']);self.assertEqual(indices['coldReopen']+1,indices['closeCold'])
  for path in ['D:/private/file','/data/user/0/x/../y','/other/file','/data/user/0/x//bad']:
   with self.assertRaises(ValueError):oracle.owned(path,'/data/user/0/x')

class RawOracleTests(unittest.TestCase):
 def fixture(self,suite,ordinal,directory,canonical_prefix="/data/user/0/"):
  import copy,hashlib,shutil
  hostroot=parameter_plan.WORK.parent.parent.parent/'artifacts/task-20261112-tablet-pro-project/evidence/parameter-host-b-20261116'
  hostroot=pathlib.Path('D:/Codex/artifacts/task-20261112-tablet-pro-project/evidence/parameter-host-b-20261116')/(suite+'-final')
  original_suite=oracle.load(hostroot/'suite.json');original=oracle.load(hostroot/('c'+str(ordinal))/'response.json')['calls'];oldcase=original_suite['cases'][ordinal]
  plan=parameter_plan.generate(suite);case=plan['cases'][ordinal];subrun='run-20261116T000000-%08x'%ordinal;remote=canonical_prefix+runner.PACKAGE+'/no_backup/'+subrun;identity=subrun+'-'+suite+str(ordinal)
  directory.mkdir();(directory/'calls').mkdir();(directory/'cube.obj').write_bytes((parameter_plan.WORK/'tests/data/20mm_cube.obj').read_bytes())
  def transformed(value):
   if isinstance(value,dict):
    out={}
    for key,v in value.items():
     if key in ['projectId','workspaceId']:out[key]=identity
     elif key=='inputPath':out[key]=remote+'/cube.obj'
     elif isinstance(v,str) and (key=='path' or key.endswith('Path')) and ('session-artifacts' in v or v==oldcase['requests'][0]['request']['inputPath']):
      if v==oldcase['requests'][0]['request']['inputPath']:out[key]=remote+'/cube.obj'
      else:
       parts=pathlib.PureWindowsPath(v).parts;relative=pathlib.PurePosixPath('workspace',*parts[parts.index('session-artifacts'):]);dest=directory/pathlib.Path(*relative.parts);dest.parent.mkdir(parents=True,exist_ok=True)
       if not dest.exists():dest.write_bytes(pathlib.Path(v).read_bytes())
       out[key]=remote+'/'+str(relative)
     else:out[key]=transformed(v)
    return out
   if isinstance(value,list):return [transformed(v) for v in value]
   return value
  spec=__import__('importlib.util',fromlist=['x']).spec_from_file_location('synthetic_parameter_host',parameter_plan.WORK/'tests/check_project_parameter_capabilities.py');host=__import__('importlib.util',fromlist=['x']).module_from_spec(spec);sys.path.insert(0,str(parameter_plan.WORK/'tests'));spec.loader.exec_module(host)
  replies=[];calls=[]
  for i,item in enumerate(case['requests']):
   label=next(k for k,v in case['indices'].items() if v==i);request=host.resolve(oracle.materialize(item['request'],remote+'/cube.obj',identity),calls);old=original[oldcase['indices'][label]];response=transformed(copy.deepcopy(old['response']))
   if response.get('result',{}).get('normalizedRequest') is not None:response['result']['requestHash']=host.canonical_hash(request)
   calls.append(dict(response=response));replies.append(response)
   prefix=directory/'calls'/('%03d'%i)
   for kind,value in [('request',request),('response',response)]:pathlib.Path(str(prefix)+'.'+kind+'.json').write_text(json.dumps(value,ensure_ascii=False),encoding='utf8')
   meta=dict(ordinal=i,label=label,episode=2 if i>=case['indices'].get('coldReopen',1000) else 1,code=old['code'],requestSha256=parameter_plan.sha(pathlib.Path(str(prefix)+'.request.json')),responseSha256=parameter_plan.sha(pathlib.Path(str(prefix)+'.response.json')));pathlib.Path(str(prefix)+'.meta.json').write_text(json.dumps(meta),encoding='utf8')
  for name,value in [('plan',plan),('case',case),('lifecycle',dict(creates=case['topology']['episodes'],destroys=case['topology']['episodes'],unknown=False,active=False)),('summary',dict(passed=True,suite=suite,caseId=case['caseId'],ordinal=ordinal,executeCalls=len(case['requests']),creates=case['topology']['episodes'],destroys=case['topology']['episodes'],pid=1234,uid=10123,deviceRoot=remote))]:(directory/(name+'.json')).write_text(json.dumps(value,ensure_ascii=False),encoding='utf8')
  loader=pathlib.Path('D:/Codex/artifacts/task-20261112-tablet-pro-project/evidence/qa-producer-harness23e-20261115/device-run/collected/run-20261114T181518-0fbc0320/loader.json');(directory/'loader.json').write_bytes(loader.read_bytes())
  return case,remote
 def mutate(self,directory,case,label,parts,value):
  import copy
  prefix=directory/'calls'/('%03d'%case['indices'][label]);response=pathlib.Path(str(prefix)+'.response.json');meta=pathlib.Path(str(prefix)+'.meta.json');saved=response.read_bytes();saved_meta=meta.read_bytes();changed=oracle.load(response);node=changed
  for key in parts[:-1]:node=node[key]
  node[parts[-1]]=value;response.write_text(json.dumps(changed,ensure_ascii=False),encoding='utf8');m=oracle.load(meta);m['responseSha256']=parameter_plan.sha(response);meta.write_text(json.dumps(m),encoding='utf8');return response,meta,saved,saved_meta
 def test_raw_utf8_integer_lifecycle_loader_and_canonical_owner_rejections(self):
  with tempfile.TemporaryDirectory() as tmp:
   directory=pathlib.Path(tmp)/'canonical';case,remote=self.fixture('a',0,directory,'/data/data/');self.assertTrue(oracle.check(directory,'a',0,remote)['passed'])
   with self.assertRaises(ValueError):oracle.check(directory,'a',0,remote.replace(runner.PACKAGE,'foreign.app'))
   file=directory/'calls/000.response.json';meta=directory/'calls/000.meta.json';saved=file.read_bytes();saved_meta=meta.read_bytes();file.write_bytes(b'\xff');m=oracle.load(meta);m['responseSha256']=parameter_plan.sha(file);meta.write_text(json.dumps(m),encoding='utf8')
   with self.assertRaises(UnicodeError):oracle.check(directory,'a',0,remote)
   file.write_bytes(saved);meta.write_bytes(saved_meta)
   m=oracle.load(meta);m['ordinal']=9223372036854775808;meta.write_text(json.dumps(m),encoding='utf8')
   with self.assertRaises(ValueError):oracle.check(directory,'a',0,remote)
   meta.write_bytes(saved_meta)
   for name,field,value in [('lifecycle.json','unknown',True),('lifecycle.json','creates',1),('loader.json','sdkSha256','0'*64)]:
    path=directory/name;old=path.read_bytes();changed=oracle.load(path);changed[field]=value;path.write_text(json.dumps(changed),encoding='utf8')
    with self.assertRaises(ValueError):oracle.check(directory,'a',0,remote)
    path.write_bytes(old)
 def test_all_fourteen_synthetic_collections_and_original_semantic_probes(self):
  probes=0
  with tempfile.TemporaryDirectory() as tmp:
   for suite,number in [('a',6),('b',8)]:
    for ordinal in range(number):
     directory=pathlib.Path(tmp)/(suite+str(ordinal));case,remote=self.fixture(suite,ordinal,directory);self.assertTrue(oracle.check(directory,suite,ordinal,remote)['passed'])
     if suite=='b':
      mutations=[('afterBad0',['result','project','objects'],[]),('afterBad1',['result','authority','projectId'],'foreign'),('afterBad2',['result','project','config',case['key']],case['expectedSerialized']),('committing',['result','project','inputSha256'],'0'*64),('afterRestore',['result','project','objects'],[]),('committing',['result','requestHash'],'0'*64),('coldReopen',['result','authority','sessionId'],oracle.load(directory/'calls/000.response.json')['result']['authority']['sessionId'])]
      typed={'sparse_infill_density':'35','line_width':'120','nozzle_temperature':'215,215','retraction_length':'1.2,1.2','bridge_speed':'nil','bed_mesh_probe_distance':'55,45'}.get(case['key'])
      if typed is not None:mutations.append(('afterAdopt',['result','project','config',case['key']],typed))
      mutations += [('bad'+str(i),['error','code'],'OTHER_FAILURE') for i in range(3)]
     elif ordinal<4:mutations=[('afterAdopt',['result','authority','projectId'],'foreign'),('committing',['result','project','inputSha256'],'0'*64),('afterRestore',['result','project','objects'],[])]
     else:mutations=[]
     for label,parts,value in mutations:
      response,meta,saved,saved_meta=self.mutate(directory,case,label,parts,value)
      try:
       with self.assertRaises((ValueError,KeyError)):oracle.check(directory,suite,ordinal,remote)
       probes+=1
      finally:response.write_bytes(saved);meta.write_bytes(saved_meta)
  self.assertEqual(probes,98) # Original B86 + three A probes across four positive cases.


class WholeIdentityTests(unittest.TestCase):
 def phase(self,suite='a',fault=None):
  import argparse,hashlib,tarfile,copy
  with tempfile.TemporaryDirectory(prefix='identity-execute-') as temp:
   t=pathlib.Path(temp);work=t/'work';runtime=work/'producer-qa/android23e';tools=runtime/'tools';tools.mkdir(parents=True);source=tools/'runner.py';source.write_bytes(pathlib.Path(runner.__file__).read_bytes())
   apk=t/'target.apk';apk.write_bytes(b'target');test=t/'test.apk';test.write_bytes(b'test');adb=t/'adb';adb.write_bytes(b'fake-no-process')
   h=lambda x:hashlib.sha256(x).hexdigest();manifest=t/'manifest.json';manifest.write_text(json.dumps(dict(producerSdkSha256=oracle.SDK,apks={'target':dict(applicationId=runner.PACKAGE,path='target.apk',sha256=runner.sha(apk)),'instrumentation':dict(applicationId=runner.TEST,path='test.apk',sha256=runner.sha(test))},harnessSource={'tools/runner.py':runner.sha(source)},explicitSourceClosure={'producer-qa/android23e/tools/runner.py':runner.sha(source)})))
   runs=['run-20261116T000000-%08x'%i for i in range(6 if suite=='a' else 8)];grant=t/'device-use-test.json';output=t/'out';review=pathlib.Path('D:/Codex/artifacts/task-20261112-tablet-pro-project/reports/review-project-latest19400-parameter-harness-v1.md')
   run=str(uuid.uuid4());g=dict(status='granted',outputDirectory=str(output),manifestPath=str(manifest),runId=run,suite=suite,deviceRuns=runs,kind='producer23e-parameter-phase',owner='fixture',conversation='fixture',approvedBy='root-orchestrator',independentReviewPassed=True,allowInstall=True,allowForceStop=True,allowUninstall=True,serial=runner.SERIAL,packages=[runner.PACKAGE,runner.TEST],manifestSha256=runner.sha(manifest),runnerSha256=runner.sha(source),adbSha256=runner.sha(adb),reviewReportPath=str(review),reviewReportSha256=runner.sha(review),expiresAt=(__import__('datetime').datetime.now(__import__('datetime').timezone.utc)+__import__('datetime').timedelta(seconds=990)).isoformat());grant.write_bytes(guard.encoded(g));authority=hashlib.sha256(guard.canonical({k:v for k,v in g.items() if k!='status'}).encode()).hexdigest();args=argparse.Namespace(manifest=manifest,suite=suite,runs=runs,grant=grant,output=output,authority_sha256=authority,owner='fixture',conversation='fixture',adb=adb)
   state=dict(calls=[],released=0,instruments=0,ready=None,archive=b'',index=0)
   class Process:
    pid=7878;returncode=None
    def poll(self):return self.returncode
   class Fake:
    def __init__(self):self.unknown=False;self.process=None
    def begin(self,command,directory):
     state['instruments']+=1;self.process=Process();self.directory=directory;directory.mkdir();tokens=command[3:];subrun=tokens[tokens.index('runId')+1];nonce=tokens[tokens.index('identityNonce')+1];i=runs.index(subrun);state['index']=i
     state['ready']=dict(runId=subrun,suite=suite,ordinal=i,nonce=nonce,pid=4242,uid=10123,startTicks=99)
     summary=dict(passed=True,uid=10123,pid=4242,startTicks=99,identityNonce=nonce,runId=subrun,deviceRoot='/data/user/0/'+runner.PACKAGE+'/no_backup/'+subrun)
     if fault=='summary_nonce':summary['identityNonce']='0'*64
     if fault=='summary_run':summary['runId']='foreign'
     if fault=='summary_uid':summary['uid']=10125
     if fault=='summary_pid':summary['pid']=4243
     if fault=='summary_case':summary['runId']=runs[-1]
     data=json.dumps(summary).encode();inventory=json.dumps([dict(path='summary.json',bytes=len(data),sha256=h(data))]).encode();archive=io.BytesIO()
     with tarfile.open(fileobj=archive,mode='w') as tar:
      for name,raw in [('summary.json',data),('files.json',inventory)]:item=tarfile.TarInfo(subrun+'/'+name);item.size=len(raw);tar.addfile(item,io.BytesIO(raw))
     state['archive']=archive.getvalue();(directory/'stdout').write_text('INSTRUMENTATION_RESULT: passed=true\nINSTRUMENTATION_RESULT: summarySha256='+h(data)+'\nINSTRUMENTATION_RESULT: filesSha256='+h(inventory)+'\nINSTRUMENTATION_CODE: -1\n'.replace('\n','\n'));(directory/'stderr').write_bytes(b'')
    def finish(self,timeout):
     if fault=='timeout':self.close_owned();raise ValueError('OWN_CLIENT_TIMEOUT_NOT_NATIVE_STOP')
     self.close_owned()
    def close_owned(self):
     if fault=='unknown':self.unknown=True;raise ValueError('CHILD_JOIN_UNKNOWN')
     self.process.returncode=0;self.process=None
    def run(self,command,directory,timeout):
     directory.mkdir();tokens=command[3:];state['calls'].append(tokens);raw=b'';code=0
     if tokens[:3]==['shell','pm','path']:
      package=tokens[3];kind='formal' if package=='com.honor.forge.mobile' else 'test' if package==runner.TEST else 'target';raw=('package:/data/app/'+kind+'/base.apk\r\n').encode()
     elif tokens[:2]==['shell','sha256sum']:
      path=tokens[2];digest=runner.sha(test) if '/test/' in path else runner.sha(apk) if '/target/' in path else 'f'*64;raw=(digest+'  '+path+'\r\n').encode()
     elif tokens[0]=='install' or tokens[0]=='uninstall':raw=b'Success\r\n'
     elif tokens[:4]==['shell','cmd','package','list'] and '-U' in tokens:
      target_uid=10123;test_uid=10123 if fault=='shared' else 10124
      if '--uid' in tokens:
       expected=runner.PACKAGE if tokens[-1]=='10123' else runner.TEST;uid=target_uid if expected==runner.PACKAGE else test_uid;raw=('package:'+expected+' uid:'+str(uid)+'\r\n').encode()
       if fault=='changed_uid':raw=raw.replace(b'10123',b'10126')
       if fault=='foreign_exclusive':raw+=b'package:foreign.app uid:10123\r\n'
      else:
       raw=('package:'+runner.PACKAGE+' uid:'+str(target_uid)+'\r\npackage:'+runner.TEST+' uid:'+str(test_uid)+'\r\n').encode()
       if fault=='duplicate':raw+=('package:'+runner.PACKAGE+' uid:10123\r\n').encode()
       if fault=='vt':raw=raw.replace(b'\r\n',b'\x0b')
       if fault=='bare_cr':raw=raw.replace(b'\r\n',b'\r')
     elif tokens[:2]==['shell','pidof']:code=1
     elif tokens[:3]==['exec-out','run-as',runner.PACKAGE]:
      if tokens[3:4]==['tar']:raw=state['archive']
      elif tokens[3:4]==['cat']:
       fields=['S']+['0']*18+['100' if fault=='changed_start' else '99'];raw=('4242 (fixture) '+' '.join(fields)+'\nUid:\t10123\t10123\t10123\t10123\n').encode()
      elif 'identity-ready.json' in tokens[-1]:
       ready=copy.deepcopy(state['ready'])
       if fault=='ready_case':ready['ordinal']=7
       raw=json.dumps(ready).encode()
      elif 'identity-release.txt' in tokens[-1]:state['released']+=1
     elif tokens[:3]==['shell','am','instrument']:raw=b'INSTRUMENTATION_RESULT: cleaned=true\nINSTRUMENTATION_CODE: -1\n'
     elif tokens[0]=='shell' and 'dumpsys' in tokens[-1]:raw=b'versionCode=11\nlastUpdateTime=fixture\n'
     (directory/'stdout').write_bytes(raw);(directory/'stderr').write_bytes(b'');return code
   def fake_oracle(directory,actual_suite,index,device_root):return dict(executeCalls=25 if suite=='b' else 19 if index<4 else 7 if index==4 else 4)
   with patch.object(runner,'__file__',str(source)),patch.object(runner,'Child',Fake),patch.object(oracle,'check',fake_oracle):
    if fault:
     with self.assertRaises(ValueError):runner.execute(args)
    else:self.assertEqual(runner.execute(args),0)
   result=json.loads((output/'result.json').read_text());terminal=guard.snapshot(grant)
   if fault in ['shared','foreign_exclusive','changed_uid','duplicate','vt','bare_cr']:self.assertEqual(state['instruments'],0)
   if fault in ['changed_start','ready_case']:self.assertEqual(state['released'],0)
   if fault=='unknown':self.assertEqual(terminal['status'],'in_use');self.assertTrue(result['childUnknown'])
   else:self.assertEqual(terminal['status'],'released');self.assertTrue(result['cleanupVerified']);self.assertEqual(terminal['terminalProof']['resultSha256'],runner.sha(output/'result.json'))
   if not fault:self.assertTrue(result['passed']);self.assertEqual(len(state['calls'])+state['instruments'],73 if suite=='a' else 89)
 def test_actual_whole_execute_a_b(self):
  for suite in ['a','b']:self.phase(suite)
 def test_actual_whole_execute_identity_rejections(self):
  for fault in ['shared','foreign_exclusive','duplicate','vt','bare_cr','changed_start','summary_uid','summary_pid','summary_case','summary_nonce','summary_run','changed_uid','ready_case','timeout','unknown']:
   with self.subTest(fault=fault):self.phase('a',fault)

if __name__=='__main__':unittest.main()
