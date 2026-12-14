"""Host-only offline build. Never invokes ADB, SDK execute, Core build or changes frozen producer."""
import argparse, datetime, hashlib, json, os, pathlib, re, shlex, shutil, subprocess, sys, zipfile, time, uuid

ROOT = pathlib.Path(__file__).resolve().parents[1]
WORK = ROOT.parents[1]
TASK = pathlib.Path('D:/Codex/artifacts/task-20261112-tablet-pro-project')
PRODUCER = TASK/'evidence/android23e-producer-20261114/sdk-project-tool-context-android23e-f977d42abaeb'
MANIFEST = '7dc7531fac99e93f38c0b3892e53666c94b5bb42926268fb4f31113b9c289a81'
SDK_SHA = 'd05c4b2d8dcd1beef510c7b9793578d0045753287551d9bf8e57e052c87b59dd'
OUT = ROOT/'out'
PARAMETER_MODE=False
BUILD_T0=None
PARAMETER_REPO=None
# Exact Google Maven TLS bytes/official .sha1 reconciled2026-11-15, receipt in task evidence.
TRANSFORM_BASE='com/android/tools/build/transform-api/2.0.0-deprecated-use-gradle-api/transform-api-2.0.0-deprecated-use-gradle-api.'
PINNED_CACHE={TRANSFORM_BASE+'jar':'4de4a3d05e1c534c2db9e4588bf34082bb2bd232d8abb9727c430290ce225740',TRANSFORM_BASE+'pom':'7c62f3856e8abca1d79257925f26c12668693f5d95904056bbac88605cfd8575'}

def sha(p):
    h=hashlib.sha256()
    with pathlib.Path(p).open('rb') as stream:
        for b in iter(lambda:stream.read(1024*1024),b''):h.update(b)
    return h.hexdigest()

def dump(p,v):
    pathlib.Path(p).parent.mkdir(parents=True,exist_ok=True)
    pathlib.Path(p).write_text(json.dumps(v,indent=2)+'\n',encoding='utf-8')

def require(c,m):
    if not c:raise RuntimeError(m)

def copy_expected(source,dest,expected):
    source,dest=pathlib.Path(source),pathlib.Path(dest)
    require(source.is_file() and sha(source)==expected,'SOURCE_IDENTITY:'+str(source))
    dest.parent.mkdir(parents=True,exist_ok=True)
    with source.open('rb') as i,dest.open('wb') as o:shutil.copyfileobj(i,o)
    require(sha(dest)==expected and sha(source)==expected,'COPIED_IDENTITY:'+str(dest))

def source_map():
    return {str(p.relative_to(ROOT)).replace('\\','/'):sha(p) for p in ROOT.rglob('*') if p.is_file() and not any(x in ('out','build','.gradle','__pycache__') for x in p.relative_to(ROOT).parts) and p.name!='local.properties'}

