"""Black-box public ABI checks for complete 3MF projects; public synthetic inputs only."""
import argparse
import base64
import copy
import ctypes
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import time
import xml.etree.ElementTree as ET
import zipfile

parser=argparse.ArgumentParser()
parser.add_argument('--build',type=Path,required=True)
parser.add_argument('--cube',type=Path,required=True)
parser.add_argument('--output',type=Path,required=True)
args=parser.parse_args()
args.build=args.build.resolve()
args.cube=args.cube.resolve()
args.output=args.output.resolve()
args.output.mkdir(parents=True,exist_ok=False)
gate=args.build/'Release/orca_mobile_slicing_json_gate.exe'
environment=os.environ.copy()
environment['PATH']=os.pathsep.join(sorted({str(p.parent) for p in args.build.rglob('*.dll')}))+os.pathsep+environment.get('PATH','')
checks=[]

def sha(path):
    with path.open('rb') as stream:return hashlib.file_digest(stream,'sha256').hexdigest()

def execute(label,body,success=True,workspace=None):
    work=args.output/label;work.mkdir()
    request=work/'request.json';result=work/'result.json'
    request.write_text(json.dumps({'schemaVersion':2,'projectId':'public-fixture','projectRevision':1,**body}),encoding='utf-8')
    with (work/'native.log').open('w',encoding='utf-8') as output:
        proc=subprocess.run([str(gate),str(workspace or work/'workspace'),str(request),str(result)],env=environment,stdout=output,stderr=subprocess.STDOUT,timeout=180)
    reply=json.loads(result.read_text(encoding='utf-8'))
    if success:assert proc.returncode==0 and reply.get('ok'),(label,proc.returncode,reply)
    else:assert proc.returncode!=0 and not reply.get('ok'),(label,proc.returncode,reply)
    checks.append({'case':label,'exitCode':proc.returncode,'ok':reply.get('ok')})
    return reply.get('result',reply)

directories=[os.add_dll_directory(p) for p in sorted({str(p.parent) for p in args.build.rglob('*.dll')})] if os.name=='nt' else []
native=ctypes.CDLL(str(args.build/'Release/orca_mobile_slicing_sdk_c.dll'))
native.orca_mobile_slicing_version.restype=ctypes.c_char_p
native.orca_mobile_slicing_capabilities.restype=ctypes.c_char_p
assert native.orca_mobile_slicing_version().decode()=='orca-mobile-slicing-sdk/1.0.0'
capabilities=json.loads(native.orca_mobile_slicing_capabilities())
assert capabilities==execute('capabilities',{'operation':'capabilities'})
assert capabilities['completeProjectExport'] and capabilities['abiVersion']=='1.0' and capabilities['contractVersion']=='1.2'

cube=args.output/'cube.obj';shutil.copyfile(args.cube,cube);cube_hash=sha(cube)
base=execute('base-complete',{'operation':'exportProject','inputPath':str(cube),'completeProject':True,'exportMode':'complete'})
assert base['derivative'] is False and base['plateCount']==1
base_project=Path(base['artifacts'][0]['path'])
assert sha(cube)==cube_hash

# Build a two-plate, three-instance public fixture using the real native writer's
# own XML, so config/preset/version semantics are not approximated by a mock.
ns={'c':'http://schemas.microsoft.com/3dmanufacturing/core/2015/02'}
ET.register_namespace('',ns['c'])
ET.register_namespace('p','http://schemas.microsoft.com/3dmanufacturing/production/2015/06')
ET.register_namespace('BambuStudio','http://schemas.bambulab.com/package/2021')
with zipfile.ZipFile(base_project) as z:entries={i.filename:z.read(i) for i in z.infolist()}
model=ET.fromstring(entries['3D/3dmodel.model'])
opaque_note='public opaque metadata <tag> & 中文'
note=ET.Element('{'+ns['c']+'}metadata',name='public_opaque_note');note.text=opaque_note;model.insert(0,note)
build=model.find('c:build',ns);assert build is not None
item=next(iter(build));build.clear()
for x in (25,60,100):
    instance=copy.deepcopy(item);instance.set('transform',f'1 0 0 0 1 0 0 0 1 {x} 30 0');build.append(instance)
entries['3D/3dmodel.model']=ET.tostring(model,encoding='utf-8',xml_declaration=True)
settings=ET.fromstring(entries['Metadata/model_settings.config'])
plate=next(p for p in settings if p.tag=='plate')
member=next(p for p in plate if p.tag=='model_instance')
object_id=next(p.get('value') for p in member if p.get('key')=='object_id')
for old in [p for p in settings if p.tag=='plate']:settings.remove(old)
for index,instances in ((1,(0,1)),(2,(2,))):
    current=copy.deepcopy(plate)
    for old in [p for p in current if p.tag=='model_instance']:current.remove(old)
    for meta in current:
        if meta.get('key')=='plater_id':meta.set('value',str(index))
        if meta.get('key')=='plater_name':meta.set('value','public plate '+str(index))
    for instance_index in instances:
        node=ET.SubElement(current,'model_instance')
        for key,value in [('object_id',object_id),('instance_id',str(instance_index)),('identify_id',str(1+instance_index))]:
            ET.SubElement(node,'metadata',key=key,value=value)
    ET.SubElement(current,'metadata',key='thumbnail_file',value=f'Metadata/plate_{index}.png')
    settings.append(current)
