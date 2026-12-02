"""NEW task/source Android producer. Never accepts or replays an old GO.

prepare only freezes a small plan. execute requires two independent gates and
the live heavy lease before full source/dependency inventory or compilation.
The terminal awaits independent artifact gates, never a runtime/parity acceptance.
"""
from pathlib import Path
from datetime import datetime, timezone, timedelta
import argparse
import hashlib
import importlib.util
import json
import os
import re
import shutil
import subprocess
import sys
import time
import traceback
import shlex
from contextlib import contextmanager
# Execute the actual policy source, never an unchecked timestamp-only pyc.
_policy_path=Path(__file__).with_name('policy.py')
_policy_spec=importlib.util.spec_from_file_location('policy',_policy_path)
_policy=importlib.util.module_from_spec(_policy_spec)
sys.modules['policy']=_policy
exec(compile(_policy_path.read_bytes(),str(_policy_path),'exec'),_policy.__dict__)
from policy import TASK, THREAD, WINDOW_END, need, lease_admission, resources, output_boundary

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).resolve().parent
COORDINATION = Path('D:/Codex/artifacts') / TASK / 'evidence/resource-coordination-v1'
REFERENCE = COORDINATION / 'shared-dependency-source-reference-v1.json'
REFERENCE_SHA = '73062b0ef06cef84e081dd728b04708033f6e04e12ed27d916f1c04dcbebf19c'
LEASE = COORDINATION / 'heavy-build-lease.json'
SCHEMA = 'sdk-parity-native-build-v1'


def canonical(value):
    return json.dumps(value, sort_keys=True, separators=(',', ':'), allow_nan=False).encode()


def digest(data):
    return hashlib.sha256(data).hexdigest()


def decode_json(raw):
    def pairs(items):
        value = {}
        for key, item in items:
            need(key not in value, 'Duplicate control JSON field')
            value[key] = item
        return value
    return json.loads(raw, object_pairs_hook=pairs)


def load(path, maximum=64*1024*1024):
    path=Path(path)
    need(path.is_file() and path.stat().st_size <= maximum, 'Missing/oversized control JSON')
    with path.open('rb') as stream:raw=stream.read(maximum+1)
    need(len(raw) <= maximum,'Oversized control JSON')
    return decode_json(raw)


def pin(path, monitor=lambda: None):
    path = Path(path)
    need(path.is_absolute() and path.is_file() and not path.is_symlink(), 'Absolute regular input required')
    with path.open('rb') as stream:
        before = os.fstat(stream.fileno())
        sha = hashlib.sha256()
        for block in iter(lambda: stream.read(1024*1024), b''):
            monitor(); sha.update(block)
        after = os.fstat(stream.fileno())
    need((before.st_dev,before.st_ino,before.st_size,before.st_mtime_ns) ==
         (after.st_dev,after.st_ino,after.st_size,after.st_mtime_ns), 'Input changed while hashing')
    return dict(path=str(path.resolve()), bytes=after.st_size, sha256=sha.hexdigest())


def checked(record, monitor=lambda: None):
    need(type(record) is dict and set(record) == {'path','bytes','sha256'} and
         type(record['bytes']) is int and type(record['sha256']) is str and
         re.fullmatch('[a-f0-9]{64}',record['sha256']), 'Malformed file pin')
    need(pin(record['path'],monitor) == record, 'Pinned input differs: '+record['path'])
    return Path(record['path'])


def frozen_json(path, expected_sha, maximum=64*1024*1024):
    path=Path(path).resolve()
    with path.open('rb') as stream:raw=stream.read(maximum+1)
    need(len(raw) <= maximum and digest(raw) == expected_sha,'Control pin differs')
    record=dict(path=str(path),bytes=len(raw),sha256=expected_sha)
    need(pin(path) == record,'Control changed while reading')
    return decode_json(raw),record


def git(*args):
    return subprocess.check_output(['git','-C',str(ROOT),*args],
        env=dict(os.environ,GIT_NO_LAZY_FETCH='1',GIT_TERMINAL_PROMPT='0')).decode().strip()


