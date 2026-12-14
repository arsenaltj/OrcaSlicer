"""Meaningful pureJava and expected-copy/runner negative tests. No Android execution or ADB."""
import argparse,datetime,io,json,pathlib,tarfile,tempfile
import build

def device_guard_cases(checks):
    import device_guards as g
    with tempfile.TemporaryDirectory(prefix='fresh-guards-',dir=build.OUT) as temp:
        base=pathlib.Path(temp);artifacts=base/'artifacts';evidence=artifacts/g.TASK/'evidence';evidence.mkdir(parents=True);reports=artifacts/g.TASK/'reports';reports.mkdir();candidate=evidence/'synthetic-candidate';candidate.mkdir();source=base/'source';(source/'tools').mkdir(parents=True)
        runner=source/'tools/device_runner.py';runner.write_text('synthetic source bytes, never executed');card=candidate/'execution-card.md';card.write_bytes((build.TASK/'reports/analysis-producer-harness-execution-card-v1.md').read_bytes());review=reports/'synthetic-review.md';review.write_text('unit fixture only; not independent approval');adb=base/'not-adb';adb.write_bytes(b'synthetic bytes, never executed')
        src={'tools/device_runner.py':build.sha(runner)};manifest={'scope':'producer_only_harness_no_device_execution','producerSdkSha256':build.SDK_SHA,'harnessSource':src,'harnessSourceSnapshot':build.hashlib.sha256(json.dumps(src,sort_keys=True,separators=(',',':')).encode()).hexdigest(),'apks':{}}
        for k,name,pkg in [('target','target.apk',g.PACKAGE),('instrumentation','instrumentation.apk',g.TEST)]:
            f=candidate/name;f.write_bytes(b'synthetic APK identity fixture, not executable');manifest['apks'][k]={'path':name,'applicationId':pkg,'sha256':build.sha(f)}
        mf=candidate/'harness-manifest.json';build.dump(mf,manifest);now=datetime.datetime.now(datetime.timezone.utc);owner='/root/unit-fixture';conversation='unit-no-device';grant={'deviceGrant':True,'kind':'producerqa23e-device-grant','approvedBy':'root-orchestrator','status':'granted','owner':owner,'conversation':conversation,'taskId':g.TASK,'serial':g.SERIAL,'packages':[g.PACKAGE,g.TEST],'independentReviewPassed':True,'allowInstall':True,'allowForceStop':True,'runId':'run-20261115T000000-00000000','issuedAt':(now-datetime.timedelta(seconds=1)).isoformat(),'expiresAt':(now+datetime.timedelta(seconds=120)).isoformat(),'reviewReportPath':str(review),'reviewReportSha256':build.sha(review),'harnessManifestSha256':build.sha(mf),'runnerSha256':build.sha(runner),'executionCardSha256':g.CARD,'sourceIdentitySha256':manifest['harnessSourceSnapshot'],'adbSha256':build.sha(adb)};gp=evidence/'device-use-synthetic.json';build.dump(gp,grant)
        def check():return g.authorize(gp,mf,owner,conversation,adb,source,artifacts)
        check();checks.append({'name':'fresh_grant_positive_pure_no_commands','passed':True})
        for k,v in [('status','released'),('owner','other'),('conversation','other'),('serial','other'),('runnerSha256','0'*64),('executionCardSha256','0'*64),('sourceIdentitySha256','0'*64),('reviewReportSha256','0'*64),('harnessManifestSha256','0'*64),('expiresAt',(now-datetime.timedelta(seconds=1)).isoformat())]:
            build.dump(gp,{**grant,k:v})
            try:check()
            except (ValueError,KeyError):checks.append({'name':'fresh_grant_reject_'+k,'passed':True})
            else:raise AssertionError(k)
        build.dump(gp,grant)
        for file in [runner,card,review,mf]:
            original=file.read_bytes();file.write_bytes(original+b'changed')
            try:check()
            except (ValueError,KeyError,json.JSONDecodeError):checks.append({'name':'fresh_bytes_reject_'+file.name,'passed':True})
            else:raise AssertionError(str(file))
            finally:file.write_bytes(original)
        competing=artifacts/'another-task/evidence/device-use-other.json';build.dump(competing,{'serial':g.SERIAL,'status':'in_use','grantedAt':'2000-01-01T00:00:00Z'})
        try:check()
        except ValueError:checks.append({'name':'active_competing_grant_not_stolen_by_age','passed':True})
        else:raise AssertionError('COMPETING_GRANT_IGNORED')
        build.dump(competing,{'serial':g.SERIAL,'status':'released'});check();checks.append({'name':'explicit_competitor_release_allows_pure_check','passed':True})
        g.update_status(gp,owner,conversation,'in_use',{});check();g.update_status(gp,owner,conversation,'released',{'cleanupVerified':True})
        try:check()
        except ValueError:checks.append({'name':'released_own_grant_blocks_next_command','passed':True})
        else:raise AssertionError('RELEASED_OWN_GRANT_ACCEPTED')
        for text in ['Failure [INSTALL_FAILED]','Success\nFailure [bad]','Performing install only','Error: denied']:
            try:g.install_success(text)
            except ValueError:checks.append({'name':'install_exit0_text_rejected_'+str(len(checks)),'passed':True})
            else:raise AssertionError('INSTALL_NON_SUCCESS_ACCEPTED')
        g.install_success('Performing Non-Streamed Install\nSuccess\n');checks.append({'name':'install_success_exact_positive','passed':True})
        good='/data/app/~~Abc==/'+g.PACKAGE+'-xY==/base.apk';g.installed_path(good,g.PACKAGE)
        for text in [good.replace(g.PACKAGE,g.FORMAL),good.replace('/base.apk','/../base.apk'),good.replace('/base.apk','/split_evil.apk'),'/data/app/other/base.apk']:
            try:g.installed_path(text,g.PACKAGE)
            except ValueError:checks.append({'name':'package_specific_path_rejected_'+str(len(checks)),'passed':True})
            else:raise AssertionError('PACKAGE_PATH_ACCEPTED')
        filtered=g.public_metadata('versionCode=1 minSdk=24\nversionName=1.0\nlastUpdateTime=2026-11-15\naccount=NEVER_PERSIST\n');build.require('account' not in filtered and 'lastUpdateTime=' in filtered,'PUBLIC_LOG_FILTER');checks.append({'name':'formal_public_metadata_only_no_raw_account_lines','passed':True})