def run_parameter_job(command,log,env,limit):
    """Assign suspended launcher before any fork; observe its exact OS job only.
    No kill-on-close and no process-name matching. Unknown descendants survive
    for explicit inspection, and never produce a successful build proof.
    """
    import ctypes,msvcrt
    from ctypes import wintypes as w
    require(os.name=='nt','WINDOWS_JOB_REQUIRED')
    k=ctypes.WinDLL('kernel32',use_last_error=True)
    class Startup(ctypes.Structure):
        _fields_=[('cb',w.DWORD),('reserved',w.LPWSTR),('desktop',w.LPWSTR),('title',w.LPWSTR),('x',w.DWORD),('y',w.DWORD),('xs',w.DWORD),('ys',w.DWORD),('xc',w.DWORD),('yc',w.DWORD),('fill',w.DWORD),('flags',w.DWORD),('show',w.WORD),('reservedSize',w.WORD),('reservedBytes',ctypes.c_void_p),('stdin',w.HANDLE),('stdout',w.HANDLE),('stderr',w.HANDLE)]
    class Process(ctypes.Structure):_fields_=[('process',w.HANDLE),('thread',w.HANDLE),('pid',w.DWORD),('tid',w.DWORD)]
    class Accounting(ctypes.Structure):_fields_=[('user',ctypes.c_longlong),('kernel',ctypes.c_longlong),('periodUser',ctypes.c_longlong),('periodKernel',ctypes.c_longlong),('faults',w.DWORD),('total',w.DWORD),('active',w.DWORD),('terminated',w.DWORD)]
    k.CreateJobObjectW.argtypes=[ctypes.c_void_p,w.LPCWSTR];k.CreateJobObjectW.restype=w.HANDLE
    k.AssignProcessToJobObject.argtypes=[w.HANDLE,w.HANDLE];k.AssignProcessToJobObject.restype=w.BOOL
    k.QueryInformationJobObject.argtypes=[w.HANDLE,ctypes.c_int,ctypes.c_void_p,w.DWORD,ctypes.c_void_p];k.QueryInformationJobObject.restype=w.BOOL
    k.CreateProcessW.argtypes=[w.LPCWSTR,w.LPWSTR,ctypes.c_void_p,ctypes.c_void_p,w.BOOL,w.DWORD,ctypes.c_void_p,w.LPCWSTR,ctypes.POINTER(Startup),ctypes.POINTER(Process)];k.CreateProcessW.restype=w.BOOL
    k.DuplicateHandle.argtypes=[w.HANDLE,w.HANDLE,w.HANDLE,ctypes.POINTER(w.HANDLE),w.DWORD,w.BOOL,w.DWORD];k.DuplicateHandle.restype=w.BOOL
    k.ResumeThread.argtypes=[w.HANDLE];k.ResumeThread.restype=w.DWORD
    k.WaitForSingleObject.argtypes=[w.HANDLE,w.DWORD];k.WaitForSingleObject.restype=w.DWORD
    k.GetExitCodeProcess.argtypes=[w.HANDLE,ctypes.POINTER(w.DWORD)];k.GetExitCodeProcess.restype=w.BOOL
    k.TerminateProcess.argtypes=[w.HANDLE,w.UINT];k.TerminateProcess.restype=w.BOOL
    k.CloseHandle.argtypes=[w.HANDLE];k.CloseHandle.restype=w.BOOL
    args=[str(x) for x in command];application=args[0];line=subprocess.list2cmdline(args)
    if pathlib.Path(application).suffix.lower() in ('.bat','.cmd'):
        application=str(pathlib.Path(os.environ['SystemRoot'])/'System32/cmd.exe');line='"'+application+'" /d /s /c "'+line+'"'
    environment=env or os.environ.copy();block=ctypes.create_unicode_buffer('\0'.join(key+'='+value for key,value in sorted(environment.items(),key=lambda x:x[0].upper()))+'\0\0')
    info={'command':args,'application':application,'cwd':str(ROOT),'timeoutSeconds':limit,'unknown':False,'jobAssignedBeforeResume':False,'startedAt':datetime.datetime.now(datetime.timezone.utc).isoformat()};pi=Process();job=None;duplicates=[];started=time.monotonic();code=w.DWORD();resumed=False
    with pathlib.Path(log).open('wb') as stream,open(os.devnull,'rb') as null:
        try:
            job=k.CreateJobObjectW(None,None);require(bool(job),'CREATE_OWN_JOB')
            def duplicate(file):
                handle=w.HANDLE();require(k.DuplicateHandle(w.HANDLE(-1),w.HANDLE(msvcrt.get_osfhandle(file.fileno())),w.HANDLE(-1),ctypes.byref(handle),0,True,2),'DUPLICATE_OWN_IO');duplicates.append(handle);return handle
            si=Startup();si.cb=ctypes.sizeof(si);si.flags=0x100;si.stdin=duplicate(null);si.stdout=duplicate(stream);si.stderr=si.stdout
            require(k.CreateProcessW(application,ctypes.create_unicode_buffer(line),None,None,True,0x08000000|0x400|0x4,block,str(ROOT),ctypes.byref(si),ctypes.byref(pi)),'CREATE_SUSPENDED_OWN_PROCESS:'+str(ctypes.get_last_error()))
            info['pid']=pi.pid;require(k.AssignProcessToJobObject(job,pi.process),'ASSIGN_OWN_JOB');info['jobAssignedBeforeResume']=True
            require(k.ResumeThread(pi.thread)!=0xffffffff,'RESUME_OWN_PROCESS');resumed=True
            while True:
                state=Accounting();require(k.QueryInformationJobObject(job,1,ctypes.byref(state),ctypes.sizeof(state),None),'QUERY_OWN_JOB');info.update(totalOwnedProcesses=state.total,activeOwnedProcesses=state.active)
                wait=k.WaitForSingleObject(pi.process,0);require(wait in (0,258),'WAIT_OWN_PROCESS')
                if wait==0 and state.active==0:break
                if time.monotonic()-started>=limit:
                    info['unknown']=True
                    if wait==258:require(k.TerminateProcess(pi.process,124),'TERMINATE_IDENTIFIED_LAUNCHER');k.WaitForSingleObject(pi.process,10000)
                    raise RuntimeError('BUILD_JOB_TIMEOUT_DESCENDANTS_UNPROVED')
                time.sleep(.025)
            require(k.GetExitCodeProcess(pi.process,ctypes.byref(code)),'OWN_EXIT_CODE');info['exitCode']=code.value;info['allOwnedExited']=True
        except BaseException:
            info['unknown']=True
            if pi.process and not resumed:k.TerminateProcess(pi.process,125);k.WaitForSingleObject(pi.process,10000)
            raise
        finally:
            if job and info.get('activeOwnedProcesses',0):
                ids=ctypes.create_string_buffer(8+8*1024)
                if k.QueryInformationJobObject(job,3,ids,len(ids),None):
                    import struct
                    count=struct.unpack_from('<II',ids.raw)[1];info['ownedMemberPidsAtClose']=list(struct.unpack_from('<'+'Q'*count,ids.raw,8)) if count<=1024 else []
                else:info['memberListUnknown']=True
            for handle in [pi.thread,pi.process,*duplicates,job]:
                if handle and not k.CloseHandle(handle):info['unknown']=True
            info['seconds']=time.monotonic()-started;dump(str(log)+'.child.json',info)
    require(not info['unknown'],'OWN_JOB_CLOSE_UNPROVED');require(code.value==0,'COMMAND_FAILED:'+str(command[0])+':'+str(log))

