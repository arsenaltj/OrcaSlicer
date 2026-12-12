"""Local public C ABI replay regression; no device/network automation.

--fixtures-only emits a synthetic 3MF and prepare JSON for the existing JSON gate.
Without it, --library must name a source-matched library for the local CPU.
"""
import argparse,ctypes as C,hashlib,json,os,zipfile
from pathlib import Path

COLORS=['#282629','#F6F7F9','#EA9A92','#F3DCD8','#A28F94']
def fixture(path):
 profile={'filament_colour':COLORS,'filament_density':['1.24']*5,'filament_diameter':['1.75']*5,'filament_map':['1']*5,
  'filament_is_mixed':['0','0','0','1','1'],'filament_mixed_components':['','','','2,3','3,1,2'],
  'filament_mixed_sublayer_ratios':['','','','0.750000,0.250000','0.300000,0.350000,0.350000'],
  'enable_mixed_color_sublayer':'0','nozzle_diameter':['0.4'],'enable_prime_tower':'0','silent_mode':'0',
  'bbl_use_printhost':'0','default_nozzle_volume_type':['Standard']*4,'deretract_speed_extruder_change':['0'],
  'enable_filament_dynamic_map':'0','extruder_variant_list':['Direct Drive Standard']*4,'filament_colour_type':['1']*5,
  'filament_deretraction_speed':['nil']*5,'filament_long_retractions_when_cut':['nil']*5}
 vertices=[(0,0,0),(8,0,0),(0,12,0),(0,0,16)];faces=[(0,2,1),(0,1,3),(1,2,3),(2,0,3)]
 mesh='<vertices>'+''.join(f'<vertex x="{x}" y="{y}" z="{z}"/>' for x,y,z in vertices)+'</vertices><triangles>'
 for i,(a,b,c) in enumerate(faces):mesh+=f'<triangle v1="{a}" v2="{b}" v3="{c}"'+(' paint_color="8" paint_supports="4"' if i==0 else '')+'/>'
 mesh+='</triangles>'
 model='<model xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02" xmlns:p="http://schemas.microsoft.com/3dmanufacturing/production/2015/06" unit="millimeter" requiredextensions="p"><metadata name="OrcaSlicer">2.5.0</metadata><resources><object id="1" type="model"><mesh>'+mesh+'</mesh></object></resources><build><item objectid="1"/></build></model>'
 with zipfile.ZipFile(path,'x',zipfile.ZIP_DEFLATED) as z:
  z.writestr('[Content_Types].xml','<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>')
  z.writestr('_rels/.rels','<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="rel-1" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>')
  z.writestr('3D/3dmodel.model',model)
  z.writestr('Metadata/model_settings.config','<config><plate><metadata key="plater_id" value="1"/><model_instance><metadata key="object_id" value="1"/><metadata key="instance_id" value="0"/></model_instance></plate></config>')
  z.writestr('Metadata/project_settings.config',json.dumps(profile))

def main():
 p=argparse.ArgumentParser();p.add_argument('output',type=Path);p.add_argument('--library',type=Path);p.add_argument('--fixtures-only',action='store_true');args=p.parse_args()
 if not args.fixtures_only and not args.library:p.error('--library or --fixtures-only required')
 args.output.mkdir(parents=True,exist_ok=False);source=args.output/'mixed-source.3mf';fixture(source)
 digest=hashlib.sha256(source.read_bytes()).hexdigest()
 request={'schemaVersion':2,'inputPath':str(source.resolve()),'inputSha256':digest,'projectId':'source-config-replay','projectRevision':1,
  'operation':'prepareSourceMaterialPlan','sourceMaterialPlanVersion':1,'devicePresetId':'honor/forge-6-head-0.4',
  'physicalBindings':[{'materialId':i,'slot':i,'tool':i,'materialPresetId':'wondermaker/pla-basic','color':c,'purpose':'model'} for i,c in enumerate(COLORS[:3])],
  'physicalOverrides':[],'processOverrides':{'layer_height':.2},'machineOverrides':{},'globalSnapshot':{'version':1},'maxThreads':1,
  'transforms':[{'objectIndex':0,'translation':[25,25,0]}],
  'projectCommands':[{'type':'setParameters','scope':'project','values':{'layer_height':.27}},
                     {'type':'setParameters','scope':'object','objectIndex':0,'values':{'wall_loops':2}}]}
 (args.output/'prepare.request.json').write_text(json.dumps(request,indent=2),encoding='utf8')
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
  return envelope.get('result',{})
 try:
  plan=execute('prepare',request);config=plan['manufacturingConfig']
  assert len(plan['logicalMaterials'])==5 and len(plan['physicalBindings'])==3 and sum(r['isMixed'] for r in plan['logicalMaterials'])==2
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
  assert hashlib.sha256(source.read_bytes()).hexdigest()==digest
  print('Public prepare/update/analyze/validate/slice and negative gates passed.')
 finally:lib.orca_mobile_slicing_destroy(handle)
if __name__=='__main__':main()
