"""Bounded parameter phase host controller. Default/import/validate-only: no ADB or SDK."""
import argparse,datetime,hashlib,json,os,pathlib,re,subprocess,time,uuid
import parameter_guarded_lease as guard
PACKAGE='com.honor.forge.mobile.producerqa23e';TEST=PACKAGE+'.test';SERIAL='55b0afb'
COMPONENT=TEST+'/'+PACKAGE+'.SmokeInstrumentation'
def need(x,m):
 if not x:raise ValueError(m)
def sha(p):return hashlib.sha256(pathlib.Path(p).read_bytes()).hexdigest()
def uid_rows(text,expected,exclusive=False):
 need(isinstance(text,str) and 0<len(text.encode('utf8'))<=65536 and all(ord(c)<128 and (ord(c)>=32 or c in '\r\n') for c in text),'UID_FRAMING')
 lines=text.split('\n')
 if lines[-1]=='':lines.pop()
 need(0<len(lines)<=64,'UID_ROWS');rows={}
 for i,line in enumerate(lines):
  if line.endswith('\r') and (i<len(lines)-1 or text.endswith('\n')):line=line[:-1]
  need('\r' not in line and bool(line),'UID_FRAMING');m=re.fullmatch(r'package:([A-Za-z][A-Za-z0-9_]*(?:\.[A-Za-z][A-Za-z0-9_]*)+) uid:([1-9][0-9]{0,9})',line);need(m is not None,'UID_ROW')
  package,uid=m.groups();need(int(uid)<=2147483647,'UID_EXACT_INTEGER');need(package not in rows,'UID_DUPLICATE');rows[package]=int(uid)
 need(expected in rows,'UID_TARGET')
 need(not exclusive or list(rows)==[expected],'UID_SHARED')
 return rows[expected]

def process_identity(text,pid,uid):
 need(len(text.encode('utf8'))<=65536 and '\x00' not in text,'PROC_LIMIT')
 first,*remaining=text.replace('\r\n','\n').split('\n');m=re.fullmatch(r'([1-9][0-9]*) \([^\r\n]*\) (.+)',first);need(m is not None and int(m[1])==pid,'PROC_PID')
 fields=m[2].split();need(len(fields)>=20 and re.fullmatch('[1-9][0-9]*',fields[19]),'PROC_START')
 rows=[line for line in remaining if line.startswith('Uid:')];need(len(rows)==1,'PROC_UID');parts=rows[0].split();need(len(parts)==5 and all(re.fullmatch('[0-9]+',x) and int(x)==uid for x in parts[1:]),'PROC_UID')
 return dict(pid=pid,uid=uid,startTicks=int(fields[19]))

def installed_sha(text,path):
 match=re.fullmatch(r'([0-9a-f]{64})[ \t]+'+re.escape(path)+r'\r?\n?',text);need(match is not None,'EXACT_APK_SHA_ROW');return match.group(1)
def install_success(text):
 normalized=text.replace('\r\n','\n');need('\r' not in normalized,'INSTALL_FRAMING')
 need(normalized in ['Success\n','Success','Performing Streamed Install\nSuccess\n','Performing Streamed Install\nSuccess'],'INSTALL_UNPROVED')
def validate_plan(manifest,suite,runs):
 need(suite in ('a','b') and len(runs)==(6 if suite=='a' else 8),'FIXED_PHASE');need(len(set(runs))==len(runs) and all(re.fullmatch(r'run-[0-9]{8}T[0-9]{6}-[a-f0-9]{8}',r) for r in runs),'SUBRUN_IDS')
 need(manifest['producerSdkSha256']=='d05c4b2d8dcd1beef510c7b9793578d0045753287551d9bf8e57e052c87b59dd','MANIFEST_PRODUCER')
 for key,package in [('target',PACKAGE),('instrumentation',TEST)]:need(manifest['apks'][key]['applicationId']==package,'MANIFEST_PACKAGE')
 return dict(suite=suite,runs=runs,instrumentationCommands=[['shell','am','instrument','-w','-e','runId',r,'-e','parameterSuite',suite,'-e','caseOrdinal',str(i),'-e','authorization','fresh-device-grant-reviewed',COMPONENT] for i,r in enumerate(runs)],ordinaryCap=80,totalCap=96,totalSeconds=990,ordinarySeconds=900,cleanupSeconds=90,caseSeconds=45)