def run(command,log,env=None):
    if not PARAMETER_MODE:
        with pathlib.Path(log).open('wb') as f:p=subprocess.run([str(x) for x in command],cwd=ROOT,env=env,stdout=f,stderr=subprocess.STDOUT)
        require(p.returncode==0,'COMMAND_FAILED:'+str(command[0])+':'+str(log));return
    remaining=900-(time.monotonic()-BUILD_T0);limit=min(600 if 'gradle' in pathlib.Path(command[0]).name.lower() else 45,remaining);require(limit>0,'OFFLINE_TOTAL_BUDGET')
    run_parameter_job(command,log,env,limit);require(time.monotonic()-BUILD_T0<=900,'OFFLINE_TOTAL_BUDGET')

def free_ram():
    import ctypes
    class Status(ctypes.Structure):_fields_=[('length',ctypes.c_uint32),('load',ctypes.c_uint32)]+[(n,ctypes.c_uint64) for n in ('total','avail','pageTotal','pageAvail','virtualTotal','virtualAvail','extended')]
    s=Status();s.length=ctypes.sizeof(s);require(ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(s))!=0,'MEMORY_STATUS');return s.avail

RECOVERY_PLAN=TASK/'evidence/gradle-recovery-analysis-20261116/recovery-plan.json'
RECOVERY_PLAN_SHA='787127e4e682f5dec210a4e7821e1e065ffc11cd44b6319e5aa40bc7a1e1ea1a'

