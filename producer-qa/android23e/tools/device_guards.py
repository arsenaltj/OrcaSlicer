"""Pure grant/path/status guards; no device commands. Occupancy never expires implicitly."""
import datetime,hashlib,json,os,pathlib,re

TASK='task-20261112-tablet-pro-project'
PACKAGE='com.honor.forge.mobile.producerqa23e'
TEST=PACKAGE+'.test'
FORMAL='com.honor.forge.mobile'
SERIAL='55b0afb'
ARTIFACTS=pathlib.Path('D:/Codex/artifacts')
CARD='591fe22fbb9ea31b7cc9127136554dd11a14908f101a640f2250bc57ce6ba0c2'
TERMINAL={'released','completed','done','stopped','cancelled','canceled','revoked'}

def need(value,why):
    if not value:raise ValueError(why)

def sha(p):
    h=hashlib.sha256()
    with pathlib.Path(p).open('rb') as f:
        for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
    return h.hexdigest()

def read_json(path):
    def unique(rows):
        out={}
        for k,v in rows:need(k not in out,'DUPLICATE_JSON_FIELD');out[k]=v
        return out
    return json.loads(pathlib.Path(path).read_text(encoding='utf-8'),object_pairs_hook=unique)

def validate_run_id(run):need(isinstance(run,str) and re.fullmatch(r'run-\d{8}T\d{6}-[a-f0-9]{8}',run),'RUN_ID')

def utc(text):
    value=datetime.datetime.fromisoformat(text.replace('Z','+00:00'));need(value.tzinfo is not None,'TIMEZONE');return value

def inside(base,rel):
    need(isinstance(rel,str) and rel and not any(x in rel for x in ('\\',':')) and not rel.startswith('/') and all(x not in ('..','.') for x in rel.split('/')),'COLLECTION_PATH')
    out=(base/rel).resolve();need(out.is_relative_to(base.resolve()) and out!=base.resolve(),'COLLECTION_ESCAPE');return out

def validate_grant(grant,manifest,owner=None,conversation=None):
    need(isinstance(grant,dict) and grant.get('deviceGrant') is True,'NO_DEVICE_GRANT')
    need(grant.get('kind')=='producerqa23e-device-grant' and grant.get('approvedBy')=='root-orchestrator','NOT_ROOT_GRANT')
    need(grant.get('status') in ('granted','in_use') and owner and conversation and grant.get('owner')==owner and grant.get('conversation')==conversation,'GRANT_OWNER_OR_STATUS')
    need(grant.get('taskId')==TASK and grant['serial']==SERIAL and grant['packages']==[PACKAGE,TEST],'GRANT_TARGET')
    need(grant.get('independentReviewPassed') is True and grant.get('allowInstall') is True and grant.get('allowForceStop') is True,'REVIEW_OR_SCOPE_MISSING')
    need(isinstance(manifest,dict) and manifest['scope']=='producer_only_harness_no_device_execution','WRONG_MANIFEST')
    validate_run_id(grant['runId']);issued=utc(grant['issuedAt']);expiry=utc(grant['expiresAt']);now=datetime.datetime.now(datetime.timezone.utc)
    need(issued<=now<expiry and 0<(expiry-issued).total_seconds()<=1800,'GRANT_EXPIRED_OR_WINDOW')
    need(manifest['producerSdkSha256']=='d05c4b2d8dcd1beef510c7b9793578d0045753287551d9bf8e57e052c87b59dd','WRONG_PRODUCER')
    review=pathlib.Path(grant['reviewReportPath']);need(review.is_file() and sha(review)==grant['reviewReportSha256'],'REVIEW_IDENTITY')
    for key in ('target','instrumentation'):
        item=manifest['apks'][key];need(item['applicationId']==(PACKAGE if key=='target' else TEST),'APK_PACKAGE')
    return min(1800,(expiry-now).total_seconds())

def no_competing_occupancy(artifacts,own,serial):
    for file in artifacts.glob('*/evidence/device-use-*.json'):
        if file.resolve()==own.resolve():continue
        value=read_json(file);device=value.get('serial',value.get('device'))
        if isinstance(device,dict):device=device.get('serial')
        if device==serial:need(value.get('status',value.get('state','')).lower() in TERMINAL,'COMPETING_DEVICE_OCCUPANCY:'+str(file))