entries['Metadata/model_settings.config']=ET.tostring(settings,encoding='utf-8',xml_declaration=True)
entries['Auxiliaries/public-note.txt']=b'public opaque source payload; do not execute'
types=ET.fromstring(entries['[Content_Types].xml'])
ET.SubElement(types,'{http://schemas.openxmlformats.org/package/2006/content-types}Default',Extension='txt',ContentType='text/plain')
ET.register_namespace('','http://schemas.openxmlformats.org/package/2006/content-types')
entries['[Content_Types].xml']=ET.tostring(types,encoding='utf-8',xml_declaration=True)
ET.register_namespace('',ns['c'])
config=json.loads(entries['Metadata/project_settings.config'])
config.setdefault('print_settings_id','public-source-process')
entries['Metadata/project_settings.config']=json.dumps(config,indent=2).encode()
preset={'version':'2.3.1.10','name':config['print_settings_id'],'type':'process','from':'user','inherits':'',
        'print_settings_id':config['print_settings_id'],'layer_height':config['layer_height']}
entries['Metadata/process_settings_1.config']=json.dumps(preset,indent=2).encode()
png=base64.b64decode('iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8/x8AAwMCAO+aPQkAAAAASUVORK5CYII=')
entries['Metadata/plate_1.png']=png;entries['Metadata/plate_2.png']=png
relationships=ET.fromstring(entries['_rels/.rels'])
ET.SubElement(relationships,'{http://schemas.openxmlformats.org/package/2006/relationships}Relationship',
              Id='public-preview',Target='/Metadata/plate_1.png',Type='http://schemas.openxmlformats.org/package/2006/relationships/metadata/thumbnail')
ET.register_namespace('','http://schemas.openxmlformats.org/package/2006/relationships')
entries['_rels/.rels']=ET.tostring(relationships,encoding='utf-8',xml_declaration=True)
ET.register_namespace('',ns['c'])
source=args.output/'public-multiplate.3mf'
with zipfile.ZipFile(source,'w',compression=zipfile.ZIP_DEFLATED) as z:
    for name,data in entries.items():z.writestr(name,data)
source_hash=sha(source)

opened=execute('open-complete',{'operation':'import','inputPath':str(source),'completeProject':True})['project']
assert len(opened['objects'])==1 and len(opened['objects'][0]['instances'])==3
assert [len(p['members']) for p in opened['nativePlates']]==[2,1]
saved=execute('save-complete',{'operation':'exportProject','inputPath':str(source),'completeProject':True,'exportMode':'complete',
    'selectedPlateId':'1','projectCommands':[{'type':'duplicate','objectIndex':0,'instanceIndex':0,'offset':[0,40,0]}],
    'config':{'layer_height':0.24}})
assert saved['derivative'] is False and saved['plateCount']==2
output=Path(saved['artifacts'][0]['path'])
reopened=execute('reopen-complete',{'operation':'import','inputPath':str(output),'completeProject':True})['project']
assert len(reopened['objects'][0]['instances'])==4
assert [len(p['members']) for p in reopened['nativePlates']]==[3,1]
assert abs(float(reopened['config']['layer_height'])-0.24)<1e-8
with zipfile.ZipFile(output) as z:
    assert z.read('Auxiliaries/public-note.txt')==entries['Auxiliaries/public-note.txt']
    assert z.read('Metadata/process_settings_1.config')==entries['Metadata/process_settings_1.config']
    types=ET.fromstring(z.read('[Content_Types].xml'))
    assert any(n.get('Extension')=='txt' and n.get('ContentType')=='text/plain' for n in types)
    settings=ET.fromstring(z.read('Metadata/model_settings.config'))
    labels=[int(n.get('value')) for n in settings.iter('metadata') if n.get('key')=='identify_id']
    assert sorted(labels)==[1,2,3,4],labels
    assert 'Metadata/plate_1.png' not in z.namelist() and 'Metadata/plate_2.png' not in z.namelist()
    model=ET.fromstring(z.read('3D/3dmodel.model'))
    assert next(n.text for n in model.findall('c:metadata',ns) if n.get('name')=='public_opaque_note')==opaque_note
    assert not any(n.get('name') in ('Thumbnail','Thumbnail_Small','Thumbnail_Middle','Poster') for n in model.findall('c:metadata',ns))
    relationships=ET.fromstring(z.read('_rels/.rels'))
    assert not any('thumbnail' in n.get('Type','') for n in relationships)