def fixed_parameter_maven(evidence):
    """Only the independently frozen1633-coordinate closure; never cache union."""
    require(sha(RECOVERY_PLAN)==RECOVERY_PLAN_SHA,'RECOVERY_PLAN_CHANGED')
    plan=json.loads(RECOVERY_PLAN.read_text(encoding='utf-8')); provenance=plan['publishedProvenance']
    for name in ('manifest','lineage','buildProof'):
        require(sha(provenance[name+'CanonicalPath'])==provenance[name+'Sha256'],'RECOVERY_PROVENANCE_CHANGED')
    manifest=json.loads(pathlib.Path(provenance['manifestCanonicalPath']).read_text(encoding='utf-8'))
    lineage=json.loads(pathlib.Path(provenance['lineageCanonicalPath']).read_text(encoding='utf-8'))
    proof=json.loads(pathlib.Path(provenance['buildProofCanonicalPath']).read_text(encoding='utf-8'))
    require(manifest['files']['evidence/build/offline-maven-lineage.json']['sha256']==provenance['lineageSha256'] and manifest['buildProofSha256']==provenance['buildProofSha256'],'RECOVERY_MANIFEST_BINDING')
    rows=plan['records']; require(len(rows)==1633 and len({r['coordinate'] for r in rows})==1633 and set(lineage)=={r['coordinate'] for r in rows},'RECOVERY_SET')
    global PARAMETER_REPO
    repo=OUT/('pm-'+uuid.uuid4().hex[:8]); repo.mkdir(parents=True,exist_ok=False); PARAMETER_REPO=repo
    dump(evidence/'repository-initial.json',{'path':str(repo),'initialEmpty':not any(repo.iterdir()),'fixedRecoveryPlanSha256':RECOVERY_PLAN_SHA})
    records={}
    for row in rows:
        rel=row['coordinate']; expected=row['expectedSha256']; source=pathlib.Path(row['selectedCanonicalSource']); rp=pathlib.PurePosixPath(rel)
        require(not rp.is_absolute() and '..' not in rp.parts and '\\' not in rel and row['destinationRelative']==rel,'RECOVERY_COORDINATE')
        old=lineage[rel]; require(old['sha256']==expected,'RECOVERY_LINEAGE_MEMBER')
        for phase in ('inputsBefore','inputsAfter'): require(proof[phase].get(row['provenance']['proofBeforePath' if phase=='inputsBefore' else 'proofAfterPath'])==expected,'RECOVERY_PROOF_MEMBER')
        require(sha(source)==expected,'RECOVERY_SELECTED_SOURCE_CHANGED')
        dest=repo/rel; require(not dest.exists(),'RECOVERY_DESTINATION_EXISTS'); copy_expected(source,dest,expected)
        records[rel]={'source':str(source),'sha256':expected,'path':str(dest),'category':row['category'],'fixedRecoveryPlanSha256':RECOVERY_PLAN_SHA}
    verify_parameter_repo(records)
    dump(evidence/'offline-maven-excluded.json',[]); dump(evidence/'offline-maven-lineage.json',records)
    dump(evidence/'fixed-recovery-provenance.json',provenance)
    return records

