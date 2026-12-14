"""Independent raw-byte oracle; importing this module never loads SDK or ADB."""
import argparse,copy,hashlib,importlib.util,json,pathlib,re,sys
import parameter_plan
PACKAGE='com.honor.forge.mobile.producerqa23e'
SDK='d05c4b2d8dcd1beef510c7b9793578d0045753287551d9bf8e57e052c87b59dd'
MANIFEST='7dc7531fac99e93f38c0b3892e53666c94b5bb42926268fb4f31113b9c289a81'
def need(x,message):
 if not x:raise ValueError(message)
def load(path):
 def pairs(rows):
  out={}
  for k,v in rows:
   need(k not in out,'DUPLICATE_JSON_KEY');out[k]=v
  return out
 return json.loads(pathlib.Path(path).read_bytes().decode('utf8'),object_pairs_hook=pairs,parse_constant=lambda x:(_ for _ in ()).throw(ValueError('NONFINITE')))
def owned(path,root):
 need(isinstance(path,str) and '\\' not in path and ':' not in path and '\x00' not in path,'ANDROID_POSIX_PATH')
 p=pathlib.PurePosixPath(path);r=pathlib.PurePosixPath(root)
 need(str(p)==path and p.is_absolute() and '..' not in p.parts and p.is_relative_to(r) and p!=r,'ANDROID_OWNED_PATH');return p

def materialize(value,input_path,identity):
 if not isinstance(value,dict):return value
 value=copy.deepcopy(value)
 if value.get('operation')=='openProjectSession':
  need([value.get(k) for k in ['inputPath','workspaceId','projectId']]==['$INPUT','$WORKSPACE','$PROJECT'],'DECLARED_TOKEN_FIELDS')
  value.update(inputPath=input_path,workspaceId=identity,projectId=identity)
 if 'restoreRequest' in value:value['restoreRequest']=materialize(value['restoreRequest'],input_path,identity)
 return value