def commands(plan, original):
    tools = {key:value['path'] for key,value in plan['tools'].items()}
    deps = {key:value['root'] for key,value in original['dependencies'].items()}
    output = output_boundary(plan['outputRoot'])
    common = ['-G','Ninja','-DCMAKE_TOOLCHAIN_FILE='+tools['ndkToolchain'],
        '-DCMAKE_MAKE_PROGRAM='+tools['ninja'],'-DANDROID_ABI=arm64-v8a','-DANDROID_PLATFORM=android-24',
        '-DANDROID_STL=c++_static','-DCMAKE_BUILD_TYPE=Release','-DCMAKE_EXPORT_COMPILE_COMMANDS=ON',
        '-DFETCHCONTENT_FULLY_DISCONNECTED=ON','-DCMAKE_C_COMPILER_LAUNCHER=',
        '-DCMAKE_CXX_COMPILER_LAUNCHER=','-DPython3_EXECUTABLE='+sys.executable]
    table = []
    stages = [('model',ROOT/'src/orca_model_sdk',['orca_model_sdk','orca_model_runner','orca_repair_core_consumer']),
              ('slicing',ROOT/'mobile-slicing',['orca_mobile_slicing_sdk','orca_mobile_slicing_json_gate','orca_mobile_stl_gate'])]
    for name, source, targets in stages:
        directory = output / (name+'-android')
        args = [tools['cmake'],'-S',str(source),'-B',str(directory),*common]
        if name == 'model':
            args += ['-DORCA_MODEL_SOURCE_COMMIT='+plan['source']['commit'],'-DORCA_MODEL_BUILD_TESTS=OFF',
                '-DORCA_MODEL_GLB_CGAL=ON','-DORCA_MODEL_REGION_CORE=ON','-DORCA_MODEL_REPAIR_CORE=ON',
                '-DORCA_MODEL_FULL_STRICT_CORE=OFF','-DORCA_MODEL_BOOST_ROOT='+deps['boost'],
                '-DORCA_MODEL_DEPENDENCY_ROOT='+str(Path(deps['boost']).parent),
                '-DORCA_MODEL_CGAL_INCLUDE='+str(Path(deps['cgal'])/'include'),
                '-DORCA_MODEL_ANDROID_TBB_RUNTIME='+plan['tbbRuntime']['path']]
        else:
            args += ['-DORCA_SDK_HOST=OFF','-DORCA_SDK_ACCEPTANCE_BUILD=OFF','-DORCA_SDK_BOOST_LINKAGE=STATIC',
                '-DORCA_SDK_PRECOMPILED_HEADERS=OFF','-DORCA_MOBILE_REAL_TRIANGULATION=ON',
                '-DORCA_MOBILE_CGAL_INCLUDE='+str(Path(deps['cgal'])/'include'),
                '-DORCA_MOBILE_EXPAT_SOURCE='+deps['expat'],
                '-DORCA_MOBILE_ANDROID_TBB_RUNTIME='+plan['tbbRuntime']['path']]
            args += ['-DFETCHCONTENT_SOURCE_DIR_'+key.upper()+'='+deps[key]
                     for key in ('boost','cereal','eigen','libnoise','nlopt','tbb','png','zlib')]
        table += [dict(label=name+'-configure',argv=args,cwd=str(ROOT)),
            dict(label=name+'-build',argv=[tools['cmake'],'--build',str(directory),'--target',*targets,
                '--parallel','1','--verbose'],cwd=str(ROOT))]
        table += [dict(label=name+'-observe-'+kind,argv=[tools['ninja'],'-C',str(directory),'-t',kind,
                      *(targets if kind != 'deps' else [])],cwd=str(ROOT)) for kind in ('commands','graph','deps')]
    return table


def reference():
    ref,_ = frozen_json(REFERENCE,REFERENCE_SHA)
    need(ref['schema'] == 'sdk-shared-readonly-dependency-source-reference-v1'
         and TASK in ref['grantedReadOnlyTasks'], 'No shared readonly input authority')
    original,original_pin = frozen_json(ref['originalPlan']['path'],ref['originalPlan']['sha256'])
    need(original_pin == ref['originalPlan'], 'Shared inventory bytes differ')
    need(set(original['dependencies']) == set(ref['dependencies']), 'Dependency closure differs')
    for key, dependency in original['dependencies'].items():
        expected = ref['dependencies'][key]
        need(dependency['root'] == expected['root'] and len(dependency['files']) == expected['regularFiles']
             and digest(canonical(dependency['files'])) == expected['inventoryCanonicalSha256'],
             'Dependency declaration differs: '+key)
    return ref, original