def offline_maven(evidence):
    """Re-layout existing exact cached POM/JAR/module bytes, without mutating the shared cache."""
    if PARAMETER_MODE:return fixed_parameter_maven(evidence)
    receipt=TASK/'evidence/producer-harness-android23e-20261115/official-transform-api'
    for ext in ('jar','pom'):
        raw=(receipt/('transform-api.'+ext)).read_bytes();require(hashlib.sha256(raw).hexdigest()==PINNED_CACHE[TRANSFORM_BASE+ext],'OFFICIAL_RECEIPT_SHA256');require(hashlib.sha1(raw).hexdigest()==(receipt/('transform-api.'+ext+'.sha1')).read_text().strip(),'OFFICIAL_SHA1_MISMATCH')
    global PARAMETER_REPO
    cache=pathlib.Path.home()/'.gradle/caches/modules-2/files-2.1';repo=OUT/('pm-'+uuid.uuid4().hex[:8]) if PARAMETER_MODE else OUT/'offline-maven';records={};excluded=[]
    if PARAMETER_MODE:repo.mkdir(parents=True,exist_ok=False);PARAMETER_REPO=repo;dump(evidence/'repository-initial.json',{'path':str(repo),'initialEmpty':not any(repo.iterdir())})
    for f in sorted(cache.glob('*/*/*/*/*')):
        if not f.is_file():continue
        group,artifact,version,digest,filename=f.relative_to(cache).parts
        rel='/'.join([*group.split('.'),artifact,version,filename]);expected=sha(f)
        if rel in PINNED_CACHE and expected!=PINNED_CACHE[rel]:excluded.append({'source':str(f),'sha256':expected,'coordinate':rel,'reason':'does not match exact official Google Maven bytes'});continue
        if rel in records:require(records[rel]['sha256']==expected,'CACHE_COORDINATE_CONFLICT:'+rel);continue
        dest=repo/rel
        if dest.exists():require(sha(dest)==expected,'LOCAL_MAVEN_CHANGED:'+rel)
        else:copy_expected(f,dest,expected)
        records[rel]={'source':str(f),'sha256':expected,'path':str(dest)}
    if PARAMETER_MODE:
        # The previously verified official receipt is an immutable offline input,
        # even when a later cache eviction removes its shared Gradle entry.
        for coordinate,expected in PINNED_CACHE.items():
            if coordinate in records:continue
            source=receipt/('transform-api.'+coordinate.rsplit('.',1)[1]);require(sha(source)==expected,'OFFICIAL_RECEIPT_CHANGED')
            dest=repo/coordinate
            if dest.exists():require(sha(dest)==expected,'LOCAL_MAVEN_CHANGED:'+coordinate)
            else:copy_expected(source,dest,expected)
            records[coordinate]={'source':str(source),'sha256':expected,'path':str(dest),'provenance':'previous immutable official Google receipt; no network'}
    require(all(k in records and records[k]['sha256']==v for k,v in PINNED_CACHE.items()),'OFFICIAL_PIN_NOT_PRESENT')
    dump(evidence/'offline-maven-excluded.json',excluded);dump(evidence/'offline-maven-lineage.json',records);return records

def verify_parameter_repo(records):
    actual={str(f.relative_to(PARAMETER_REPO)).replace('\\','/'):sha(f) for f in PARAMETER_REPO.rglob('*') if f.is_file()}
    require(actual=={name:row['sha256'] for name,row in records.items()},'PARAMETER_REPOSITORY_CLOSURE')
    return actual

def dep_paths(file):
    first=pathlib.Path(file).read_text().replace('\\\n',' ').split('\n\n',1)[0]
    parts=re.split(r':\s+',first,maxsplit=1);require(len(parts)==2,'INVALID_DEPFILE')
    return [pathlib.Path(x) for x in shlex.split(parts[1])]

def norm(p):return str(pathlib.Path(p).resolve()).replace('\\','/').lower()

def parameter_closure(manifest):
    allowed_docs={'Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md','docs/coordination/current-development.md'}
    protected={f:h for f,h in manifest['sourceIdentity']['files'].items() if f not in allowed_docs}
    require(len(protected)==49,'EXACT_SDK49')
    provenance49=dict(protected)
    metadata='Docs/architecture/review-map.json'
    require(sha(WORK/metadata)=='732499e5a2ee7ccbc26d7435852e5397df02d720cce9b3f0978f9a841c9a7c1f','REVIEW_MAP_CURRENT_CHANGED')
    metadata_before=protected.pop(metadata)
    require(len(protected)==48,'EXACT_COMPILE_RUNTIME48')
    for f,h in protected.items():require(sha(WORK/f)==h,'COMPILE_RUNTIME48_CHANGED:'+f)
    old=json.loads((TASK/'evidence/parameter-host-b-20261116/candidate01/identity.json').read_text())
    host={r['path']:r['sha256'] for r in old['files']}
    for f in ['tests/write_project_parameter_capability_batch.py','tests/check_project_parameter_capabilities.py']:require(sha(WORK/f)==host[f],'HOST_SCRIPT_CHANGED:'+f)
    return {'producerProvenance49':provenance49,'compileRuntime48':protected,'currentMetadata':{metadata:sha(WORK/metadata)},'metadataBefore':{metadata:metadata_before},'consumerHead':subprocess.check_output(['git','rev-parse','HEAD'],cwd=WORK).decode().strip(),'host5Before':host,'host5Current':{f:sha(WORK/f) for f in host}}