def authorize(grant_path,manifest_path,owner,conversation,adb_path,source_root,artifacts=ARTIFACTS):
    grant_path=grant_path.resolve();manifest_path=manifest_path.resolve();artifacts=artifacts.resolve()
    need(grant_path.parent==artifacts/TASK/'evidence' and re.fullmatch(r'device-use-[A-Za-z0-9_.-]+\.json',grant_path.name),'DEVICE_GRANT_LOCATION')
    need(manifest_path.is_relative_to(artifacts/TASK/'evidence'),'MANIFEST_LOCATION')
    grant=read_json(grant_path);manifest=read_json(manifest_path);seconds=validate_grant(grant,manifest,owner,conversation)
    need(sha(manifest_path)==grant['harnessManifestSha256'],'HARNESS_MANIFEST_IDENTITY')
    need(pathlib.Path(grant['reviewReportPath']).resolve().is_relative_to(artifacts/TASK/'reports'),'REVIEW_LOCATION')
    need(sha(source_root/'tools/device_runner.py')==grant['runnerSha256']==manifest['harnessSource']['tools/device_runner.py'],'RUNNER_IDENTITY')
    need(sha(manifest_path.parent/'execution-card.md')==grant['executionCardSha256']==CARD,'CARD_IDENTITY')
    source=manifest['harnessSource'];digest=hashlib.sha256(json.dumps(source,sort_keys=True,separators=(',',':')).encode()).hexdigest()
    need(digest==manifest['harnessSourceSnapshot']==grant['sourceIdentitySha256'],'HARNESS_SOURCE_SNAPSHOT')
    for rel,expected in source.items():need(sha(inside(source_root,rel))==expected,'CURRENT_HARNESS_SOURCE_CHANGED:'+rel)
    need(adb_path.is_file() and sha(adb_path)==grant['adbSha256'],'ADB_TOOL_IDENTITY')
    no_competing_occupancy(artifacts,grant_path,SERIAL)
    apks={}
    for key,item in manifest['apks'].items():
        need(key in ('target','instrumentation'),'EXTRA_APK');f=inside(manifest_path.parent,item['path']);need(f.is_file() and sha(f)==item['sha256'],'APK_IDENTITY');apks[key]=f
    need(set(apks)=={'target','instrumentation'},'APK_SET')
    return {'grant':grant,'manifest':manifest,'seconds':seconds,'apks':apks,'grantSha256':sha(grant_path)}

def update_status(path,owner,conversation,status,details):
    need(status in ('in_use','released'),'INVALID_DEVICE_STATUS_WRITE');before=path.read_bytes();value=read_json(path)
    need(value.get('owner')==owner and value.get('conversation')==conversation and value.get('serial')==SERIAL and value.get('status') in ('granted','in_use'),'DEVICE_STATUS_OWNER_CHANGED')
    need(path.read_bytes()==before,'DEVICE_STATUS_CHANGED');value.update(details);value['status']=status
    temp=path.with_name(path.name+'.'+conversation.replace('/','_')+'.pending');need(not temp.exists(),'DEVICE_STATUS_PENDING_EXISTS')
    with temp.open('xb') as f:f.write((json.dumps(value,indent=2)+'\n').encode());f.flush();os.fsync(f.fileno())
    if path.read_bytes()!=before:temp.unlink();raise ValueError('DEVICE_STATUS_CAS_CHANGED')
    os.replace(temp,path)

def installed_path(text,package,allow_split=False):
    need(package in (PACKAGE,TEST,FORMAL),'UNAUTHORIZED_PACKAGE_PATH')
    need(isinstance(text,str) and all(x not in ('..','.') for x in text.split('/')),'INSTALLED_PATH_TRAVERSAL')
    name=r'(?:base|split_[A-Za-z0-9_.-]+)' if allow_split else 'base'
    pattern=r'/data/app/(?:~~[A-Za-z0-9_=+~-]+/)?'+re.escape(package)+r'-[A-Za-z0-9_=+~-]+/'+name+r'\.apk'
    need(re.fullmatch(pattern,text),'PACKAGE_SPECIFIC_APK_PATH');return text

def install_success(text):need(len(re.findall(r'^\s*Success\s*$',text,re.M))==1 and not re.search(r'Failure|Error:',text),'INSTALL_DID_NOT_REPORT_SUCCESS')

def public_metadata(text):
    rows=re.findall(r'^\s*(?:versionCode|versionName|firstInstallTime|lastUpdateTime)=.*$',text,re.M)
    need(any('versionCode=' in x for x in rows) and any('lastUpdateTime=' in x for x in rows),'PUBLIC_PACKAGE_METADATA_MISSING')
    return '\n'.join(x.strip() for x in rows)+'\n'
