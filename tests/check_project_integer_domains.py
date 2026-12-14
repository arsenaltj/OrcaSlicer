"""PROJ-R02 public C ABI integer-domain regression: no UI filtering."""
import argparse, ctypes, hashlib, json, os
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('--build',type=Path,required=True)
p.add_argument('--cube',type=Path,required=True)
p.add_argument('--prepared',type=Path,required=True)
p.add_argument('--output',type=Path,required=True)
a=p.parse_args(); a.build=a.build.resolve(); a.output.mkdir(parents=True,exist_ok=False)
dirs=[os.add_dll_directory(str(x)) for x in {f.parent for f in a.build.rglob('*.dll')}]
api=ctypes.CDLL(str((a.build/'Release/orca_mobile_slicing_sdk_c.dll').resolve()))
api.orca_mobile_slicing_create.argtypes=[ctypes.c_char_p];api.orca_mobile_slicing_create.restype=ctypes.c_void_p
api.orca_mobile_slicing_execute.argtypes=[ctypes.c_void_p,ctypes.c_char_p,ctypes.c_void_p,ctypes.c_void_p,ctypes.POINTER(ctypes.c_void_p)]
api.orca_mobile_slicing_free_string.argtypes=[ctypes.c_void_p];api.orca_mobile_slicing_destroy.argtypes=[ctypes.c_void_p]
h=api.orca_mobile_slicing_create(str((a.output/'workspace').resolve()).encode());calls=[]
sha=lambda f:hashlib.sha256(f.read_bytes()).hexdigest()
def call(r):
    raw=ctypes.c_void_p();code=api.orca_mobile_slicing_execute(h,json.dumps(r).encode(),None,None,ctypes.byref(raw))
    try:b=json.loads(ctypes.string_at(raw))
    finally:api.orca_mobile_slicing_free_string(raw)
    calls.append(dict(request=r,code=code,response=b));(a.output/'calls.json').write_text(json.dumps(calls,indent=2));return code,b
try:
    original=sha(a.cube)
    code,b=call(dict(operation='openProjectSession',workspaceId='overflow-review',projectId='p',inputPath=str(a.cube.resolve()),inputSha256=original,revision=1,geometryRevision=1,activationGeneration=1,config={'filament_colour':['#FF0000','#0000FF','#00FF00'],'filament_density':[1.24]*3,'filament_map':[1,1,1]},projectCommands=[dict(type='createPlate',plateId='1',name='Workspace'),dict(type='assignImportedMembers',plateId='1'),dict(type='selectPlate',plateId='1')]))
    assert code==0,b
    authority=b['result']['authority'];binding={k:authority[k] for k in ['sessionId','workspaceId','projectId','inputSha256','activationGeneration']}
    command=dict(type='importPreparedModel',inputPath=str(a.prepared.resolve()),inputSha256=sha(a.prepared),units='mm',upAxis='Z',inputRole='manufacturing-copy',targetPlateId='1',dependencyRefs=[],materialSlotMap=[4294967297]*3)
    initial_snapshot=b['result']['project']
    prepared_original=sha(a.prepared)
    published_paths=[Path(initial_snapshot[k]) for k in ['scenePath','snapshotPath','sourceProfilePath']]+[Path(initial_snapshot['canonicalFaceMapping']['path'])]
    published={str(path):sha(path) for path in published_paths}
    expected_failures=0
    invalid_values=[4294967297,18446744073709551616,18446744073709551615,9223372036854775808,9223372036854775807,-9223372036854775808,-1,0,1.0,1.5,True,False,'1',4]
    for i,value in enumerate(invalid_values):
        bad=dict(command,materialSlotMap=[value]*3)
        code,b=call(dict(binding,operation='prepareProjectTransaction',requestId='bad-map-'+str(i),expectedRevision=1,expectedGeometryRevision=1,commands=[bad,dict(type='arrange')]))
        assert code!=0 and 'PREPARED_MATERIAL_MAP_INVALID' in b['error']['message'],b
        expected_failures+=1
        code,current=call(dict(binding,operation='getProjectSnapshot'))
        assert code==0 and current['result']['project']==initial_snapshot
    for field in ['objectIndex','instanceIndex']:
        for value in [4294967296,18446744073709551615,-1,0.5,True]:
            member=dict(objectIndex=0,instanceIndex=0);member[field]=value
            code,b=call(dict(binding,operation='prepareProjectTransaction',requestId='member-'+field+str(value),expectedRevision=1,expectedGeometryRevision=1,commands=[dict(type='assignPlateMembers',plateId='1',members=[member])]))
            assert code!=0 and 'PLATE_MEMBER_INVALID' in b['error']['message'],b
            expected_failures+=1
    for value in [4294967296,18446744073709551615,-1,0.5,True]:
        code,b=call(dict(binding,operation='prepareProjectTransaction',requestId='material-'+str(value),expectedRevision=1,expectedGeometryRevision=1,commands=[dict(type='assignMaterial',filamentIndex=value)]))
        assert code!=0,b
        expected_failures+=1
    appearance=a.output/'appearance-numeric.json'
    for i,value in enumerate([4294967296,18446744073709551615,-1,1.0,0.5,True,False,3]):
        appearance.write_text(json.dumps(dict(schemaVersion=1,units='mm',upAxis='Z',geometrySha256=original,materialIds=[value]*12)))
        code,b=call(dict(binding,operation='prepareProjectTransaction',requestId='appearance-'+str(i),expectedRevision=1,expectedGeometryRevision=1,commands=[dict(type='applyAppearance',appearancePath=str(appearance.resolve()),appearanceSha256=sha(appearance))]))
        assert code!=0 and 'APPEARANCE_MATERIAL_OUT_OF_RANGE' in b['error']['message'],b
        expected_failures+=1
    assert all(sha(Path(path))==digest for path,digest in published.items())
    for i,mapping in enumerate([[1,2,3],[1,1,1]]):
        code,b=call(dict(binding,operation='prepareProjectTransaction',requestId='valid-'+str(i),expectedRevision=1,expectedGeometryRevision=1,commands=[dict(command,materialSlotMap=mapping),dict(type='arrange')]))
        assert code==0,b
        candidate=b['result'];assert candidate['project']['canonicalFaceMapping']['complete'] is True
        code,b=call(dict(binding,operation='discardProjectTransaction',requestId='valid-'+str(i),candidateId=candidate['candidateId'],requestHash=candidate['requestHash']))
        assert code==0,b
    code,current=call(dict(binding,operation='getProjectSnapshot'));assert code==0 and current['result']['project']==initial_snapshot
    summary=dict(passed=True,expectedFailures=expected_failures,calls=len(calls),validMultiAndCollapsedMappings=True,sourceUnchanged=sha(a.cube)==original and sha(a.prepared)==prepared_original,publishedArtifactsUnchanged=all(sha(Path(path))==digest for path,digest in published.items()))
    assert summary['sourceUnchanged']
    (a.output/'summary.json').write_text(json.dumps(summary,indent=2));print(json.dumps(summary))

finally:api.orca_mobile_slicing_destroy(h)