def main():
    p=argparse.ArgumentParser();p.add_argument('--evidence',type=pathlib.Path,required=True);p.add_argument('--parameters',action='store_true');a=p.parse_args();require(not a.parameters or not a.evidence.exists(),'FRESH_PARAMETER_BUILD_EVIDENCE');a.evidence.mkdir(parents=True,exist_ok=True);OUT.mkdir(exist_ok=True)
    global PARAMETER_MODE,BUILD_T0
    PARAMETER_MODE=a.parameters;BUILD_T0=time.monotonic()
    require(free_ram()>=int(2.5*1024**3),'FREE_RAM_BELOW_2_5_GIB')
    require(sha(PRODUCER/'producer-manifest.json')==MANIFEST,'PRODUCER_MANIFEST')
    m=json.loads((PRODUCER/'producer-manifest.json').read_text());before=source_map()
    if a.parameters:parameter_closure(m)
    else:
        for f,s in m['sourceIdentity']['files'].items():require(sha(WORK/f)==s,'FROZEN_SDK_SOURCE_CHANGED:'+f)
    sdk=pathlib.Path(os.environ.get('ANDROID_HOME',str(pathlib.Path.home()/'AppData/Local/Android/Sdk')))
    ndk=sdk/'ndk/28.2.13676358';bin=ndk/'toolchains/llvm/prebuilt/windows-x86_64/bin'
    jdk=pathlib.Path('C:/Program Files/Microsoft/jdk-21.0.12.101-hotspot');gradles=list((pathlib.Path.home()/'.gradle/wrapper/dists/gradle-8.14.6-bin').glob('*/gradle-8.14.6/bin/gradle.bat'));require(len(gradles)==1,'GRADLE_DISTRIBUTION')
    gradle=gradles[0];stage=OUT/'staged';libs=stage/'jniLibs/arm64-v8a';assets=stage/'assets'
    env=os.environ.copy();env['JAVA_HOME']=str(jdk);env['ANDROID_HOME']=str(sdk);env['ANDROID_SDK_ROOT']=str(sdk)
    maven=offline_maven(a.evidence)
    extra=['-PproducerParameterRepo='+str(PARAMETER_REPO)] if a.parameters else []
    if a.parameters:verify_parameter_repo(maven)
    key=OUT/'harness-debug.jks'
    if not key.exists():run([jdk/'bin/keytool.exe','-genkeypair','-keystore',key,'-storepass','android','-keypass','android','-alias','producerqa23e','-dname','CN=isolated-producer23e-QA','-keyalg','RSA','-keysize','2048','-validity','30','-noprompt'],a.evidence/'keytool.log')
    # Resolve the already installed offline plugin graph before capturing actual build inputs.
    run([gradle,'--offline','--no-daemon','--max-workers=1','--console=plain','recordBuildClasspath',*extra],a.evidence/'gradle-classpath.log',env)
    classpath=json.loads((OUT/'gradle-classpath.json').read_text())
    if a.parameters:require(all(row['sha256'] in {v['sha256'] for v in maven.values()} for row in classpath),'UNBOUND_RESOLVED_CLASSPATH')
    sdkrel='android/arm64-v8a/liborca_mobile_slicing_sdk_c.so';header='include/orca/mobile/slicing_sdk_c.h'
    require(m['files'][sdkrel]['sha256']==SDK_SHA,'SDK_EXPECTED')
    copy_expected(PRODUCER/sdkrel,libs/'liborca_mobile_slicing_sdk_c.so',SDK_SHA)
    copy_expected(PRODUCER/header,stage/header,m['files'][header]['sha256'])
    fixtures=json.loads((ROOT/'fixtures.json').read_text())
    for f in fixtures['fixtures']:
        src=TASK/f['source'];require(src.stat().st_size==f['bytes'],'FIXTURE_SIZE');copy_expected(src,assets/f['name'],f['sha256'])
    copy_expected(ROOT/'fixtures.json',assets/'fixtures.json',sha(ROOT/'fixtures.json'))
    if a.parameters:
        for name in ['parameter-a.json','parameter-b.json']:
            source=ROOT/'app/src/main/assets/parameters'/name;copy_expected(source,assets/name,sha(source))
    commands=[];compiler=bin/'clang.exe';shim=libs/'libproducerqa23e.so';dep=OUT/'shim.d';object_file=OUT/'bridge.o'
    tools=[pathlib.Path(os.environ['SystemRoot'])/'System32/cmd.exe',pathlib.Path(os.environ['SystemRoot'])/'System32/kernel32.dll',compiler,bin/'ld.lld.exe',bin/'llvm-readelf.exe',jdk/'bin/java.exe',jdk/'bin/javac.exe',jdk/'bin/keytool.exe',jdk/'bin/server/jvm.dll',jdk/'lib/modules',key,gradle,sdk/'platforms/android-35/android.jar',sdk/'platforms/android-35/core-for-system-modules.jar',sdk/'build-tools/35.0.0/aapt2.exe',sdk/'build-tools/35.0.0/apksigner.bat',sdk/'build-tools/35.0.0/lib/apksigner.jar',sdk/'build-tools/35.0.0/lib/d8.jar',ndk/'source.properties']
    sysheaders=ndk/'toolchains/llvm/prebuilt/windows-x86_64/sysroot/usr/include'
    builtin=ndk/'toolchains/llvm/prebuilt/windows-x86_64/lib/clang'
    linkroots=[ndk/'toolchains/llvm/prebuilt/windows-x86_64/sysroot/usr/lib/aarch64-linux-android/24',builtin]
    distribution=gradle.parents[1]
    aapt_extracted=list((pathlib.Path.home()/'.gradle/caches/8.14.6/transforms').glob('*/transformed/aapt2-8.11.1-12782657-windows/aapt2.exe'))
    input_files=[*tools,*[f for f in distribution.rglob('*') if f.is_file()],*aapt_extracted,*[f for f in sysheaders.rglob('*') if f.is_file()],*[f for root in linkroots for f in root.rglob('*') if f.is_file()],*[ROOT/f for f in before],stage/header,PRODUCER/sdkrel,*[pathlib.Path(f['path']) for f in classpath],*[pathlib.Path(f['path']) for f in maven.values()],*[assets/f['name'] for f in fixtures['fixtures']],ROOT/'fixtures.json']
    if a.parameters:
        input_files.extend(assets/name for name in ['parameter-a.json','parameter-b.json'])
        input_files.append(RECOVERY_PLAN)
        recovery=json.loads(RECOVERY_PLAN.read_text(encoding='utf-8'))['publishedProvenance']
        input_files.extend(pathlib.Path(recovery[k+'CanonicalPath']) for k in ('manifest','lineage','buildProof'))
        closure_before=parameter_closure(m);input_files.extend(WORK/f for f in set(closure_before['compileRuntime48'])|set(closure_before['currentMetadata'])|set(closure_before['host5Current']))
    input_files.extend(f for f in (TASK/'evidence/producer-harness-android23e-20261115/official-transform-api').iterdir() if f.is_file())
    inputs_before={str(f):sha(f) for f in input_files}
    dump(a.evidence/'inputs-before.json',inputs_before)
    target=[compiler,'--target=aarch64-linux-android24','--sysroot='+str(ndk/'toolchains/llvm/prebuilt/windows-x86_64/sysroot'),'-v']
    cmd=[*target,'-std=c11','-O2','-DNDEBUG','-Wall','-Wextra','-Werror','-fPIC','-fvisibility=hidden','-c','-MD','-MF',dep,'-I'+str(stage/'include'),ROOT/'native/bridge.c','-o',object_file]
    commands.append([str(x) for x in cmd]);dump(a.evidence/'started.json',{'at':datetime.datetime.now(datetime.timezone.utc).isoformat(),'pid':os.getpid(),'source':before,'commands':commands,'freeRAM':free_ram(),'scope':'host build only; no device or Android SDK execution'})
    run(cmd,a.evidence/'shim-compile.log')
    object_expected=sha(object_file)
    link=[*target,'-shared','-Wl,--no-undefined','-Wl,-z,max-page-size=16384','-Wl,-z,relro,-z,now','-Wl,-soname,libproducerqa23e.so','-Wl,--dependency-file='+str(OUT/'shim-link.d'),object_file,'-ldl','-o',shim]
    commands.append([str(x) for x in link]);run(link,a.evidence/'shim-link.log');require(sha(object_file)==object_expected,'COMPILED_OBJECT_CHANGED')
    expected_by_path={norm(f):h for f,h in inputs_before.items()};expected_by_path[norm(object_file)]=object_expected
    closure={}
    for f in dep_paths(dep)+dep_paths(OUT/'shim-link.d'):
        require(norm(f) in expected_by_path,'UNBOUND_ACTUAL_NATIVE_DEPENDENCY:'+str(f));actual=sha(f);require(actual==expected_by_path[norm(f)],'ACTUAL_NATIVE_DEPENDENCY_CHANGED:'+str(f));closure[str(f)]=actual
    dump(a.evidence/'actual-native-dependency-closure.json',closure)
    require(free_ram()>=int(2.5*1024**3),'FREE_RAM_BELOW_2_5_GIB')
    apk_source={f:h for f,h in before.items() if f.startswith(('app/','native/')) or f in ('build.gradle','settings.gradle','gradle.properties','fixtures.json')}
    binding={'sdkSha256':SDK_SHA,'producerManifestSha256':MANIFEST,'sourceCommit':m['sourceCommit'],'source51':m['sourceIdentity']['dirtySnapshotSha256'],'shimSha256':sha(shim),'fixturesManifestSha256':sha(ROOT/'fixtures.json'),'apkBuildSource':apk_source,'apkBuildSourceSnapshot':hashlib.sha256(json.dumps(apk_source,sort_keys=True,separators=(',',':')).encode()).hexdigest(),'excludedFromApkSource':'Host runner/build/freeze/selftest tools are separately frozen in full harnessSource; not executed or packaged as App code.'}
    dump(assets/'consumer-binding.json',binding)
    gcmd=[gradle,'--offline','--no-daemon','--max-workers=1','--console=plain','--info','recordBuildClasspath',':app:assembleDebug',':app:assembleDebugAndroidTest',':app:lintDebug',*extra]
    commands.append([str(x) for x in gcmd]);dump(a.evidence/'commands.json',commands);run(gcmd,a.evidence/'gradle-build.log',env)
    if a.parameters:
        verify_parameter_repo(maven);require(json.loads((OUT/'gradle-classpath.json').read_text())==classpath,'RESOLVED_CLASSPATH_CHANGED')
    require(before==source_map(),'HARNESS_SOURCE_CHANGED_DURING_BUILD')
    if a.parameters:parameter_closure(m)
    else:
        for f,s in m['sourceIdentity']['files'].items():require(sha(WORK/f)==s,'FROZEN_SDK_SOURCE_CHANGED:'+f)
    for f in fixtures['fixtures']:require(sha(assets/f['name'])==f['sha256'],'STAGED_FIXTURE_CHANGED')
    require(sha(shim)==binding['shimSha256'] and sha(libs/'liborca_mobile_slicing_sdk_c.so')==SDK_SHA,'STAGED_LIBRARY_CHANGED')
    inputs={str(f):sha(f) for f in input_files};require(inputs==inputs_before,'BUILD_INPUTS_CHANGED')
    dump(a.evidence/'inputs-after.json',inputs)
    apks=list((ROOT/'app/build/outputs/apk').rglob('*.apk'));require(len(apks)==2,'TWO_APKS_REQUIRED')
    outputs={str(f):sha(f) for f in [shim,object_file,*apks,dep,OUT/'shim-link.d',assets/'consumer-binding.json']}
    dump(a.evidence/'build-proof.json',{'scope':'harness_host_compile_link_only','passed':True,'source':before,'sourceAfter':source_map(),'inputsBefore':inputs_before,'inputsAfter':inputs,'actualNativeDependencyClosure':closure,'compiledObjectLinkExpected':object_expected,'outputs':outputs,'commands':commands,'compileBudget':1,'androidSdkExecuted':False,'deviceExecuted':False,'producerManifestExpected':MANIFEST,'binding':binding,'parameterClosure':parameter_closure(m) if a.parameters else None,'classpath':classpath,'completedAt':datetime.datetime.now(datetime.timezone.utc).isoformat()})
    print(json.dumps({'passed':True,'apks':outputs,'sourceCount':len(before),'inputs':len(inputs)}))

if __name__=='__main__':main()
