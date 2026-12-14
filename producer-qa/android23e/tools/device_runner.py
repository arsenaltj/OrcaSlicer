"""Producer-only runner. No import-time ADB; every command rechecks fresh root grant and occupancy."""
import argparse,datetime,json,pathlib,re,subprocess,tarfile,time
import device_guards as guard
from device_guards import PACKAGE,TEST,FORMAL,SERIAL,sha,need,inside,validate_run_id,validate_grant

COMPONENT=TEST+'/'+PACKAGE+'.SmokeInstrumentation'
SOURCE_ROOT=pathlib.Path(__file__).resolve().parents[1]

def collect_tar(archive,out,run):
    validate_run_id(run);out.mkdir(parents=True,exist_ok=False);total=0;seen=set()
    with tarfile.open(archive,'r:') as tar:
        for member in tar:
            need(member.isdir() or member.isfile(),'LINK_OR_SPECIAL_ARCHIVE')
            p=pathlib.PurePosixPath(member.name);need(p.parts and p.parts[0]==run,'WRONG_ARCHIVE_RUN')
            need(member.name not in seen,'DUPLICATE_ARCHIVE_PATH');seen.add(member.name)
            dest=inside(out,member.name.rstrip('/'));total+=member.size;need(total<=512*1024*1024 and len(seen)<=6000,'COLLECTION_LIMIT')
            if member.isdir():dest.mkdir(parents=True,exist_ok=True)
            else:
                dest.parent.mkdir(parents=True,exist_ok=True)
                with tar.extractfile(member) as i,dest.open('xb') as o:
                    while True:
                        b=i.read(65536)
                        if not b:break
                        o.write(b)
    root=out/run;inventory=guard.read_json(root/'files.json');need(isinstance(inventory,list) and len(inventory)<=5000,'FILES_INVENTORY');expected={'files.json'}
    for row in inventory:
        f=inside(root,row['path']);need(f.is_file() and f.stat().st_size==row['bytes'] and sha(f)==row['sha256'],'COLLECTED_HASH');expected.add(row['path'])
    actual={str(p.relative_to(root)).replace('\\','/') for p in root.rglob('*') if p.is_file()};need(expected==actual,'COLLECTED_SET');return root

