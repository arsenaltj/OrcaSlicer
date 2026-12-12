"""Synthetic public-CABI compatibility inputs, never execution or approval.

Keep the original replay fixture generator unchanged. A source-qualified runner
must analyze Native placement, prepare, replay, validate and actually slice each
positive; these generated expectations do not stand in for those calls.
"""
import argparse,copy,hashlib,json,zipfile
from pathlib import Path
import source_plan_config_replay_test as original

def generate(output):
 output.mkdir(parents=True,exist_ok=False)
 source=output/'legacy-support-source.3mf';base=output/'base.3mf';original.fixture(base,True)
 with zipfile.ZipFile(base) as z:files={n:z.read(n) for n in z.namelist()}
 profile=json.loads(files['Metadata/project_settings.config']);profile['support_filament']=profile['support_interface_filament']='0'
 files['Metadata/project_settings.config']=json.dumps(profile).encode('utf8')
 with zipfile.ZipFile(source,'x',zipfile.ZIP_DEFLATED) as z:
  for n,data in sorted(files.items()):
   info=zipfile.ZipInfo(n,(2026,12,12,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED;z.writestr(info,data)
 base.unlink()
 request=dict(schemaVersion=2,operation='prepareSourceMaterialPlan',sourceMaterialPlanVersion=1,
  inputPath=str(source.resolve()),inputSha256=hashlib.sha256(source.read_bytes()).hexdigest(),
  projectId='v1-support-compatibility',projectRevision=1,maxThreads=1,devicePresetId='honor/forge-6-head-0.4',
  physicalBindings=[dict(materialId=i,slot=i,tool=[1,0,5][i],materialPresetId='wondermaker/pla-basic',color=original.COLORS[i],purpose='support' if i==2 else 'model') for i in range(3)],
  processOverrides=dict(layer_height=.27),physicalOverrides=[],machineOverrides={},projectCommands=[],transforms=[])
 cases=[]
 def emit(label,value,expectation):
  path=output/(label+'.request.json');path.write_text(json.dumps(value,indent=2,allow_nan=False),encoding='utf8')
  cases.append(dict(label=label,request=path.name,requestSha256=hashlib.sha256(path.read_bytes()).hexdigest(),expectation=expectation))
 expected=dict(prepareAccepted=True,schemaVersion=1,sourceLogicalCount=5,mixedCount=2,physicalCount=3,
  supportSelector=3,interfaceSelector=3,actualSupportMaterialId=2,actualSupportTool=5,
  requiredOperations=['analyze-native-placement','prepareSourceMaterialPlan','update','analyze','validateProject','slice'],
  requirePositiveActualSupportVolume=True,requireIndependentPositiveXYTool5=True,
  note='Use actual prepared config/plan and source-proven normalization. Verify recipe/paint prefix, both selectors through actual effective config and readback, exact physicalT5. No invented source pose or output.')
 emit('v1-support',request,expected)
 reversed_request=copy.deepcopy(request);reversed_request['physicalBindings']=[reversed_request['physicalBindings'][i] for i in (2,0,1)]
 emit('v1-support-reordered',reversed_request,expected)
 all_model=copy.deepcopy(request);all_model['physicalBindings'][2]['purpose']='model'
 emit('v1-all-model',all_model,dict(prepareAccepted=True,schemaVersion=1,supportSelector=0,interfaceSelector=0,requirePositiveActualSupportVolume=False))
 v2=copy.deepcopy(request);v2.update(sourceMaterialPlanVersion=2,supportRoutes=dict(bodyMaterialId=2,interfaceMaterialId=2))
 emit('v2-original-direct-support-purpose-rejected',v2,dict(prepareAccepted=False,error='SOURCE_PLAN_PHYSICAL_BINDING_INVALID'))
 for i,value in enumerate((0,-1,3,1.0,2.0,1.5,2.5,True,False,'1','2',None,[],{},18446744073709551615)):
  invalid={**request,'sourceMaterialPlanVersion':value}
  emit('invalid-version-'+str(i),invalid,dict(prepareAccepted=False,error='SOURCE_MATERIAL_PLAN_VERSION_REQUIRED',rejectBeforeImportOrManufacturing=True))
 missing={k:v for k,v in request.items() if k!='sourceMaterialPlanVersion'}
 emit('missing-prepare-version',missing,dict(prepareAccepted=False,error='SOURCE_MATERIAL_PLAN_VERSION_REQUIRED',ordinaryRequestWithoutVersionRemainsNonSource=True))
 manifest=dict(schema='source-plan-v1-support-public-fixtures-v1',syntheticOnly=True,sourceSha256=request['inputSha256'],cases=cases,executed=False)
 (output/'cases.json').write_text(json.dumps(manifest,indent=2),encoding='utf8');return manifest

if __name__=='__main__':
 parser=argparse.ArgumentParser();parser.add_argument('--output',type=Path,required=True)
 args=parser.parse_args();result=generate(args.output)
 print(str(len(result['cases']))+' synthetic public-CABI inputs generated; no SDK execution or runtime PASS.')