def image_paths(tools):
    paths=[Path(tools[key]['path']) for key in ('cmake','ninja','clang','readelf')]
    llvm=paths[2].parent
    paths += [llvm/name for name in ('clang++.exe','ld.lld.exe','llvm-ar.exe','llvm-ranlib.exe','llvm-strip.exe','clang-scan-deps.exe')]
    paths += [Path('C:/Windows/System32/cmd.exe'),Path(sys.executable),
              Path('C:/Program Files (x86)/Git/cmd/git.exe'),Path('C:/Program Files (x86)/Git/mingw32/bin/git.exe')]
    return list(dict.fromkeys(paths))


def prepare(path, revision):
    need(re.fullmatch('[1-9][0-9]*',revision), 'Invalid plan revision')
    need(not git('status','--porcelain','--untracked-files=all'), 'Commit reviewed source before freezing plan')
    source = dict(path=str(ROOT),commit=git('rev-parse','HEAD'),tree=git('rev-parse','HEAD^{tree}'))
    ref, original = reference()  # Declaration pins only; no dependency directory byte inventory yet.
    images = [pin(item) for item in image_paths(ref['tools'])]
    utilities = [pin(p) for p in sorted((HERE/'retained').glob('*.py'))]
    utilities += [pin(p) for p in sorted(HERE.glob('*.py'))]+[pin(HERE/'retained-origin.json')]
    output = Path('D:/Codex/tmp')/TASK/('native-'+source['commit'][:12]+'-r'+revision)
    output_boundary(output)
    need(not output.exists(), 'Build output must be fresh')
    plan = dict(schema=SCHEMA,task=TASK,ownerThreadId=THREAD,source=source,outputRoot=str(output),
        sharedReference=pin(REFERENCE),originalInventory=ref['originalPlan'],tools=ref['tools'],
        images=images,tbbRuntime=ref['tbbRuntimeInput'],utilities=utilities,
        deadlineUtc=(WINDOW_END-timedelta(minutes=38)).isoformat(),
        fullCompletionDeadlineUtc=(WINDOW_END-timedelta(minutes=8)).isoformat(),commandTimeoutSeconds=10800,
        minimumRemainingSeconds=240*60,
        budgetMinutes=dict(fullInputVerification=45,modelBuild=25,slicingBuild=110,
                           shippingElfAndStrip=25,completePackaging=35,artifactGates=30),
        qualification='NOT_RUN; source artifact only; strict desktop full chain remains dependency-blocked',
        resourcePolicy=dict(entrySamples=2,startFreeKiB=8912896,runtimeFreeKiBExclusive=3145728,
                            startDiskBytes=15*2**30,runtimeDiskBytesExclusive=8*2**30))
    plan['commands'] = commands(plan,original)
    path = Path(path); need(not path.exists(), 'Plan is write-once')
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open('xb') as stream: stream.write(json.dumps(plan,indent=2).encode())
    print(json.dumps(dict(plan=pin(path),source=source,heavyStarted=False)))


def validate_plan(plan):
    need(type(plan) is dict and set(plan) == {'schema','task','ownerThreadId','source','outputRoot',
        'sharedReference','originalInventory','tools','images','tbbRuntime','utilities','deadlineUtc',
        'commandTimeoutSeconds','fullCompletionDeadlineUtc','minimumRemainingSeconds','budgetMinutes',
        'qualification','resourcePolicy','commands'}, 'Unexpected plan fields')
    need(plan.get('schema') == SCHEMA and plan.get('task') == TASK and plan.get('ownerThreadId') == THREAD,
         'Wrong new-task plan subject')
    need(plan['source'] == dict(path=str(ROOT),commit=git('rev-parse','HEAD'),tree=git('rev-parse','HEAD^{tree}')),
         'Source identity differs')
    output_boundary(plan['outputRoot'])
    ref, original = reference()
    need(plan['sharedReference'] == pin(REFERENCE) and plan['originalInventory'] == ref['originalPlan']
         and plan['tools'] == ref['tools'] and plan['tbbRuntime'] == ref['tbbRuntimeInput'], 'Shared input identity differs')
    need(plan['commands'] == commands(plan,original), 'Noncanonical build argv')
    need(plan['resourcePolicy'] == dict(entrySamples=2,startFreeKiB=8912896,runtimeFreeKiBExclusive=3145728,
            startDiskBytes=15*2**30,runtimeDiskBytesExclusive=8*2**30), 'Resource policy differs')
    need(type(plan['commandTimeoutSeconds']) is int and plan['commandTimeoutSeconds'] == 10800,
         'Command timeout differs')
    need(plan['deadlineUtc'] == (WINDOW_END-timedelta(minutes=38)).isoformat()
         and plan['fullCompletionDeadlineUtc'] == (WINDOW_END-timedelta(minutes=8)).isoformat(), 'Deadline differs')
    need(type(plan['minimumRemainingSeconds']) is int and plan['minimumRemainingSeconds'] == 240*60
         and plan['budgetMinutes'] == dict(fullInputVerification=45,modelBuild=25,slicingBuild=110,
              shippingElfAndStrip=25,completePackaging=35,artifactGates=30), 'Full validation/package budget differs')
    need(len(plan['images']) == len(image_paths(plan['tools'])) and
         {row['path'] for row in plan['images']} == {str(p.resolve()) for p in image_paths(plan['tools'])},
         'Unapproved image path closure')
    for name in ('cmake','ninja','clang','readelf'):
        need(plan['tools'][name] in plan['images'], 'Approved tool pin differs')
    expected = {str(p.resolve()) for p in (HERE/'retained').glob('*.py')}
    expected |= {str(p.resolve()) for p in HERE.glob('*.py')}|{str((HERE/'retained-origin.json').resolve())}
    need(len(plan['utilities']) == len(expected) and {row['path'] for row in plan['utilities']} == expected,
         'Utility source closure differs')
    for item in plan['utilities']: checked(item)
    return original


