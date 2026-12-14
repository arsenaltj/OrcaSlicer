"""Freeze a new harness candidate against actual host build expected outputs, never modify producer."""
import argparse,datetime,json,pathlib,shutil,subprocess,zipfile
import build

def anchored_json(file):
    raw=pathlib.Path(file).read_bytes()
    def pairs(entries):
        d={}
        for k,v in entries:
            build.require(k not in d,'DUPLICATE_GATE_KEY');d[k]=v
        return d
    value=json.loads(raw,object_pairs_hook=pairs,parse_constant=lambda x:(_ for _ in ()).throw(ValueError('NONFINITE_GATE')))
    return value,build.hashlib.sha256(raw).hexdigest()

def main():
    p=argparse.ArgumentParser();p.add_argument('--parameters',action='store_true');p.add_argument('--build-evidence',required=True,type=pathlib.Path);p.add_argument('--apk-audit',required=True,type=pathlib.Path);p.add_argument('--tests',required=True,type=pathlib.Path);p.add_argument('--output-root',required=True,type=pathlib.Path);a=p.parse_args()
    proof,proof_sha=anchored_json(a.build_evidence/'build-proof.json');audit,audit_sha=anchored_json(a.apk_audit/'apk-audit.json');tests,tests_sha=anchored_json(a.tests/'offline-tests.json');java,java_sha=anchored_json(a.tests/'host-tests.json');source=build.source_map()
    anchors={str(a.build_evidence/'build-proof.json'):proof_sha,str(a.apk_audit/'apk-audit.json'):audit_sha,str(a.tests/'offline-tests.json'):tests_sha,str(a.tests/'host-tests.json'):java_sha}
    evidence_expected={str(f):build.sha(f) for root in (a.build_evidence,a.apk_audit,a.tests) for f in root.rglob('*') if f.is_file()}
    if a.parameters:
        for name in ['parameter-host-tests.json','parameter-replay-tests.json','parameter-offline-tests.json']:
            value,digest=anchored_json(a.tests/name);build.require(value['passed'],'PARAMETER_GATE_UNPASSED:'+name);anchors[str(a.tests/name)]=digest
            if name=='parameter-offline-tests.json':build.require(value['source']==source,'PARAMETER_TEST_SOURCE_STALE')
        build.require(audit.get('parameterMode') is True and audit.get('source')==source,'PARAMETER_AUDIT_SOURCE_STALE')
    build.require(all(evidence_expected[k]==v for k,v in anchors.items()),'GATE_CHANGED_AFTER_VALIDATION')
    build.require(proof['passed'] and audit['passed'] and tests['passed'] and java['passed'],'UNPASSED_GATES');build.require(source==proof['source']==proof['sourceAfter'],'SOURCE_STALE')
    for f,h in proof['inputsAfter'].items():build.require(build.sha(f)==h,'STALE_BUILD_INPUT:'+f)
    for f,h in proof['outputs'].items():build.require(build.sha(f)==h,'STALE_COMPILED_OUTPUT:'+f)
    protected=json.loads((build.TASK/'evidence/producer-harness-android23e-20261115/restore-before/protected-expected.json').read_text());checks={}
    for name,files in protected.items():
        allowed={str((build.WORK/f).resolve()).lower() for f in ['Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md','docs/coordination/current-development.md','Docs/architecture/review-map.json']} if a.parameters and name=='source51' else set()
        fail=[f for f,h in files.items() if str(pathlib.Path(f).resolve()).lower() not in allowed and build.sha(f)!=(h if isinstance(h,str) else h['sha256'])];checks[name]={'count':len(files),'checkedCount':len(files)-len(allowed),'explicitAllowedDocuments':{f:{'before':h,'current':build.sha(f)} for f,h in files.items() if str(pathlib.Path(f).resolve()).lower() in allowed},'failures':fail};build.require(not fail,'OLD_PROTECTION:'+name)
    # Existing frozen SDK overlay remains51. The separately inventoried harness adds real new Git paths.
    changed=set(subprocess.check_output(['git','diff','HEAD','--name-only'],cwd=build.WORK).decode().splitlines());changed.update(subprocess.check_output(['git','ls-files','--others','--exclude-standard'],cwd=build.WORK).decode().splitlines())
    frozen=json.loads((build.PRODUCER/'producer-manifest.json').read_text())['sourceIdentity']['files'];host=proof['parameterClosure']['host5Current'] if a.parameters else {}
    if a.parameters:build.require(build.parameter_closure(json.loads((build.PRODUCER/'producer-manifest.json').read_text()))==proof['parameterClosure'],'PARAMETER_CLOSURE_STALE')
    expected=set(frozen)|set(host)|{'producer-qa/android23e/'+f for f in source};build.require(changed==expected,'UNEXPECTED_GIT_DELTA:'+str(sorted(changed^expected)))
    snapshot=build.hashlib.sha256(json.dumps(source,sort_keys=True,separators=(',',':')).encode()).hexdigest();target=audit['apks']['target'];identifier='producerqa23e-'+snapshot[:12]+'-'+target['sha256'][:8];stage=a.output_root/(identifier+'.stage');dest=a.output_root/identifier;build.require(not stage.exists() and not dest.exists(),'IMMUTABLE_OUTPUT_EXISTS');stage.mkdir(parents=True)
    try:
        records={}
        def copy(src,rel,expected):
            f=stage/rel;build.copy_expected(src,f,expected);records[rel]={'sha256':expected,'source':str(src)}
        apks={}
        for key,name in [('target','target.apk'),('instrumentation','instrumentation.apk')]:
            item=audit['apks'][key];build.require(proof['outputs'][item['path']]==item['sha256'],'APK_NOT_BUILD_OUTPUT');copy(item['path'],name,item['sha256']);apks[key]={'path':name,'sha256':item['sha256'],'applicationId':item['applicationId'],'certificateSha256':item['certificateSha256']}
        shim=build.OUT/'staged/jniLibs/arm64-v8a/libproducerqa23e.so';copy(shim,'libproducerqa23e.so',proof['outputs'][str(shim)])
        zip_source={**proof['parameterClosure']['compileRuntime48'],**proof['parameterClosure']['currentMetadata'],**host,**{'producer-qa/android23e/'+f:h for f,h in source.items()}} if a.parameters else source
        zip_root=build.WORK if a.parameters else build.ROOT
        with zipfile.ZipFile(stage/'source.zip','w',zipfile.ZIP_DEFLATED) as z:
            for f,h in zip_source.items():build.require(build.sha(zip_root/f)==h,'SOURCE_COPY_CHANGED');z.writestr(f,(zip_root/f).read_bytes())
        with zipfile.ZipFile(stage/'source.zip') as z:build.require(set(z.namelist())==set(zip_source) and all(build.hashlib.sha256(z.read(f)).hexdigest()==h for f,h in zip_source.items()),'SOURCE_ZIP_BYTES')
        records['source.zip']={'sha256':build.sha(stage/'source.zip'),'source':'harness source map '+snapshot}
        for evidence,label in [(a.build_evidence,'build'),(a.apk_audit,'apk-audit'),(a.tests,'offline-tests')]:
            for f in evidence.rglob('*'):
                if f.is_file():copy(f,'evidence/'+label+'/'+str(f.relative_to(evidence)).replace('\\','/'),evidence_expected[str(f)])
        for f in (build.TASK/'evidence/producer-harness-android23e-20261115/official-transform-api').iterdir():
            if f.is_file():copy(f,'evidence/official-transform-api/'+f.name,proof['inputsAfter'][str(f)])
        card=build.TASK/'reports/analysis-producer-harness-execution-card-v1.md';copy(card,'execution-card.md','591fe22fbb9ea31b7cc9127136554dd11a14908f101a640f2250bc57ce6ba0c2')
        copy(build.ROOT/'fixtures.json','fixtures.json',source['fixtures.json'])
        header=build.PRODUCER/'include/orca/mobile/slicing_sdk_c.h';copy(header,'inputs/slicing_sdk_c.h',json.loads((build.PRODUCER/'producer-manifest.json').read_text())['files']['include/orca/mobile/slicing_sdk_c.h']['sha256'])
        manifest={'schemaVersion':1,'id':identifier,'task':'task-20261112-tablet-pro-project','createdAt':datetime.datetime.now(datetime.timezone.utc).isoformat(),'scope':'parameter_producer_harness_no_device_execution' if a.parameters else 'producer_only_harness_no_device_execution','explicitSourceClosure':zip_source if a.parameters else None,'parameterClosure':proof.get('parameterClosure'),'producerManifestSha256':build.MANIFEST,'producerSdkSha256':build.SDK_SHA,'producerSource51':frozen,'producerSourceSnapshot':'f977d42abaebf668a6ab15d5676e990c70305a96d36a4a947eb48495d4d51b8e','harnessSource':source,'harnessSourceSnapshot':snapshot,'gitDeltaFiles':len(changed),'buildProofSha256':proof_sha,'apks':apks,'files':records,'protection':checks,'hostTests':{'javaChecks':java['checks'],'pythonChecks':len(tests['checks'])},'independentReview':'pending','deviceQA':'not_run_no_grant','AndroidSdkExecution':'not_run','MainAppIntegration':'not_performed','limitations':['small singleSTL qualification only','no SQLite/CAS receipt authorization','no GC/cancellationrace/completeT08M3/performance qualification']}
        # Final staged checks use the previously validated expected compiled-output/source digests.
        for f,r in records.items():build.require(build.sha(stage/f)==r['sha256'],'STAGED_EXPECTED_CHANGED:'+f)
        for f,h in source.items():build.require(build.sha(build.ROOT/f)==h,'SOURCE_LATE_CHANGED')
        for f,h in proof['outputs'].items():build.require(build.sha(f)==h,'COMPILED_OUTPUT_LATE_CHANGED')
        build.dump(stage/'harness-manifest.json',manifest)
        zip_stage=a.output_root/(identifier+'.zip.stage');zip_dest=a.output_root/(identifier+'.zip');build.require(not zip_stage.exists() and not zip_dest.exists(),'IMMUTABLE_ZIP_EXISTS')
        with zipfile.ZipFile(zip_stage,'x',zipfile.ZIP_DEFLATED) as z:
            for f in stage.rglob('*'):
                if f.is_file():z.write(f,str(f.relative_to(stage)).replace('\\','/'))
        all_expected={**{f:r['sha256'] for f,r in records.items()},'harness-manifest.json':build.sha(stage/'harness-manifest.json')}
        with zipfile.ZipFile(zip_stage) as z:build.require(len(z.namelist())==len(all_expected) and set(z.namelist())==set(all_expected) and z.testzip() is None and all(build.hashlib.sha256(z.read(f)).hexdigest()==h for f,h in all_expected.items()),'ZIP_EXPECTED_BINDING')
        for f,h in all_expected.items():build.require(build.sha(stage/f)==h,'STAGED_LATE_CHANGED:'+f)
        stage.rename(dest);zip_stage.rename(zip_dest)
        print(json.dumps({'candidate':str(dest),'manifestSha256':build.sha(dest/'harness-manifest.json'),'sourceSnapshot':snapshot,'zipSha256':build.sha(a.output_root/(identifier+'.zip')),'protected':checks}))
    except BaseException:
        # Failed stages are evidence, never renamed/published as a successful candidate.
        raise

if __name__=='__main__':main()