class Child:
 def __init__(self):self.unknown=False;self.process=None
 def begin(self,command,directory):
  need(not self.unknown and self.process is None,'CHILD_ADMISSION');directory.mkdir(parents=True,exist_ok=False);self.directory=directory;self.out=(directory/'stdout').open('xb');self.err=(directory/'stderr').open('xb')
  try:self.process=subprocess.Popen(command,stdout=self.out,stderr=self.err)
  except BaseException:self.out.close();self.err.close();raise
 def close_owned(self):
  p=self.process
  try:
   if p is not None:
    if p.poll() is None:p.kill()
    p.wait(timeout=10);need(p.poll() is not None,'CHILD_JOIN_UNKNOWN')
  except BaseException:self.unknown=True;raise
  finally:
   self.out.close();self.err.close()
   if p is not None:(self.directory/'child.json').write_text(json.dumps(dict(pid=p.pid,exitCode=p.returncode,joined=p.poll() is not None,unknown=self.unknown)))
   if p is not None and p.poll() is not None:self.process=None
 def finish(self,timeout):
  need(timeout>0,'CASE_TIMEOUT')
  try:code=self.process.wait(timeout=timeout);need(code==0,'INSTRUMENT_CLIENT_EXIT')
  except subprocess.TimeoutExpired:raise ValueError('OWN_CLIENT_TIMEOUT_NOT_NATIVE_STOP')
  finally:self.close_owned()
 def run(self,command,directory,timeout):
  need(not self.unknown and self.process is None,'CHILD_ADMISSION');directory.mkdir(parents=True,exist_ok=False)
  with (directory/'stdout').open('xb') as out,(directory/'stderr').open('xb') as err:
   p=subprocess.Popen(command,stdout=out,stderr=err);self.process=p
   try:return p.wait(timeout=timeout)
   except subprocess.TimeoutExpired:
    p.kill()
    try:p.wait(timeout=10)
    except Exception:self.unknown=True;raise
    raise ValueError('OWN_CLIENT_TIMEOUT_NOT_NATIVE_STOP')
   finally:
    if p.poll() is None:
     p.kill()
     try:p.wait(timeout=10)
     except Exception:self.unknown=True
    self.process=None if p.poll() is not None else p
    (directory/'child.json').write_text(json.dumps(dict(pid=p.pid,exitCode=p.returncode,joined=p.poll() is not None,unknown=self.unknown)))
class Clock:
 def __init__(self):self.start=time.monotonic();self.commands=0
 def remaining(self,cleanup=False):return (990 if cleanup else 900)-(time.monotonic()-self.start)
 def admit(self,cleanup=False):
  need(self.remaining(cleanup)>0 and self.commands<(96 if cleanup else 80),'PHASE_BUDGET');self.commands+=1
def collect_tar(archive,output,subrun):
 import tarfile
 need(archive.stat().st_size<=520*1024*1024,'TAR_LIMIT');output.mkdir(parents=True,exist_ok=False);seen=set();entries=set();total=0
 with tarfile.open(archive) as tar:
  for member in tar:
   posix=pathlib.PurePosixPath(member.name);need(not posix.is_absolute() and '..' not in posix.parts and posix.parts[0]==subrun,'ARCHIVE_OWNER')
   need(str(posix)==member.name.rstrip('/') and str(posix) not in entries,'ARCHIVE_ALIAS_DUPLICATE');entries.add(str(posix));need(len(entries)<=5000,'ARCHIVE_ENTRY_COUNT')
   if member.isdir():continue
   need(member.isfile() and not member.issym() and not member.islnk() and member.name not in seen,'ARCHIVE_TYPE_DUPLICATE');seen.add(member.name);total+=member.size;need(len(seen)<=5000 and total<=512*1024*1024,'ARCHIVE_LIMIT')
   relative=pathlib.Path(*posix.parts[1:]);need(relative.parts and relative.name not in ('','.'),'ARCHIVE_PATH');dest=output/relative;dest.parent.mkdir(parents=True,exist_ok=True)
   with tar.extractfile(member) as stream,dest.open('xb') as out:
    remaining=member.size
    while remaining:
     chunk=stream.read(min(65536,remaining));need(bool(chunk),'ARCHIVE_TRUNCATED');out.write(chunk);remaining-=len(chunk)
 inventory=json.loads((output/'files.json').read_text(encoding='utf8'));expected={}
 for row in inventory:
  name=row['path'];need(name not in expected and name!='files.json' and not pathlib.PurePosixPath(name).is_absolute() and '..' not in pathlib.PurePosixPath(name).parts and '\\' not in name,'INVENTORY_PATH');expected[name]=row
 need({str(p.relative_to(output)).replace('\\','/') for p in output.rglob('*') if p.is_file()}==set(expected)|{'files.json'},'INVENTORY_CLOSURE')
 for name,row in expected.items():need((output/name).stat().st_size==row['bytes'] and sha(output/name)==row['sha256'],'INVENTORY_BYTES')
 return output