assert saved['embeddedPresetCount']==1
execute('reject-partial-as-complete',{'operation':'exportProject','inputPath':str(source),'exportMode':'complete'},success=False)
derived=execute('legacy-derived',{'operation':'exportProject','inputPath':str(cube),'confirmDerivedProject':True})
assert derived['derivative'] is True

# A pre-existing hard link at the final artifact path must never turn an
# otherwise harmless repeat export into a source rewrite.
for mode in ('complete','derived'):
    body={'operation':'exportProject','inputPath':str(cube),'exportMode':mode,
          'completeProject':mode=='complete','confirmDerivedProject':True}
    workspace=args.output/('alias-'+mode)
    created=execute('alias-base-'+mode,body,workspace=workspace)
    target=Path(created['artifacts'][0]['path']);target.unlink();os.link(cube,target)
    rejected=execute('alias-reject-'+mode,body,success=False,workspace=workspace)
    assert 'SOURCE_OVERWRITE_FORBIDDEN' in rejected['error']['message'],rejected
    assert sha(cube)==cube_hash
    target.unlink()

saved_output_hash=sha(output)

def archive_case(label,edited):
    path=args.output/(label+'.3mf')
    with zipfile.ZipFile(path,'w',compression=zipfile.ZIP_DEFLATED) as z:
        for name,data in edited.items():z.writestr(name,data)
    before=sha(path)
    rejected=execute(label,{'operation':'exportProject','inputPath':str(path),'completeProject':True,
                           'exportMode':'complete','selectedPlateId':'1'},success=False)
    assert sha(path)==before
    return rejected['error']['message']

unknown=dict(entries)
relationships=ET.fromstring(unknown['_rels/.rels'])
ET.SubElement(relationships,'{http://schemas.openxmlformats.org/package/2006/relationships}Relationship',
              Id='unknown-required',Target='/Auxiliaries/public-note.txt',Type='urn:unsupported:vendor-geometry')
ET.register_namespace('','http://schemas.openxmlformats.org/package/2006/relationships')
unknown['_rels/.rels']=ET.tostring(relationships,encoding='utf-8',xml_declaration=True)
ET.register_namespace('',ns['c'])
assert 'UNSUPPORTED_COMPLETE_OPC' in archive_case('unknown-relationship',unknown)
duplicate=dict(entries);duplicate['Metadata/MODEL_SETTINGS.config']=entries['Metadata/model_settings.config']
assert '3MF_DUPLICATE_ARCHIVE_ENTRY' in archive_case('duplicate-entry',duplicate)
unknown=dict(entries)
model=ET.fromstring(unknown['3D/3dmodel.model']);model.set('requiredextensions','vendor')
model.set('xmlns:vendor','urn:unsupported:required-model-semantics')
unknown['3D/3dmodel.model']=ET.tostring(model,encoding='utf-8',xml_declaration=True)
assert 'required_extension' in archive_case('unknown-required-model-extension',unknown)
# Unknown member payload is not retained by the native settings writer.
# All three known keys and the legacy derived path were exercised above.
for label,mutation in (
    ('unknown-instance-directive',lambda m:ET.SubElement(m,'metadata',key='vendor_future_instance_material_route',value='preserve-or-reject-77')),
    ('unknown-instance-attribute',lambda m:m.set('vendor_material_route','77')),
    ('unknown-instance-child',lambda m:ET.SubElement(m,'object',id='77')),
    ('unknown-instance-metadata-attribute',lambda m:m.find('metadata').set('vendor_route','77')),
    ('unknown-instance-namespaced-metadata',lambda m:ET.SubElement(m,'{urn:vendor:instance}metadata',key='object_id',value='77')),
    ('unknown-instance-namespaced-attribute',lambda m:m.find('metadata').set('{urn:vendor:instance}key','77')),
    ('unknown-instance-text',lambda m:setattr(m,'text','vendor manufacturing route 77')),
    ('nested-instance-metadata',lambda m:ET.SubElement(m.find('metadata'),'metadata',key='object_id',value='77')),
):
    edited=dict(entries)
    settings=ET.fromstring(edited['Metadata/model_settings.config'])
    member=settings.find('.//plate/model_instance');assert member is not None
    mutation(member)
    edited['Metadata/model_settings.config']=ET.tostring(settings,encoding='utf-8',xml_declaration=True)
    message=archive_case(label,edited)
    assert 'instance_' in message or (label=='nested-instance-metadata' and 'COMPLETE_PROJECT_PLATE_MEMBERSHIP_UNRESOLVED' in message), message
    assert sha(output)==saved_output_hash, 'Rejected operation changed a prior valid output'
assert sha(source)==source_hash and sha(cube)==cube_hash
(args.output/'summary.json').write_text(json.dumps({'checks':checks,'inputSha256':source_hash,'outputSha256':sha(output)},indent=2)+'\n',encoding='utf-8')
print(json.dumps({'checks':len(checks),'sourceUnchanged':True,'plates':2,'instances':4,'output':str(args.output)}))