def main():
    p=argparse.ArgumentParser();p.add_argument('--evidence',type=pathlib.Path,required=True);p.add_argument('--parameters',action='store_true');a=p.parse_args();a.evidence.mkdir(parents=True,exist_ok=True)
    if a.parameters:build.PARAMETER_MODE=True;build.BUILD_T0=__import__('time').monotonic()
    src=build.ROOT/'app/src/main/java/com/honor/forge/mobile/producerqa23e';jdk=pathlib.Path('C:/Program Files/Microsoft/jdk-21.0.12.101-hotspot');classes=build.OUT/'host-tests';classes.mkdir(parents=True,exist_ok=True)
    command=[jdk/'bin/javac.exe','-encoding','UTF-8','-Xlint:all','-Werror','-d',classes,*[src/(n+'.java') for n in ('Pins','Json','FilesUtil','GeometryOracle')],build.ROOT/'tests/OfflineSelfTest.java'];build.run(command,a.evidence/'host-javac.log')
    if a.parameters:
        build.run([jdk/'bin/javac.exe','-encoding','UTF-8','-Xlint:all','-Werror','-cp',classes,'-d',classes,src/'ParameterProtocol.java',build.ROOT/'tests/ParameterSelfTest.java'],a.evidence/'parameter-javac.log')
        build.run([jdk/'bin/java.exe','-cp',classes,'com.honor.forge.mobile.producerqa23e.ParameterSelfTest',build.ROOT/'app/src/main/assets/parameters'],a.evidence/'parameter-host-tests.json')
        import parameter_plan
        replay=[]
        for suite in ('a','b'):
            plans=parameter_plan.generate(suite)
            hostroot=build.TASK/'evidence/parameter-host-b-20261116'/(suite+'-final')
            originals=json.loads((hostroot/'suite.json').read_text(encoding='utf8'))
            for ordinal,case in enumerate(plans['cases']):
                raw=json.loads((hostroot/('c'+str(ordinal))/'response.json').read_text(encoding='utf8'))['calls'];old=originals['cases'][ordinal]
                ordered=[None]*len(case['requests'])
                for label,index in case['indices'].items():ordered[index]=raw[old['indices'][label]]
                replay.append(dict(case=case,calls=ordered))
        build.dump(a.evidence/'parameter-host-replay.json',replay)
        build.run([jdk/'bin/java.exe','-cp',classes,'com.honor.forge.mobile.producerqa23e.ParameterSelfTest',build.ROOT/'app/src/main/assets/parameters',a.evidence/'parameter-host-replay.json'],a.evidence/'parameter-replay-tests.json')
        build.run([__import__('sys').executable,'-B',build.ROOT/'tools/test_parameter_controller.py'],a.evidence/'parameter-controller.log')
        build.dump(a.evidence/'parameter-offline-tests.json',{'passed':True,'controllerLogSha256':build.sha(a.evidence/'parameter-controller.log'),'replaySha256':build.sha(a.evidence/'parameter-host-replay.json'),'source':build.source_map(),'scope':'offline protocol/synthetic adapted Host raw collection only; zero SDK or ADB'})

    fixture=build.TASK/'evidence/qa-tool-context-host01/independent-v2/asymmetric.stl';mirror=build.TASK/'evidence/qa-producer-harness23e-20261115/mirror-counterexample.json';build.run([jdk/'bin/java.exe','-cp',classes,'com.honor.forge.mobile.producerqa23e.OfflineSelfTest',fixture,classes/'private-test-root',mirror],a.evidence/'host-tests.json');build.dump(a.evidence/'mirror-input.json',{'path':str(mirror),'sha256':build.sha(mirror),'scope':'captured prior failed device run, read-only host regression; no SDK execution'})
    checks=[]
    with tempfile.TemporaryDirectory(prefix='expected-copy-',dir=build.OUT) as d:
        d=pathlib.Path(d);source=d/'header';dest=d/'copy';source.write_bytes((build.PRODUCER/'include/orca/mobile/slicing_sdk_c.h').read_bytes());expected=build.sha(source);build.copy_expected(source,dest,expected);checks.append({'name':'real_public_header_positive','passed':build.sha(dest)==expected})
        for name,target in [('changed_header',source),('late_copied_header',dest)]:
            original=target.read_bytes();target.write_bytes(original+b'foreign')
            try:
                if target==source:build.copy_expected(source,dest,expected)
                else:build.require(build.sha(dest)==expected,'STAGED_EXPECTED')
            except RuntimeError:checks.append({'name':name,'passed':True})
            else:raise AssertionError(name)
            finally:target.write_bytes(original)
        # Real SDK bytes with wrong expected reject before publishing a consumer payload.
        sdk=build.PRODUCER/'android/arm64-v8a/liborca_mobile_slicing_sdk_c.so'
        try:build.copy_expected(sdk,d/'sdk-rejected','0'*64)
        except RuntimeError:checks.append({'name':'actual_sdk_wrong_expected','passed':not (d/'sdk-rejected').exists()})
        else:raise AssertionError('SDK_WRONG_EXPECTED')
        copier=build.shutil.copyfileobj
        def copy_window(i,o):copier(i,o);o.write(b'copy-window-foreign')
        try:
            build.shutil.copyfileobj=copy_window
            try:build.copy_expected(source,d/'copy-window',expected)
            except RuntimeError:checks.append({'name':'copy_window_actual_header_bytes_rejected','passed':build.sha(source)==expected})
            else:raise AssertionError('COPY_WINDOW_ACCEPTED')
        finally:build.shutil.copyfileobj=copier
    import device_runner
    import audit_apk
    import freeze
    audit_apk.manifest_bool('extractNativeLibs(0x010104ea)=true','extractNativeLibs',True)
    checks.append({'name':'actual_aapt_boolean_true_format','passed':True})
    for text in ['extractNativeLibs(0x010104ea)=false','extractNativeLibs(0x010104ea)=true\nextractNativeLibs(0x010104ea)=false','other(0x010104ea)=true']:
        try:audit_apk.manifest_bool(text,'extractNativeLibs',True)
        except RuntimeError:checks.append({'name':'aapt_boolean_negative_'+str(len(checks)),'passed':True})
        else:raise AssertionError('AAPT_FALSE_ACCEPTED')
    for grant in [None,{}, {'deviceGrant':False},{'deviceGrant':True,'serial':'other'}]:
        try:device_runner.validate_grant(grant,None)
        except (ValueError,KeyError,TypeError):checks.append({'name':'runner_reject_unauthorized_'+str(len(checks)),'passed':True})
        else:raise AssertionError('UNAUTHORIZED_GRANT_ACCEPTED')
    for name in ['../escape','run-x','run-20261115T000000-00000000;evil']:
        try:device_runner.validate_run_id(name)
        except ValueError:checks.append({'name':'runner_path_reject_'+str(len(checks)),'passed':True})
        else:raise AssertionError('PATH_ACCEPTED')
    with tempfile.TemporaryDirectory(prefix='runner-tests-',dir=build.OUT) as temp:
        root=pathlib.Path(temp);run='run-20261115T000000-00000000';review=root/'review';review.write_text('synthetic validator fixture, not a real review approval')
        gate=root/'gate.json';gate.write_text('{"passed":true}');parsed,gate_sha=freeze.anchored_json(gate);gate.write_text('{"passed":true,"foreign":"after-validate"}')
        try:build.copy_expected(gate,root/'gate-copy',gate_sha)
        except RuntimeError:checks.append({'name':'copied_gate_bound_to_initial_validated_bytes','passed':not (root/'gate-copy').exists()})
        else:raise AssertionError('STALE_GATE_COPIED')
        for raw in ['{"passed":false,"passed":true}','{"number":NaN}']:
            gate.write_text(raw)
            try:freeze.anchored_json(gate)
            except (RuntimeError,ValueError):checks.append({'name':'invalid_gate_rejected_'+str(len(checks)),'passed':True})
            else:raise AssertionError('INVALID_GATE_ACCEPTED')
        now=datetime.datetime.now(datetime.timezone.utc);owner='/root/validator-fixture';conversation='fixture-no-device';grant={'deviceGrant':True,'kind':'producerqa23e-device-grant','approvedBy':'root-orchestrator','status':'granted','owner':owner,'conversation':conversation,'taskId':device_runner.guard.TASK,'serial':device_runner.SERIAL,'packages':[device_runner.PACKAGE,device_runner.TEST],'independentReviewPassed':True,'allowInstall':True,'allowForceStop':True,'runId':run,'issuedAt':(now-datetime.timedelta(seconds=1)).isoformat(),'expiresAt':(now+datetime.timedelta(seconds=60)).isoformat(),'reviewReportPath':str(review),'reviewReportSha256':build.sha(review)}
        manifest={'scope':'producer_only_harness_no_device_execution','producerSdkSha256':build.SDK_SHA,'apks':{'target':{'applicationId':device_runner.PACKAGE},'instrumentation':{'applicationId':device_runner.TEST}}};device_runner.validate_grant(grant,manifest,owner,conversation);checks.append({'name':'grant_structural_positive_only_no_commands','passed':True})
        for key,value in [('expiresAt',(now-datetime.timedelta(seconds=1)).isoformat()),('packages',['com.honor.forge.mobile']),('reviewReportSha256','0'*64),('runId','../other')]:
            variant=dict(grant);variant[key]=value
            try:device_runner.validate_grant(variant,manifest,owner,conversation)
            except ValueError:checks.append({'name':'grant_mutation_rejected_'+key,'passed':True})
            else:raise AssertionError(key)
        data=b'{"passed":true}';inventory=json.dumps([{'path':'summary.json','bytes':len(data),'sha256':build.hashlib.sha256(data).hexdigest()}]).encode();archive=root/'valid.tar'
        def tarbytes(archive,rows):
            with tarfile.open(archive,'w') as tar:
                for name,content,kind in rows:
                    info=tarfile.TarInfo(name);info.type=kind;info.size=len(content) if kind==tarfile.REGTYPE else 0
                    if kind==tarfile.SYMTYPE:info.linkname='../../outside'
                    tar.addfile(info,io.BytesIO(content) if kind==tarfile.REGTYPE else None)
        rows=[(run+'/summary.json',data,tarfile.REGTYPE),(run+'/files.json',inventory,tarfile.REGTYPE)];tarbytes(archive,rows);device_runner.collect_tar(archive,root/'positive',run);checks.append({'name':'private_archive_inventory_positive','passed':True})
        for label,extra in [('traversal',[(run+'/../escape',b'bad',tarfile.REGTYPE)]),('symlink',[(run+'/link',b'',tarfile.SYMTYPE)]),('unlisted',[(run+'/extra',b'bad',tarfile.REGTYPE)]),('duplicate',[(run+'/summary.json',data,tarfile.REGTYPE)])]:
            tarbytes(archive,rows+extra)
            try:device_runner.collect_tar(archive,root/label,run)
            except (ValueError,FileExistsError):checks.append({'name':'private_archive_reject_'+label,'passed':True})
            else:raise AssertionError(label)
    device_guard_cases(checks)
    build.dump(a.evidence/'offline-tests.json',{'passed':all(x['passed'] for x in checks),'checks':checks,'scope':'host-only; synthetic grant fixtures are not real authorization; no SDK load/execute or ADB'})
    print(json.dumps({'passed':True,'pythonChecks':len(checks),'java':str(a.evidence/'host-tests.json')}))

if __name__=='__main__':main()
