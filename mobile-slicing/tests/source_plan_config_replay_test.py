"""Local public C ABI replay regression; no device/network automation.

--fixtures-only emits a synthetic 3MF and prepare JSON for the existing JSON gate.
Without it, --library must name a source-matched library for the local CPU.
"""
import argparse,ctypes as C,hashlib,json,os,zipfile
from pathlib import Path

COLORS=['#282629','#F6F7F9','#EA9A92','#F3DCD8','#A28F94']
def fixture(path,with_support=False):
 profile={'filament_colour':COLORS,'filament_density':['1.24']*5,'filament_diameter':['1.75']*5,'filament_map':['1']*5,
  'filament_is_mixed':['0','0','0','1','1'],'filament_mixed_components':['','','','2,3','3,1,2'],
  'filament_mixed_sublayer_ratios':['','','','0.750000,0.250000','0.300000,0.350000,0.350000'],
  'enable_mixed_color_sublayer':'0','nozzle_diameter':['0.4'],'enable_prime_tower':'0','silent_mode':'0',
  'bbl_use_printhost':'0','default_nozzle_volume_type':['Standard']*4,'deretract_speed_extruder_change':['0'],
  'enable_filament_dynamic_map':'0','extruder_variant_list':['Direct Drive Standard']*4,'filament_colour_type':['1']*5,
  'filament_deretraction_speed':['nil']*5,'filament_long_retractions_when_cut':['nil']*5}
 vertices=[(0,0,0),(8,0,0),(0,12,0),(0,0,16)];faces=[(0,2,1),(0,1,3),(1,2,3),(2,0,3)]
 if with_support:
  profile.update({'enable_support':'1','support_type':'normal(auto)','support_filament':'6','support_interface_filament':'6','support_on_build_plate_only':'0'})
  vertices=[];faces=[]
  for x0,y0,z0,x1,y1,z1 in [(4,4,0,8,8,4),(0,0,4,12,12,6)]:
   off=len(vertices);vertices.extend([(x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0),(x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)])
   faces.extend(tuple(off+i for i in face) for face in [(0,2,1),(0,3,2),(4,5,6),(4,6,7),(0,1,5),(0,5,4),(1,2,6),(1,6,5),(2,3,7),(2,7,6),(3,0,4),(3,4,7)])
 mesh='<vertices>'+''.join(f'<vertex x="{x}" y="{y}" z="{z}"/>' for x,y,z in vertices)+'</vertices><triangles>'
 for i,(a,b,c) in enumerate(faces):mesh+=f'<triangle v1="{a}" v2="{b}" v3="{c}"'+(' paint_color="8" paint_supports="4"' if i==0 and not with_support else '')+'/>'
 mesh+='</triangles>'
 model='<model xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02" xmlns:p="http://schemas.microsoft.com/3dmanufacturing/production/2015/06" unit="millimeter" requiredextensions="p"><metadata name="OrcaSlicer">2.5.0</metadata><resources><object id="1" type="model"><mesh>'+mesh+'</mesh></object></resources><build><item objectid="1"/></build></model>'
 with zipfile.ZipFile(path,'x',zipfile.ZIP_DEFLATED) as z:
  z.writestr('[Content_Types].xml','<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>')
  z.writestr('_rels/.rels','<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="rel-1" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>')
  z.writestr('3D/3dmodel.model',model)
  z.writestr('Metadata/model_settings.config','<config><plate><metadata key="plater_id" value="1"/><model_instance><metadata key="object_id" value="1"/><metadata key="instance_id" value="0"/></model_instance></plate></config>')
  z.writestr('Metadata/project_settings.config',json.dumps(profile))