def check(directory,suite,ordinal,device_root):
 d=pathlib.Path(directory);need(suite in ['a','b'] and type(ordinal) is int,'CASE_ALLOWLIST')
 prefix=next((x for x in ['/data/user/0/'+PACKAGE+'/no_backup/','/data/data/'+PACKAGE+'/no_backup/'] if device_root.startswith(x)),None)
 need(prefix is not None and device_root.startswith(prefix) and re.fullmatch(r'run-[0-9]{8}T[0-9]{6}-[a-f0-9]{8}',device_root[len(prefix):]) is not None,'OWNER_ROOT')
 plan=parameter_plan.generate(suite);need(load(d/'plan.json')==plan,'FROZEN_PLAN');case=copy.deepcopy(plan['cases'][ordinal]);need(load(d/'case.json')==case,'FROZEN_CASE')
 identity=pathlib.PurePosixPath(device_root).name+'-'+suite+str(ordinal)
 for item in case['requests']:item['request']=materialize(item['request'],device_root+'/cube.obj',identity)
 source=parameter_plan.WORK/'tests/check_project_parameter_capabilities.py';need(parameter_plan.sha(source)==plan['hostCheckerSha256'],'HOST_CHECKER_SOURCE')
 sys.path.insert(0,str(source.parent));spec=importlib.util.spec_from_file_location('parameter_independent_host_oracle',source);host=importlib.util.module_from_spec(spec);spec.loader.exec_module(host)
 calls=[]
 for index,item in enumerate(case['requests']):
  prefix=d/'calls'/('%03d'%index);request=load(str(prefix)+'.request.json');response=load(str(prefix)+'.response.json');meta=load(str(prefix)+'.meta.json')
  need(meta['ordinal']==index and meta['label']==next(k for k,v in case['indices'].items() if v==index),'CALL_ORDINAL_LABEL')
  for kind in ['request','response']:need(parameter_plan.sha(pathlib.Path(str(prefix)+'.'+kind+'.json'))==meta[kind+'Sha256'],'RAW_BYTES_SHA')
  need(type(meta['code']) is int and -(2**31)<=meta['code']<2**31,'EXACT_NATIVE_CODE')
  need(meta['episode']==(2 if index>=case['indices'].get('coldReopen',1000) else 1),'SINGLE_CONTEXT_EPISODE')
  calls.append(dict(request=request,response=response,code=meta['code'],passed=True))
  if 'result' in response and 'project' in response['result']:
   project=response['result']['project']
   for key in ['inputPath','scenePath','snapshotPath','sourceProfilePath','sceneMetadataPath','aliasTablePath']:
    if key in project:owned(project[key],device_root)
   if 'canonicalFaceMapping' in project:owned(project['canonicalFaceMapping']['path'],device_root)
  if 'result' in response:
   for ref in response['result'].get('artifacts',[]):
    remote=owned(ref['path'],device_root);local=(d/pathlib.Path(*remote.relative_to(pathlib.PurePosixPath(device_root)).parts)).resolve();need(local.is_relative_to(d.resolve()) and local.is_file() and local.stat().st_size==ref['sizeBytes'] and parameter_plan.sha(local)==ref['sha256'],'NATIVE_ARTIFACT_BYTES')
 need({p.name for p in (d/'calls').iterdir()}=={'%03d.%s.json'%(i,k) for i in range(len(calls)) for k in ['request','response','meta']},'EXACT_RAW_FILES')
 checked=host.validate(case,{'consumer':'public-cabi-session-batch','passed':True,'calls':calls})
 lifecycle=load(d/'lifecycle.json');episodes=case['topology']['episodes'];need(lifecycle==dict(creates=episodes,destroys=episodes,unknown=False,active=False),'ACTUAL_LIFECYCLE_COMPLETION')
 loader=load(d/'loader.json');need(loader['sdkSha256']==SDK and loader['binding']['producerManifestSha256']==MANIFEST,'LOADER_IDENTITY')
 sdkpath=loader['sdkPath'];need(sdkpath.startswith('/data/app/') and pathlib.PurePosixPath(sdkpath).name=='liborca_mobile_slicing_sdk_c.so' and PACKAGE+'-' in sdkpath and str(pathlib.PurePosixPath(sdkpath))==sdkpath and '..' not in pathlib.PurePosixPath(sdkpath).parts,'LOADER_ACTUAL_PATH')
 symbols=loader['nativeEvidence']['symbols'];need([s['name'] for s in symbols]==['orca_mobile_slicing_'+s for s in ['version','capabilities','create','execute','cancel','destroy','free_string']] and all(s['path']==sdkpath for s in symbols) and len({s['base'] for s in symbols})==1 and re.fullmatch(r'0x[0-9a-fA-F]+',symbols[0]['base']) is not None and int(symbols[0]['base'],16)>0,'LOADER_SEVEN_SYMBOLS')
 need(loader['version']=='orca-mobile-slicing-sdk/1.2.0' and loader['capabilities']['sourceCommit']=='23e9998513d35e0edb6d2baea1a56ea18483cea2' and loader['capabilities']['schemaVersion']==2 and loader['capabilities']['abiVersion']=='1.0','LOADER_CAPABILITIES')
 need('libc++_shared.so' not in loader['maps'],'LOADER_SHARED_CPP');mapped={line[line.index('/'):].strip() for line in loader['maps'].splitlines() if 'liborca_mobile_slicing_sdk_c.so' in line and '/' in line};need(mapped=={sdkpath},'LOADER_UNIQUE_MAPPING')
 summary=load(d/'summary.json');need(summary['passed'] is True and summary['suite']==suite and summary['caseId']==case['caseId'] and summary['ordinal']==ordinal and summary['executeCalls']==len(calls) and summary['creates']==episodes and summary['destroys']==episodes and type(summary['pid']) is int and summary['pid']>0 and summary['deviceRoot']==device_root and type(summary['uid']) is int and summary['uid']>0,'CASE_SUMMARY_JOIN')
 need(parameter_plan.sha(d/'cube.obj')==parameter_plan.CUBE,'COLLECTED_FIXTURE')
 return dict(passed=True,suite=suite,caseId=case['caseId'],executeCalls=len(calls),creates=episodes,destroys=episodes,checked=checked,scope='raw collected component; no App CAS')

def main():
 p=argparse.ArgumentParser();p.add_argument('--root',type=pathlib.Path,required=True);p.add_argument('--suite',choices=['a','b'],required=True);p.add_argument('--ordinal',type=int,required=True);p.add_argument('--device-root',required=True);a=p.parse_args();print(json.dumps(check(a.root,a.suite,a.ordinal,a.device_root)))
if __name__=='__main__':main()