def approval(path, expected_sha, role, plan_sha, source):
    value,record = frozen_json(path,expected_sha,1024*1024)
    need(value.get('schema') == 'sdk-parity-build-gate-v1' and value.get('task') == TASK
         and value.get('role') == role and value.get('outcome') == 'pass'
         and value.get('planSha256') == plan_sha and value.get('codeCommit') == source,
         'Independent gate differs: '+role)
    need(value.get('agent') == '/root/native_'+role, 'Missing independent gate agent')
    return value,record


def execute(path, expected_sha, review_path, review_sha, qa_path, qa_sha):
    plan,plan_pin = frozen_json(path,expected_sha)
    original = validate_plan(plan)
    review,review_pin = approval(review_path,review_sha,'review',expected_sha,plan['source']['commit'])
    qa,qa_pin = approval(qa_path,qa_sha,'qa',expected_sha,plan['source']['commit'])
    need(review['agent'] != qa['agent'], 'Review and QA must be different agents')
    deadline = datetime.fromisoformat(plan['deadlineUtc'])
    lease_admission(load(LEASE,65536),datetime.now(timezone.utc),deadline)
    need((deadline-datetime.now(timezone.utc)).total_seconds() >= plan['minimumRemainingSeconds'],
         'Insufficient remaining window for verification/build/package plus reserved artifact gates')
    # Only verified own utility bytes are importable; no old dispatcher/GO import.
    need(not any(name in sys.modules for name in ('v13_profile','v13_build_owner','kernel_job','build_resources')),
         'Foreign retained modules already loaded')
    sys.path.insert(0,str(HERE/'retained'))
    # Compile the actual verified source bytes, never a timestamp-only pyc cache.
    for name in ('artifact_owner','v13_profile','v13_build_domain','api_context',
                 'v13_build_owner','build_resources','kernel_job','qa_owner_safety'):
        source=HERE/'retained'/(name+'.py')
        expected=next(row for row in plan['utilities'] if row['path'] == str(source.resolve()))
        raw=source.read_bytes();need(len(raw) == expected['bytes'] and digest(raw) == expected['sha256'],'Utility source drift')
        spec=importlib.util.spec_from_file_location(name,source)
        module=importlib.util.module_from_spec(spec);sys.modules[name]=module
        exec(compile(raw,str(source),'exec'),module.__dict__)
    owner = sys.modules['v13_build_owner']
    profile = sys.modules['v13_profile']
    for name in ('elf_identity','package_sdk','retention'):
        source=HERE/(name+'.py');expected=next(row for row in plan['utilities'] if row['path'] == str(source.resolve()))
        raw=source.read_bytes();need(len(raw) == expected['bytes'] and digest(raw) == expected['sha256'],'Packaging utility source drift')
        spec=importlib.util.spec_from_file_location(name,source);module=importlib.util.module_from_spec(spec)
        sys.modules[name]=module;exec(compile(raw,str(source),'exec'),module.__dict__)
    output = output_boundary(plan['outputRoot']); need(not output.exists(),'Output already used; preserve it and freeze a new revision')
    evidence = output/'execution-evidence'; evidence.mkdir(parents=True)
    controls={'plan.json':plan_pin,'controller-review.json':review_pin,'controller-qa.json':qa_pin}
    for name,control in controls.items():
        sys.modules['package_sdk'].copy_exact(control,evidence/name,lambda:None)
    state = dict(schema='sdk-parity-build-terminal-v1',task=TASK,source=plan['source'],plan=plan_pin,
        gates=dict(review=review_pin,qa=qa_pin),
        state='STARTED',runtimeQualification='NOT_RUN',desktopParity='INCOMPLETE',commands=[])
    def persist():
        partial=evidence/'terminal.partial';partial.write_text(json.dumps(state,indent=2))
        os.replace(partial,evidence/'terminal.json')
    class GuardedRunner(owner.OwnedRunner):
        def checkpoint(self):
            lease_admission(load(LEASE,65536),datetime.now(timezone.utc),deadline)
            row=super().checkpoint()
            resources(row['freeKiB'],shutil.disk_usage(output.anchor).free,starting=False)
            return row
        def admit(self):
            rows=[]
            for _ in range(2):
                row=self.checkpoint()
                resources(row['freeKiB'],shutil.disk_usage(output.anchor).free,starting=True)
                rows.append(dict(utc=row['utc'],freeKiB=row['freeKiB'],freeDiskBytes=shutil.disk_usage(output.anchor).free))
                time.sleep(1)
            return rows
    runner=GuardedRunner(HERE/'retained',plan['images'],output/'CANCEL',evidence,
        (deadline-datetime.now(timezone.utc)).total_seconds())
    state['commands']=runner.records
    with sys.modules['retention'].retain_creator_on_exit(owner):
        try:
            state['admission']=runner.admit();persist()
            last_pulse=[0.0]
            def pulse():
                if time.monotonic()-last_pulse[0] >= 1:
                    row=runner.checkpoint();last_pulse[0]=time.monotonic()
                    state['latestResourceSample']=dict(utc=row['utc'],freeKiB=row['freeKiB'],freeDiskBytes=shutil.disk_usage(output.anchor).free)
            # Preserve the inherited inventory algorithms and add resource checks
            # between every file/blob; no unmonitored multi-minute hash traversal.
            old_file_pin,old_inventory_pin,old_blob_reader=profile.file_pin,profile._inventory_pin,profile.blob_reader
            def inventory_file(*args):
                pulse();result=old_file_pin(*args);pulse();return result
            def dependency_file(*args):
                pulse();result=old_inventory_pin(*args);pulse();return result
            @contextmanager
            def monitored_blobs(root):
                with old_blob_reader(root) as read:
                    def monitored(oid):
                        pulse();result=read(oid);pulse();return result
                    yield monitored
            profile.file_pin,profile._inventory_pin,profile.blob_reader=inventory_file,dependency_file,monitored_blobs
            def verify_inputs(label):
                runner.checkpoint()
                state['operation']='full-input-verification-'+label;persist()
                for control in (plan_pin,review_pin,qa_pin):checked(control)
                need(plan['source']['commit'] == git('rev-parse','HEAD') and plan['source']['tree'] == git('rev-parse','HEAD^{tree}'),
                     'Committed source identity changed')
                need(not git('ls-files','--others','--exclude-standard'), 'Untracked source files appeared')
                source_files=profile.source_inventory(ROOT)
                runner.checkpoint()
                for name,dependency in original['dependencies'].items():
                    need(profile.directory_inventory(dependency['root']) == dependency['files'], 'Dependency bytes changed: '+name)
                    runner.checkpoint()
                for item in [*plan['tools'].values(),*plan['images'],plan['tbbRuntime'],*plan['utilities']]:
                    checked(item,pulse);runner.checkpoint()
                record=dict(sourceFiles=source_files,dependencyInventory=plan['originalInventory'],
                    dependencyDigests={name:digest(canonical(dep['files'])) for name,dep in original['dependencies'].items()})
                target=evidence/('inputs-'+label+'.json');target.write_text(json.dumps(record,indent=2))
                state['inputs-'+label]=pin(target);persist()
                return digest(canonical(source_files)),source_files
            before,source_files=verify_inputs('before')
            for command in plan['commands']:
                runner.run(command['argv'],command['cwd'],command['label'],timeout=plan['commandTimeoutSeconds'])
                persist()
            compiler_inputs=[]
            allowed=[ROOT.resolve(),*(Path(dep['root']).resolve() for dep in original['dependencies'].values()),output]
            required={'model':{'src/orca_model_sdk/model_sdk.cpp'},'slicing':{
                'src/orca_mobile_slicing_sdk/engine.cpp','src/orca_mobile_slicing_sdk/project_support.cpp',
                'src/orca_mobile_slicing_sdk/geometry_tools_support.cpp','src/libslic3r/ModelPreparation.cpp',
                'src/libslic3r/Print.cpp','src/libslic3r/PrintApply.cpp'}}
            for stage in ('model','slicing'):
                build=output/(stage+'-android')
                cache=(build/'CMakeCache.txt').read_text()
                home=re.search(r'^CMAKE_HOME_DIRECTORY:INTERNAL=(.+)$',cache,re.M)
                expected_home=ROOT/('mobile-slicing' if stage == 'slicing' else 'src/orca_model_sdk')
                need(home and Path(home[1]).resolve() == expected_home.resolve(),'Wrong CMake source home')
                rows=load(build/'compile_commands.json');need(type(rows) is list and rows,'Missing compiler inputs')
                found=set()
                for row in rows:
                    pulse()
                    directory=Path(row['directory']).resolve();need(directory.is_relative_to(build),'Foreign compiler directory')
                    file=Path(row['file']);file=(file if file.is_absolute() else directory/file).resolve()
                    need(any(file.is_relative_to(root) for root in allowed),'Compiler input outside approved source closure')
                    argv=row.get('arguments') or [part.strip('"') for part in shlex.split(row['command'],posix=False)]
                    need(Path(argv[0]).resolve() in image_paths(plan['tools']),'Unpinned compiler image')
                    need('--target=aarch64-none-linux-android24' in argv,'Unexpected compiler target')
                    if file.is_relative_to(ROOT):
                        relative=file.relative_to(ROOT).as_posix()
                        if relative in required[stage]:
                            index=argv.index('-o');object_path=directory/argv[index+1]
                            need(object_path.is_file() and object_path.stat().st_size > 0,'Required current-source object not built')
                            found.add(relative)
                    compiler_inputs.append(dict(stage=stage,file=str(file),argv=argv))
                need(found == required[stage],'Required current Native/Core translation unit absent')
                state[stage+'-buildMetadata']=[pin(build/name,pulse) for name in
                    ('compile_commands.json','CMakeCache.txt','build.ninja','CMakeFiles/rules.ninja')]
            target=evidence/'compiler-inputs.json';target.write_text(json.dumps(compiler_inputs,indent=2))
            state['compilerInputs']=pin(target,pulse);persist()
            after,_=verify_inputs('after')
            need(before == after,'Source bytes drifted during build')
            products=[]
            for stage,name in [('model','liborca_model_sdk_c.so'),('slicing','liborca_mobile_slicing_sdk_c.so')]:
                products.append(pin(output/(stage+'-android')/name,pulse))
            state.update(state='BUILT_UNQUALIFIED',products=products,sourceBytesUnchanged=True);persist()
            state['operation']='shipping-ELF-source-package';persist()
            def packaging_verify(label):
                current,_=verify_inputs(label);need(current == before,'Source drift after package copy')
            bundle=sys.modules['package_sdk'].assemble(plan,original,source_files,runner,pulse,pin,packaging_verify,controls)
            state.update(state='STATIC_CANDIDATE_PENDING_ARTIFACT_GATES',bundle=bundle,
                remaining='Independent actual artifact review/third QA; all Native runtime/platform/integration QA and complete desktop parity')
            persist()
        except BaseException as error:
            state.update(state='FAILED',error=repr(error),traceback=traceback.format_exc(),
                         ownedCleanupUnresolved=bool(owner.RETAINED_RECOVERY))
            persist()
            raise
    print(json.dumps(dict(terminal=str(evidence/'terminal.json'),state=state['state'],runtimeQualification='NOT_RUN')))


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    sub=parser.add_subparsers(dest='mode',required=True)
    prep=sub.add_parser('prepare');prep.add_argument('--plan',required=True);prep.add_argument('--revision',default='1')
    run=sub.add_parser('execute')
    for name in ('plan','sha256','review','review-sha256','qa','qa-sha256'):run.add_argument('--'+name,required=True)
    args=parser.parse_args()
    if args.mode == 'prepare':prepare(args.plan,args.revision)
    else:execute(args.plan,args.sha256,args.review,args.review_sha256,args.qa,args.qa_sha256)