def main():
    p=argparse.ArgumentParser();p.add_argument('--grant',required=True,type=pathlib.Path);p.add_argument('--manifest',required=True,type=pathlib.Path);p.add_argument('--evidence',required=True,type=pathlib.Path);p.add_argument('--adb',required=True,type=pathlib.Path);p.add_argument('--owner',required=True);p.add_argument('--conversation',required=True);p.add_argument('--validate-only',action='store_true');a=p.parse_args()
    need(re.fullmatch(r'[A-Za-z0-9_.-]+',a.conversation),'CONVERSATION_FORMAT')
    need(a.evidence.resolve().is_relative_to(guard.ARTIFACTS/guard.TASK/'evidence'),'EVIDENCE_LOCATION')
    def auth():return guard.authorize(a.grant,a.manifest,a.owner,a.conversation,a.adb,SOURCE_ROOT)
    if a.validate_only:
        current=auth();print(json.dumps({'validated':True,'deviceCommandsExecuted':False,'runId':current['grant']['runId']}));return
    a.evidence.mkdir(parents=True,exist_ok=False)
    operations=[];installed=[];attempted=[];collected=None;before=None;after=None;phase='authorization';error=None;ok=False;claimed=False;device_used=False;cleanup_ok=True;released=False;deadline=None;run_id=None;grant=None
    def invoke(args,label,timeout=60,binary=False,cleanup=False,text_filter=None):
        nonlocal phase,device_used
        phase=label;current=auth();need(current['grant']['runId']==run_id,'GRANT_RUN_CHANGED')
        remaining=min(deadline-time.monotonic(),current['seconds'])-(0 if cleanup else 180);need(remaining>0,'DEVICE_WINDOW_OR_CLEANUP_RESERVE')
        command=[str(a.adb),'-s',SERIAL,*args];entry={'phase':label,'command':command,'startedAt':datetime.datetime.now(datetime.timezone.utc).isoformat(),'grantSha256':current['grantSha256'],'owner':a.owner,'conversation':a.conversation};operations.append(entry);device_used=True
        out_path=a.evidence/(label+('.bin' if binary else '.log'))
        try:
            if text_filter:
                q=subprocess.run(command,stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=min(timeout,remaining));entry['exitCode']=q.returncode;entry['stdoutSha256']=guard.hashlib.sha256(q.stdout).hexdigest();need(len(q.stdout)<=2*1024*1024 and q.returncode==0,'PUBLIC_METADATA_COMMAND_FAILED');text=text_filter(q.stdout.decode('utf-8',errors='strict'));out_path.write_text(text,encoding='utf-8');return text
            with out_path.open('wb') as out:q=subprocess.run(command,stdout=out,stderr=subprocess.STDOUT,timeout=min(timeout,remaining))
            entry['exitCode']=q.returncode;need(q.returncode==0,'ADB_FAILED_'+label)
            return None if binary else out_path.read_text(encoding='utf-8',errors='strict')
        except subprocess.TimeoutExpired:
            entry['timeout']=True;entry['deviceTeardownObserved']=False;entry['note']='Local adb subprocess timeout/termination is not device IO-close or native-cancel evidence.';raise
    def public_package(label):
        paths=invoke(['shell','pm','path',FORMAL],label+'-paths',cleanup=True);rows=[x[len('package:'):].strip() for x in paths.splitlines() if x.startswith('package:')];need(rows and len(rows)<=20,'FORMAL_PUBLIC_APK_SET')
        metadata=invoke(['shell','dumpsys','package',FORMAL],label+'-metadata',cleanup=True,text_filter=guard.public_metadata);code=[]
        for i,path in enumerate(rows):
            guard.installed_path(path,FORMAL,True);name=label+'-public-code-'+str(i);file=a.evidence/(name+'.bin')
            try:
                invoke(['exec-out','cat',path],name,90,True,True)
                with file.open('rb') as f:need(f.read(2)==b'PK' and file.stat().st_size>=1024,'FORMAL_APK_NOT_ZIP')
                code.append({'path':path,'bytes':file.stat().st_size,'sha256':sha(file)})
            finally:
                if file.exists():file.unlink() # Exact own temporary public-code copy; keep only hashes, never account logs.
        result={'metadata':metadata,'publicApks':code};(a.evidence/(label+'.json')).write_text(json.dumps(result,indent=2));return result
    try:
        current=auth();grant=current['grant'];manifest=current['manifest'];run_id=grant['runId'];deadline=time.monotonic()+current['seconds']
        guard.update_status(a.grant,a.owner,a.conversation,'in_use',{'startedAt':datetime.datetime.now(datetime.timezone.utc).isoformat()});claimed=True
        device={'abi':invoke(['shell','getprop','ro.product.cpu.abilist'],'abi'),'api':invoke(['shell','getprop','ro.build.version.sdk'],'api'),'model':invoke(['shell','getprop','ro.product.model'],'model')};invoke(['shell','cat','/proc/meminfo'],'memory');need('arm64-v8a' in device['abi'] and int(device['api'].strip())>=24,'DEVICE_ABI_API')
        before=public_package('formal-before')
        listed=invoke(['shell','pm','list','packages',PACKAGE],'existing');existing=set(re.findall(r'^package:(\S+)\s*$',listed,re.M));need(not (existing&{PACKAGE,TEST}),'PACKAGE_ALREADY_EXISTS_NO_REPLACE')
        for key in ('target','instrumentation'):
            fresh=auth();package=PACKAGE if key=='target' else TEST;attempted.append(package);text=invoke(['install','--no-streaming',str(fresh['apks'][key])],'install-'+key,180);guard.install_success(text);installed.append(package)
        for key,package in [('target',PACKAGE),('instrumentation',TEST)]:
            text=invoke(['shell','pm','path',package],'path-'+key);rows=[x[len('package:'):].strip() for x in text.splitlines() if x.startswith('package:')];need(len(rows)==1,'INSTALLED_SINGLE_APK_REQUIRED');path=guard.installed_path(rows[0],package)
            invoke(['exec-out','cat',path],'installed-'+key,120,True);need(sha(a.evidence/('installed-'+key+'.bin'))==manifest['apks'][key]['sha256'],'INSTALLED_APK_BYTES')
        output=invoke(['shell','am','instrument','-w','-r','-e','runId',run_id,'-e','authorization','fresh-device-grant-reviewed',COMPONENT],'instrumentation',1380)
        invoke(['exec-out','run-as',PACKAGE,'tar','-cf','-','-C','no_backup',run_id],'run-archive',120,True);phase='validate-collected-evidence';collected=collect_tar(a.evidence/'run-archive.bin',a.evidence/'collected',run_id)
        need('INSTRUMENTATION_CODE: -1' in output and 'INSTRUMENTATION_FAILED' not in output,'INSTRUMENTATION_STATUS')
        summary=guard.read_json(collected/'summary.json');need(summary['passed'] is True and summary['groups']==['H'+str(i).zfill(2) for i in range(1,12)],'PARTIAL_SUITE')
        for key,file in [('summarySha256','summary.json'),('filesSha256','files.json')]:need(re.findall(r'INSTRUMENTATION_RESULT: '+key+r'=([a-f0-9]{64})',output)==[sha(collected/file)],'BINDER_FILE_DIGEST')
        if grant.get('allowRunCleanup') is True:
            output=invoke(['shell','am','instrument','-w','-r','-e','mode','cleanup','-e','runId',run_id,'-e','summarySha256',sha(collected/'summary.json'),'-e','filesSha256',sha(collected/'files.json'),'-e','authorization','fresh-device-grant-reviewed',COMPONENT],'own-run-cleanup',60,cleanup=True);need('INSTRUMENTATION_CODE: -1' in output and 'INSTRUMENTATION_RESULT: cleaned=true' in output,'OWN_CLEANUP_FAILED')
        ok=True
    except Exception as exc:error={'phase':phase,'type':type(exc).__name__,'message':str(exc)};ok=False
    finally:
        for package in reversed(attempted):
            try:
                invoke(['shell','am','force-stop',package],'stop-'+package.split('.')[-1],20,cleanup=True)
                if grant.get('allowUninstall') is True and collected is not None:guard.install_success(invoke(['uninstall',package],'uninstall-'+package.split('.')[-1],40,cleanup=True))
            except Exception as exc:operations.append({'cleanupFailure':str(exc),'package':package});cleanup_ok=False;ok=False
        if device_used:
            try:
                after=public_package('formal-finally-after')
                if before is not None:need(before==after,'FORMAL_PUBLIC_CODE_OR_METADATA_CHANGED')
                else:ok=False;operations.append({'formalIdentity':'baseline_incomplete; finally-after saved, unchanged not claimed'})
            except Exception as exc:operations.append({'formalFinallyFailure':str(exc)});cleanup_ok=False;ok=False
        if claimed and cleanup_ok:
            try:
                auth();guard.update_status(a.grant,a.owner,a.conversation,'released',{'releasedAt':datetime.datetime.now(datetime.timezone.utc).isoformat(),'cleanupVerified':True,'suitePassed':ok});released=True
            except Exception as exc:operations.append({'releaseBlocked':str(exc)});ok=False
        result={'passed':ok,'error':error,'actualFinalPhase':phase,'installAttempted':attempted,'installSuccess':installed,'residualPackages':'retained unless explicitly authorized uninstall succeeded; inspect operations','collected':str(collected) if collected else None,'deviceUsed':device_used,'grantReleased':released,'cleanupVerified':cleanup_ok and released,'formalBefore':before,'formalAfter':after,'operations':operations,'scope':'producer-only device smoke, no MainApp CAS/cancel/GC/performance; no raw account logs or source cache payloads'}
        (a.evidence/'runner-result.json').write_text(json.dumps(result,indent=2))
    if not ok:raise SystemExit(1)

if __name__=='__main__':main()