def execute(args):
 import check_parameter_results as oracle
 clock=Clock()
 manifest=json.loads(args.manifest.read_text(encoding='utf8'));plan=validate_plan(manifest,args.suite,args.runs or []);initial=guard.snapshot(args.grant)
 mutable={'status','startedAt','releasedAt','result','terminalProof'}
 immutable=lambda g:{k:v for k,v in g.items() if k not in mutable}
 authority=guard.canonical(immutable(initial));need(hashlib.sha256(authority.encode()).hexdigest()==args.authority_sha256,'IMMUTABLE_AUTHORITY')
 need(pathlib.Path(initial['outputDirectory']).resolve()==args.output.resolve() and pathlib.Path(initial['manifestPath']).resolve()==args.manifest.resolve(),'SEALED_OUTPUT_AND_MANIFEST')
 need(initial['runId']==str(uuid.UUID(initial['runId'])) and initial['suite']==args.suite and initial['deviceRuns']==args.runs and initial['kind']=='producer23e-parameter-phase','GRANT_PHASE')
 need(initial['owner']==args.owner and initial['conversation']==args.conversation and initial['approvedBy']=='root-orchestrator' and initial['independentReviewPassed'] is True,'GRANT_OWNER_REVIEW')
 need(initial.get('allowInstall') is True and initial.get('allowForceStop') is True and initial.get('allowUninstall') is True,'EXPLICIT_DEVICE_EFFECTS')
 need(initial['serial']==SERIAL and initial['packages']==[PACKAGE,TEST] and initial['manifestSha256']==sha(args.manifest) and initial['runnerSha256']==sha(__file__) and initial['adbSha256']==sha(args.adb),'GRANT_INPUTS')
 review=pathlib.Path(initial['reviewReportPath']).resolve();reports=pathlib.Path('D:/Codex/artifacts/task-20261112-tablet-pro-project/reports').resolve();need(review.is_relative_to(reports) and review.suffix=='.md' and sha(review)==initial['reviewReportSha256'],'INDEPENDENT_REVIEW_ARTIFACT')
 runtime_root=pathlib.Path(__file__).resolve().parents[1];actual_source={str(p.relative_to(runtime_root)).replace('\\','/'):sha(p) for p in runtime_root.rglob('*') if p.is_file() and not any(x in ('out','build','.gradle','__pycache__') for x in p.relative_to(runtime_root).parts) and p.name!='local.properties'};need(actual_source==manifest['harnessSource'],'COMPLETE_RUNTIME_CLOSURE')
 for relative,digest in manifest['harnessSource'].items():
  runtime_root=pathlib.Path(__file__).resolve().parents[1];source=(runtime_root/relative).resolve();need(source.is_relative_to(runtime_root),'RUNTIME_SOURCE_PATH');need(sha(source)==digest,'FROZEN_RUNTIME_SOURCE')
 work=pathlib.Path(__file__).resolve().parents[3]
 for relative,digest in manifest['explicitSourceClosure'].items():
  source=(work/relative).resolve();need(source.is_relative_to(work),'EXPLICIT_CLOSURE_PATH');need(sha(source)==digest,'EXPLICIT_CLOSURE_CHANGED')
 root=args.manifest.parent
 for row in manifest['apks'].values():
  apk=(root/row['path']).resolve();need(apk.is_relative_to(root.resolve()),'APK_PATH');need(sha(apk)==row['sha256'],'FROZEN_APK')
 args.output.mkdir(parents=True,exist_ok=False);child=Child();instrument=Child();operations=[];used=False;cleanup_ok=False;claimed=False;passed=False;before=None;collected=[];own_scope=False;body_error=None;attempted=[]
 def auth(cleanup=False):
  need(not child.unknown and not instrument.unknown and clock.remaining(cleanup)>0,'UNKNOWN_OR_DEADLINE');g=guard.snapshot(args.grant);need(guard.canonical(immutable(g))==authority and g['status'] in ['granted','in_use'],'REVOKED_OR_CHANGED')
  need(datetime.datetime.now(datetime.timezone.utc)<datetime.datetime.fromisoformat(g['expiresAt']),'GRANT_EXPIRED');return g
 def local_clock(cleanup=False):need(clock.remaining(cleanup)>0 and datetime.datetime.now(datetime.timezone.utc)<datetime.datetime.fromisoformat(initial['expiresAt']),'LOCAL_AUTH_DEADLINE')
 def invoke(tokens,label,limit=20,cleanup=False,allowed=(0,)):
  nonlocal used
  auth(cleanup);clock.admit(cleanup);directory=args.output/('%02d-'%clock.commands+label);used=True
  code=child.run([str(args.adb),'-s',SERIAL,*tokens],directory,min(limit,clock.remaining(cleanup),(datetime.datetime.fromisoformat(initial['expiresAt'])-datetime.datetime.now(datetime.timezone.utc)).total_seconds()))
  operations.append(dict(label=label,args=tokens,exitCode=code,joined=not child.unknown));need(code in allowed,'ADB_EXIT:'+label);return directory/'stdout'
 def text(tokens,label,limit=20,cleanup=False,allowed=(0,)):
  raw=invoke(tokens,label,limit,cleanup,allowed).read_bytes();need(len(raw)<=65536,'CONTROL_OUTPUT_LIMIT');return raw.decode('utf8')
 def prove_uid(value,package,exclusive,label):
  proof=dict(byteCount=len(value.encode('utf8')),byteSource='returned_utf8_reencoding',lfBoundaries=value.count('\n'),crlfBoundaries=value.count('\r\n'),accepted=False,reason='UID_UNPROVED')
  try:
   result=uid_rows(value,package,exclusive);proof.update(accepted=True,reason='accepted');return result
  except ValueError as failure:proof['reason']=str(failure);raise
  finally:(args.output/('uid-proof-'+label+'.json')).write_text(json.dumps(proof),encoding='utf8')
 def absence(package,label,cleanup=False):need(not text(['shell','pidof',package],label,cleanup=cleanup,allowed=(0,1)).strip(),'OWN_PROCESS_STILL_PRESENT')
 def uid(text_value,expected,exclusive,label):
  proof=dict(bytes=len(text_value.encode('utf8')),lf=text_value.count('\n'),crlf=text_value.count('\r\n'),accepted=False)
  try:value=uid_rows(text_value,expected,exclusive);proof['accepted']=True;return value
  finally:(args.output/('uid-proof-'+label+'.json')).write_text(json.dumps(proof))
 def public(label,cleanup=False):
  path=text(['shell','pm','path','com.honor.forge.mobile'],label+'-path',cleanup=cleanup).strip();need(re.fullmatch(r'package:/data/app/[A-Za-z0-9_=/+.-]+/base\.apk',path) is not None,'FORMAL_PUBLIC_PATH');path=path[8:]
  code=installed_sha(text(['shell','sha256sum',path],label+'-sha',cleanup=cleanup),path);need(re.fullmatch('[0-9a-f]{64}',code) is not None,'FORMAL_HASH')
  metadata=text(['shell',"dumpsys package com.honor.forge.mobile | grep -E 'versionCode=|versionName=|lastUpdateTime='"],label+'-metadata',cleanup=cleanup);return dict(path=path,sha256=code,metadata=metadata)
 try:
  auth();need(initial['status']=='granted','FRESH_GRANT');active=dict(initial,status='in_use',startedAt=datetime.datetime.now(datetime.timezone.utc).isoformat());guard.compare_exchange(args.grant,initial,active,check=local_clock,fallback=dict(active,status="unknown"));claimed=True
  before=public('formal-before')
  for package in [PACKAGE,TEST]:need(not text(['shell','cmd','package','list','packages',package],'preexisting-'+package.split('.')[-1]).strip(),'PACKAGE_ALREADY_EXISTS')
  own_scope=True
  for key in ['target','instrumentation']:
   row=manifest['apks'][key];attempted.append(row['applicationId']);install_success(text(['install','-t',str(root/row['path'])],'install-'+key,90));path=text(['shell','pm','path',row['applicationId']],'installed-'+key).strip();need(re.fullmatch(r'package:/data/app/[A-Za-z0-9_=/+.-]+/base\.apk',path) is not None,'INSTALLED_PATH');path=path[8:];digest=installed_sha(text(['shell','sha256sum',path],'installed-sha-'+key),path);need(digest==row['sha256'],'INSTALLED_FULL_APK_SHA')
  uid_text=text(['shell','cmd','package','list','packages','-U',PACKAGE],'uids');target_uid=uid(uid_text,PACKAGE,False,'target');test_uid=uid(uid_text,TEST,False,'test')
  need(target_uid!=test_uid,'UID_TARGET_TEST_SHARED')
  for package,expected_uid in [(PACKAGE,target_uid),(TEST,test_uid)]:need(uid(text(['shell','cmd','package','list','packages','-U','--uid',str(expected_uid)],'exclusive-'+package.split('.')[-1]),package,True,'exclusive-'+package.split('.')[-1])==expected_uid,'UID_CHANGED')
  for i,subrun in enumerate(args.runs):
   text(['shell','am','force-stop',PACKAGE],'stop-case-'+str(i));absence(PACKAGE,'absent-case-'+str(i))
   case_end=time.monotonic()+45;nonce=hashlib.sha256((initial['runId']+':'+subrun+':'+str(i)).encode()).hexdigest()
   auth();clock.admit();directory=args.output/('%02d-case-'%clock.commands+str(i));used=True
   command=plan['instrumentationCommands'][i][:-1]+['-e','identityNonce',nonce,COMPONENT]
   instrument.begin([str(args.adb),'-s',SERIAL,*command],directory)
   try:
    path='no_backup/'+subrun+'/identity-ready.json';poll='for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32 33 34 35 36 37 38 39 40 41 42 43 44 45 46 47 48 49 50; do if [ -f '+path+' ]; then cat '+path+'; exit 0; fi; sleep 0.1; done; exit 1'
    ready=json.loads(text(['exec-out','run-as',PACKAGE,'sh','-c',poll],'ready-'+str(i),min(8,case_end-time.monotonic())))
    need(ready['runId']==subrun and ready['suite']==args.suite and type(ready['ordinal']) is int and ready['ordinal']==i and ready['nonce']==nonce and type(ready['pid']) is int and ready['pid']>0 and type(ready['uid']) is int and ready['uid']==target_uid,'READY_BINDING')
    need(instrument.process is not None and instrument.process.poll() is None,'LIVE_CLIENT_REQUIRED');pid=ready['pid'];episode=process_identity(text(['exec-out','run-as',PACKAGE,'cat','/proc/'+str(pid)+'/stat','/proc/'+str(pid)+'/status'],'live-process-'+str(i),min(3,case_end-time.monotonic())),pid,target_uid)
    need(type(ready['startTicks']) is int and ready['startTicks']==episode['startTicks'],'READY_EPISODE_CHANGED')
    need(instrument.process.poll() is None,'LIVE_CLIENT_REQUIRED')
    text(['exec-out','run-as',PACKAGE,'sh','-c','printf %s '+nonce+' > no_backup/'+subrun+'/identity-release.txt'],'release-'+str(i),min(2,case_end-time.monotonic()))
    instrument.finish(min(case_end-time.monotonic(),clock.remaining(),(datetime.datetime.fromisoformat(initial['expiresAt'])-datetime.datetime.now(datetime.timezone.utc)).total_seconds()))
    auth();response=(directory/'stdout').read_bytes();need(len(response)<=65536,'CASE_OUTPUT_LIMIT');response=response.decode('utf8')
    operations.append(dict(label='case-'+str(i),joined=not instrument.unknown,episode=episode,ready=ready))
   finally:
    if instrument.process is not None:instrument.close_owned()

   need(response.count('INSTRUMENTATION_CODE: -1')==1 and 'INSTRUMENTATION_RESULT: passed=true' in response,'INSTRUMENTATION_UNPROVED')
   summary=re.findall(r'^INSTRUMENTATION_RESULT: summarySha256=([0-9a-f]{64})\r?$',response,re.M);files=re.findall(r'^INSTRUMENTATION_RESULT: filesSha256=([0-9a-f]{64})\r?$',response,re.M);need(len(summary)==len(files)==1,'BINDER_HASHES')
   archive=invoke(['exec-out','run-as',PACKAGE,'tar','-C','no_backup','-cf','-',subrun],'archive-'+str(i),120);directory=collect_tar(archive,args.output/('collected-'+str(i)),subrun);need(sha(directory/'summary.json')==summary[0] and sha(directory/'files.json')==files[0],'COLLECTED_BOUND_HASHES')
   summary_json=oracle.load(directory/'summary.json');need(summary_json['uid']==target_uid and summary_json['pid']==episode['pid'] and summary_json.get('startTicks')==episode['startTicks'] and summary_json.get('identityNonce')==nonce and summary_json.get('runId')==subrun,'ACTUAL_TARGET_UID_JOIN');device_root=summary_json['deviceRoot'];need(pathlib.PurePosixPath(device_root).name==subrun,'ACTUAL_SUBRUN_OWNER');collected.append(oracle.check(directory,args.suite,i,device_root))
   answer=text(['shell','am','instrument','-w','-e','runId',subrun,'-e','mode','cleanup','-e','summarySha256',summary[0],'-e','filesSha256',files[0],'-e','authorization','fresh-device-grant-reviewed',COMPONENT],'own-cleanup-'+str(i),45);need('INSTRUMENTATION_RESULT: cleaned=true' in answer and answer.count('INSTRUMENTATION_CODE: -1')==1,'OWN_CLEANUP')
  need(sum(c['executeCalls'] for c in collected)==(87 if args.suite=='a' else 200),'PHASE_EXECUTE_COUNTS');passed=True
 except Exception as failure:
  body_error=type(failure).__name__+':'+str(failure);passed=False
 finally:
  error=body_error
  if claimed and used and own_scope and not child.unknown and not instrument.unknown:
   try:
    for package in [TEST,PACKAGE]:text(['shell','am','force-stop',package],'final-stop-'+package.split('.')[-1],cleanup=True);absence(package,'final-absence-'+package.split('.')[-1],True)
    for package in (reversed(attempted) if passed else []):
     install_success(text(['uninstall',package],'uninstall-'+package.split('.')[-1],40,True));need(not text(['shell','cmd','package','list','packages',package],'package-absence-'+package.split('.')[-1],cleanup=True).strip(),'UNINSTALL_UNPROVED')
    need(public('formal-after',True)==before,'FORMAL_CHANGED');cleanup_ok=True
   except Exception as failure:error=str(failure);passed=False
  result=dict(passed=passed and cleanup_ok,collected=collected,operations=operations,childUnknown=child.unknown or instrument.unknown,cleanupVerified=cleanup_ok,newPackagesRetainedForFailureEvidence=attempted if not passed else [],error=error,runId=initial['runId'],authorizationSha256=args.authority_sha256)
  result_path=args.output/'result.json';result_path.write_text(json.dumps(result,indent=2),encoding='utf8')
  if claimed and cleanup_ok and not child.unknown and not instrument.unknown:
   current=auth(True);terminal=dict(current,status='released',releasedAt=datetime.datetime.now(datetime.timezone.utc).isoformat(),result='passed' if result['passed'] else 'failed',terminalProof=dict(runId=initial['runId'],resultSha256=sha(result_path),authorizationSha256=args.authority_sha256));guard.compare_exchange(args.grant,current,terminal,check=lambda:local_clock(True),fallback=current)
 need(passed and cleanup_ok,'PHASE_FAILED');return 0

def main(argv=None):
 p=argparse.ArgumentParser();p.add_argument('--manifest',type=pathlib.Path);p.add_argument('--suite',choices=['a','b']);p.add_argument('--runs',nargs='*');p.add_argument('--validate-only',action='store_true');p.add_argument('--execute',action='store_true');p.add_argument('--grant',type=pathlib.Path);p.add_argument('--owner');p.add_argument('--conversation');p.add_argument('--authority-sha256');p.add_argument('--adb',type=pathlib.Path);p.add_argument('--output',type=pathlib.Path);a=p.parse_args(argv)
 if a.manifest is None:need(not a.execute,'EXECUTION_ARGUMENTS');print(json.dumps(dict(deviceUsed=False,mode='default-no-device')));return 0
 plan=validate_plan(json.loads(a.manifest.read_text(encoding='utf8')),a.suite,a.runs or [])
 if a.validate_only:need(not a.execute,'AMBIGUOUS_MODE');print(json.dumps(dict(deviceUsed=False,plan=plan)));return 0
 need(a.execute and all([a.grant,a.owner,a.conversation,a.authority_sha256,a.adb,a.output]),'EXECUTION_ARGUMENTS');return execute(a)
if __name__=='__main__':raise SystemExit(main())