# Real source archives for the public C ABI path; fixture generation alone is
# never counted as execution. Every request retains five source/eight execution
# materials and the independently confirmed support route to ID7/tool5.
def source_domain_fixtures(output,request):
 cases=[]
 with zipfile.ZipFile(request['inputPath']) as z:original={name:z.read(name) for name in z.namelist()}
 keys=['extruder','support_filament','support_interface_filament','sparse_infill_filament_id','internal_solid_filament_id',
       'top_surface_filament_id','bottom_surface_filament_id','outer_wall_filament_id','inner_wall_filament_id']
 def emit(label,files,patch=None,accept=False):
  path=output/(label+'.3mf')
  with zipfile.ZipFile(path,'x',zipfile.ZIP_DEFLATED) as z:
   for name,data in files.items():z.writestr(name,data)
  value={**request,'inputPath':str(path.resolve()),'inputSha256':hashlib.sha256(path.read_bytes()).hexdigest(),**(patch or {})}
  cases.append((label,value,accept))
 for key in keys:
  for scope in ['global','object','part','height-range']:
   if scope=='global' and key.startswith('support_'):continue # explicitly replaced by the valid v2 routes
   files=dict(original)
   if scope=='global':
    profile=json.loads(files['Metadata/project_settings.config']);profile[key]='6';files['Metadata/project_settings.config']=json.dumps(profile).encode()
   elif scope=='height-range':files['Metadata/layer_config_ranges.xml']=f'<objects><object id="1"><range min_z="0" max_z="3"><option opt_key="{key}">6</option></range></object></objects>'.encode()
   else:
    metadata=f'<metadata key="{key}" value="6"/>'
    entry=metadata if scope=='object' else '<part id="1" subtype="normal_part">'+metadata+'</part>'
    settings=files['Metadata/model_settings.config'].decode().replace('<config>','<config><object id="1">'+entry+'</object>',1)
    files['Metadata/model_settings.config']=settings.encode()
   emit('source-domain-'+scope+'-'+key,files)
 for state,paint in [(5,'2C'),(6,'3C')]:
  files=dict(original);files['3D/3dmodel.model']=files['3D/3dmodel.model'].decode().replace('<triangle v1=',f'<triangle paint_color="{paint}" v1=',1).encode()
  emit('source-domain-paint-'+str(state),files,accept=state==5)
 emit('source-domain-process-override',original,{'processOverrides':{**request['processOverrides'],'outer_wall_filament_id':6}})
 emit('source-domain-command',original,{'projectCommands':request['projectCommands']+[{'type':'setParameters','scope':'project','values':{'outer_wall_filament_id':6}}]})
 emit('source-domain-assignment',original,{'projectCommands':request['projectCommands']+[{'type':'assignMaterial','objectIndex':0,'volumeIndex':0,'filamentIndex':5}]})
 (output/'source-domain-cases.json').write_text(json.dumps(cases,indent=2),encoding='utf8')
 return cases

