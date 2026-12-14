"""Generate fixed single-active-context Android plans. No SDK/ADB on import."""
import argparse,copy,hashlib,importlib.util,json,pathlib
ROOT=pathlib.Path(__file__).resolve().parents[1]
WORK=ROOT.parents[1]
CUBE='eb07cc088b42a704b63a38105f26fd5f806c2d391d3693f1587f4a136d20c763'

def sha(p):return hashlib.sha256(pathlib.Path(p).read_bytes()).hexdigest()
def host():
 p=WORK/'tests/write_project_parameter_capability_batch.py'
 spec=importlib.util.spec_from_file_location('fixed_host_parameter_plan',p);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m

def refs(value,index_map):
 if isinstance(value,dict):
  if set(value)=={'$ref'}:
   number,tail=value['$ref'].split('/',1);return {'$ref':str(index_map[int(number)])+'/'+tail}
  return {k:refs(v,index_map) for k,v in value.items()}
 if isinstance(value,list):return [refs(v,index_map) for v in value]
 return value

def tokens(request):
 if not isinstance(request,dict):return request
 r=copy.deepcopy(request)
 if r.get('operation')=='openProjectSession':
  r['inputPath']='$INPUT';r['workspaceId']='$WORKSPACE';r['projectId']='$PROJECT'
 if 'restoreRequest' in r:r['restoreRequest']=tokens(r['restoreRequest'])
 return r

def generate(suite):
 m=host();source=WORK/'tests/data/20mm_cube.obj';original=m.generate(source,suite);cases=[]
 for old in original['cases']:
  indices=old['indices'];labels=list(indices);cold='coldReopen' in indices
  if cold:labels=[x for x in labels if x not in ('close','coldReopen','closeCold')]+['close','coldReopen','closeCold']
  new_indices={label:i for i,label in enumerate(labels)};index_map={indices[label]:new_indices[label] for label in labels}
  case=copy.deepcopy(old);case['requests']=[refs(copy.deepcopy(old['requests'][indices[label]]),index_map) for label in labels]
  for item in case['requests']:item['request']=tokens(item['request'])
  case['indices']=new_indices
  case['topology']={'singleActive':True,'episodes':2 if cold else 1,'destroyBefore':'coldReopen' if cold else None}
  case['labelTransformation']=[{'label':label,'hostIndex':indices[label],'androidIndex':new_indices[label]} for label in labels]
  cases.append(case)
 return {'schemaVersion':1,'suite':suite,'fixtureSha256':CUBE,'hostGeneratorSha256':sha(WORK/'tests/write_project_parameter_capability_batch.py'),'hostCheckerSha256':sha(WORK/'tests/check_project_parameter_capabilities.py'),'hostPlanSha256':hashlib.sha256(json.dumps(original,sort_keys=True,separators=(',',':'),ensure_ascii=False).encode()).hexdigest(),'cases':cases,'executeCalls':sum(len(c['requests']) for c in cases),'creates':sum(c['topology']['episodes'] for c in cases),'destroys':sum(c['topology']['episodes'] for c in cases)}

def main():
 p=argparse.ArgumentParser();p.add_argument('--output',required=True,type=pathlib.Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
 for s,n,c in [('a',87,10),('b',200,16)]:
  value=generate(s)
  if value['executeCalls']!=n or value['creates']!=c:raise ValueError('PLAN_COUNTS')
  (a.output/('parameter-'+s+'.json')).write_text(json.dumps(value,ensure_ascii=False,sort_keys=True,separators=(',',':')),encoding='utf8')
if __name__=='__main__':main()