def main():
 p=argparse.ArgumentParser();p.add_argument('output',type=Path);p.add_argument('--library',type=Path);p.add_argument('--fixtures-only',action='store_true');p.add_argument('--support-execution',action='store_true');args=p.parse_args()
 if not args.fixtures_only and not args.library:p.error('--library or --fixtures-only required')
 args.output.mkdir(parents=True,exist_ok=False);source=args.output/'mixed-source.3mf';fixture(source,args.support_execution)
 digest=hashlib.sha256(source.read_bytes()).hexdigest()
 request={'schemaVersion':2,'inputPath':str(source.resolve()),'inputSha256':digest,'projectId':'source-config-replay','projectRevision':1,
  'operation':'prepareSourceMaterialPlan','sourceMaterialPlanVersion':1,'devicePresetId':'honor/forge-6-head-0.4',
  'physicalBindings':[{'materialId':i,'slot':i,'tool':i,'materialPresetId':'wondermaker/pla-basic','color':c,'purpose':'model'} for i,c in enumerate(COLORS[:3])],
  'physicalOverrides':[],'processOverrides':{'layer_height':.2},'machineOverrides':{},'globalSnapshot':{'version':1},'maxThreads':1,
  'transforms':[{'objectIndex':0,'translation':[25,25,0]}],
  'projectCommands':[{'type':'setParameters','scope':'project','values':{'layer_height':.27}},
                     {'type':'setParameters','scope':'object','objectIndex':0,'values':{'wall_loops':2}}]}
 if args.support_execution:
  request['sourceMaterialPlanVersion']=2
  for row in range(3,6):request['physicalBindings'].append({'materialId':row+2,'slot':row,'tool':row,'materialPresetId':'wondermaker/pla-basic','color':'#FFFFFF','purpose':'support' if row==5 else 'model'})
  request['supportRoutes']={'bodyMaterialId':7,'interfaceMaterialId':7}
  request['physicalOverrides']=[{'materialId':7,'values':{'nozzle_temperature':[213]}}]
 (args.output/'prepare.request.json').write_text(json.dumps(request,indent=2),encoding='utf8')
 domain_cases=source_domain_fixtures(args.output,request) if args.support_execution else []
 inherit_cases=[]
 if args.support_execution:
  for body in [None,0]:
   for interface in [None,7]:
    routes={'bodyMaterialId':body,'interfaceMaterialId':interface}
    inherit_cases.append((f'inherit-{body}-{interface}',{**request,'supportRoutes':routes}))
  (args.output/'support-inherit-cases.json').write_text(json.dumps(inherit_cases,indent=2),encoding='utf8')
 if args.fixtures_only:print('Fixtures only; no SDK executed.');return
 runtime=os.add_dll_directory(str(args.library.resolve().parent)) if os.name=='nt' else None
 lib=C.CDLL(str(args.library.resolve()));event=C.CFUNCTYPE(None,C.c_char_p,C.c_void_p)
 lib.orca_mobile_slicing_create.argtypes=[C.c_char_p];lib.orca_mobile_slicing_create.restype=C.c_void_p
 lib.orca_mobile_slicing_execute.argtypes=[C.c_void_p,C.c_char_p,event,C.c_void_p,C.POINTER(C.c_void_p)];lib.orca_mobile_slicing_execute.restype=C.c_int
 lib.orca_mobile_slicing_free_string.argtypes=[C.c_void_p];lib.orca_mobile_slicing_destroy.argtypes=[C.c_void_p]
 handle=lib.orca_mobile_slicing_create(str(args.output.resolve()).encode());assert handle;callback=event(lambda *_:None)
 def execute(label,value,accept=True):
  (args.output/(label+'.request.json')).write_text(json.dumps(value,indent=2),encoding='utf8');result=C.c_void_p()
  status=lib.orca_mobile_slicing_execute(handle,json.dumps(value).encode(),callback,None,C.byref(result));assert result.value
  try:envelope=json.loads(C.string_at(result.value))
  finally:lib.orca_mobile_slicing_free_string(result)
  (args.output/(label+'.result.json')).write_text(json.dumps(envelope,indent=2),encoding='utf8')
  assert (status==0 and envelope.get('ok')) if accept else (status!=0 and not envelope.get('ok')),envelope
  if not accept and label.startswith('source-domain-'):
   expected='MATERIAL_REMAP_REQUIRED' if label=='source-domain-assignment' else 'SOURCE_PLAN_SOURCE_'
   assert expected in json.dumps(envelope),envelope
  return envelope.get('result',{})
 try:
  for label,value,accept in domain_cases:execute(label,value,accept)
  if args.support_execution:
   descriptor=execute('source-domain-descriptor',{**request,'operation':'inspectSourceMaterials'})
   assert descriptor['supportRouteConfirmationRequired'] is True and len(descriptor['logicalMaterials'])==5
   assert descriptor.get('routingVerified',False) is False
  plan=execute('prepare',request);config=plan['manufacturingConfig']
  assert len(plan['logicalMaterials'])==5 and len(plan['physicalBindings'])==(6 if args.support_execution else 3) and sum(r['isMixed'] for r in plan['logicalMaterials'])==2
  if args.support_execution:
   assert plan['schemaVersion']==2 and len(plan['executionMaterials'])==8 and plan['sourceToExecutionIds']==list(range(5))
   assert config['support_filament']=='8' and config['support_interface_filament']=='8'
   assert config['nozzle_temperature'].split(',')[7]=='213'
   assert plan['executionMaterials'][:5]==plan['logicalMaterials']
   hashes=set()
   for label,value in inherit_cases:
    candidate=execute(label,value);routes=value['supportRoutes'];cfg=candidate['manufacturingConfig']
    assert candidate['supportRoutes']==routes
    assert cfg['support_filament']==str(0 if routes['bodyMaterialId'] is None else routes['bodyMaterialId']+1)
    assert cfg['support_interface_filament']==str(0 if routes['interfaceMaterialId'] is None else routes['interfaceMaterialId']+1)
    assert candidate['logicalMaterials']==plan['logicalMaterials'] and candidate['executionMaterials']==plan['executionMaterials']
    hashes.add((candidate['planSha256'],candidate['configSha256'],candidate['materialFingerprint']))
    current={**value,'config':cfg,'expectedPlanSha256':candidate['planSha256'],'executeEffectiveConfig':True,'confirmMaterialMapping':True}
    restored=execute(label+'-update',{**current,'operation':'update'})
    assert restored['project']['config']==cfg
    execute(label+'-stale',{**current,'operation':'update','expectedPlanSha256':plan['planSha256']},False)
    execute(label+'-wrong-config',{**current,'operation':'update','config':config},False)
    result=execute(label+'-slice',{**current,'operation':'slice','outputDir':str((args.output/(label+'-slice')).resolve())})
    actual=result['actualSourceMaterialEvidence']
    assert actual['supportRoutes']==routes and actual['planSha256']==candidate['planSha256']
    assert actual['configSha256']==candidate['configSha256']==actual['requestedConfigSha256']
    assert result['effectiveConfig']==cfg
   for index in range(3):assert len({row[index] for row in hashes})==4
   for key in ['bodyMaterialId','interfaceMaterialId']:
    for n,bad in enumerate([-1,1.0,True,'0',[],{},3,4,8]):
     execute(f'invalid-{key}-{n}',{**request,'supportRoutes':{'bodyMaterialId':None,'interfaceMaterialId':None,key:bad}},False)
   for n,bad in enumerate([None,{},[],{'bodyMaterialId':None},{'interfaceMaterialId':None},{'bodyMaterialId':None,'interfaceMaterialId':None,'extra':None}]):
    execute(f'invalid-routes-{n}',{**request,'supportRoutes':bad},False)
   missing={k:v for k,v in request.items() if k!='supportRoutes'}
   execute('missing-support-routes',missing,False)
   execute('legacy-plan',{**request,'sourceMaterialPlanVersion':1},False)
   execute('mixed-support',{**request,'supportRoutes':{'bodyMaterialId':3,'interfaceMaterialId':7}},False)
   moved={**request,'physicalBindings':[dict(b) for b in request['physicalBindings']]}
   moved['physicalBindings'][-1]['tool']=6;execute('invalid-tool',moved,False)
   reordered=execute('reordered',{**request,'physicalBindings':list(reversed(request['physicalBindings']))})
   assert reordered['manufacturingConfig']==config and reordered['planSha256']!=plan['planSha256']
  execution={**request,'config':config,'expectedPlanSha256':plan['planSha256'],'executeEffectiveConfig':True,'confirmMaterialMapping':True}
  for operation in ['update','analyze']:
   result=execute(operation,{**execution,'operation':operation,'outputDir':str((args.output/operation).resolve())})
   assert result['project']['config']==config and result['project']['projectCommands']==request['projectCommands']
   assert result['project']['objects'][0]['config']['wall_loops']=='2'
  execute('wrong-config',{**execution,'operation':'update','config':{**config,'layer_height':'0.21'}},False)
  execute('stale-plan',{**execution,'operation':'update','expectedPlanSha256':'0'*64},False)
  inspected=execute('validate',{**execution,'operation':'validateProject'});assert inspected['configSha256']==plan['configSha256']
  sliced=execute('slice',{**execution,'operation':'slice','outputDir':str((args.output/'slice').resolve())})
  assert Path(sliced['gcodePath']).is_file() and sliced['actualSourceMaterialEvidence']['planSha256']==plan['planSha256']
  if args.support_execution:
   evidence=sliced['actualSourceMaterialEvidence']
   assert evidence['schemaVersion']==2 and sliced['previewMaterialIdDomain']=='source-execution-logical'
   assert evidence['supportRoutes']==plan['supportRoutes']
   assert any(row['materialId']==7 and row['toolId']==5 and row['volumeMm3']>0 for row in evidence['actualPhysicalUsage'])
   assert 7 in evidence['logicalUsedIds']
   assert any(row['materialId']==7 and row['purpose']=='support' for row in sliced['activeMaterialRoutes'])
  assert hashlib.sha256(source.read_bytes()).hexdigest()==digest
  print('Public prepare/update/analyze/validate/slice and negative gates passed.')
 finally:lib.orca_mobile_slicing_destroy(handle)
if __name__=='__main__':main()
