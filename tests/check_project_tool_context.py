"""Real dynamic C ABI qualification of the limited single-STL matrix contract."""
import argparse
import copy
import ctypes
import hashlib
import json
import os
from pathlib import Path
import struct

p = argparse.ArgumentParser()
p.add_argument('--dll', type=Path, required=True)
p.add_argument('--output', type=Path, required=True)
a = p.parse_args()
out = a.output.resolve()
out.mkdir(parents=True, exist_ok=False)
directory = os.add_dll_directory(str(a.dll.resolve().parent))
api = ctypes.CDLL(str(a.dll.resolve()))
api.orca_mobile_slicing_create.argtypes = [ctypes.c_char_p]
api.orca_mobile_slicing_create.restype = ctypes.c_void_p
api.orca_mobile_slicing_execute.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)]
api.orca_mobile_slicing_free_string.argtypes = [ctypes.c_void_p]
api.orca_mobile_slicing_destroy.argtypes = [ctypes.c_void_p]
sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
vertices = [(0,0,0),(20,0,0),(20,20,0),(0,20,0),(0,0,20),(20,0,20),(20,20,20),(0,20,20)]
faces = [(0,2,1),(0,3,2),(4,5,6),(4,6,7),(0,1,5),(0,5,4),(1,2,6),(1,6,5),(2,3,7),(2,7,6),(3,0,4),(3,4,7)]
source = out/'cube.stl'
data = bytearray(b'native tool qualification'.ljust(80,b' ')+struct.pack('<I',len(faces)))
for face in faces:
    data += struct.pack('<12fH',0,0,0,*(v for index in face for v in vertices[index]),0)
source.write_bytes(data)
initial = dict(operation='openProjectSession',schemaVersion=2,workspaceId='tool-w',projectId='tool-p',inputPath=str(source),
               inputSha256=sha(source),revision=1,geometryRevision=1,activationGeneration=1,projectCommands=[dict(type='setParameters',scope='project',values={'wall_loops':2}),dict(type='createPlate',plateId='1'),dict(type='assignPlateMembers',plateId='1',members=[dict(objectIndex=0,instanceIndex=0)])],config={},dependencyRefs=[])
calls = []
handle = api.orca_mobile_slicing_create(str(out/'workspace').encode())


def call(request, error=None):
    raw = ctypes.c_void_p()
    code = api.orca_mobile_slicing_execute(handle,json.dumps(request).encode(),None,None,ctypes.byref(raw))
    try:
        body = json.loads(ctypes.string_at(raw))
    finally:
        api.orca_mobile_slicing_free_string(raw)
    calls.append(dict(request=request,code=code,response=body))
    (out/'calls.json').write_text(json.dumps(calls,indent=2),encoding='utf-8')
    if error:
        assert code != 0 and error in body['error']['message'], body
        return body
    assert code == 0, body
    return body['result']


def bind(opened):
    return {k:opened['authority'][k] for k in ('sessionId','workspaceId','projectId','inputSha256','activationGeneration')}


def context(opened, binding):
    alias = opened['project']['entityAliasTableV1']
    selected = {k:alias[k] for k in ('objectId','instanceId','objectIndex','instanceIndex')}
    caller = {k:opened['authority'][k] for k in ('workspaceId','projectId','inputSha256','revision','geometryRevision')}
    caller.update({k:opened['project'][k] for k in ('sceneSha256','entityMapVersion')})
    request = dict(binding,operation='getProjectToolContext',selection=dict(selected,scope='instance'),callerBinding=caller)
    return call(request), request, selected


try:
    opened = call(initial)
    binding = bind(opened)
    ctx, query, selected = context(opened,binding)
    assert call(dict(binding,operation='getProjectSnapshot')) == opened
    assert not selected['objectId'].startswith('object-0')
    compact_query={k:v for k,v in query.items() if k not in binding or k=='sessionId'}
    ctx=call(compact_query)
    assert ctx['state']=='succeeded' and ctx['toolCanonicalEncoding']=='semantic-json-numbers-v1'
    for path in [opened['project']['scenePath'],opened['project']['canonicalFaceMapping']['path'],opened['project']['aliasTablePath']]:
        target=Path(path);original=target.read_bytes()
        try:
            target.write_bytes(original+b'changed')
            call(query,'TOOL_PUBLICATION_ARTIFACT_CHANGED')
        finally:target.write_bytes(original)
    for key, value, error in [('objectId','object-0','TOOL_ALIAS_MISMATCH'),('instanceIndex',1,'TOOL_SLOT_MISMATCH'),
                              ('instanceIndex',0.0,'TOOL_SLOT_MISMATCH')]:
        bad = copy.deepcopy(query);bad['selection'][key] = value;call(bad,error)
    for key in ('sceneSha256','entityMapVersion'):
        bad = copy.deepcopy(query);bad['callerBinding'][key] = 'wrong';call(bad,'TOOL_PUBLICATION_MISMATCH')
    identity = [1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1]
    delta = identity.copy();delta[12] = 2
    command = dict(type='transformMatrix',selectionScope='instance',space='world',matrixLayout='columnMajor',lengthUnit='mm',
                   nativeContextId=ctx['nativeContextId'],nativeContextHash=ctx['nativeContextHash'],sourceIdentity=ctx['sourceIdentity'],
                   target=selected,deltaMatrix16=delta,pivotWorld=ctx['pivotWorld'],pivotSource='nativeCanonical')

    def request(name, cmd):
        return dict(binding,operation='prepareProjectTransaction',requestId=name,expectedRevision=1,expectedGeometryRevision=1,
                    originBodyHash='a'*64,commands=[cmd])

    for key, value, error in [('nativeContextId','other','NATIVE_TOOL_CONTEXT_MISMATCH'),
                              ('nativeContextHash','other','NATIVE_TOOL_CONTEXT_MISMATCH')]:
        bad = copy.deepcopy(command);bad[key] = value;call(request('bad-'+key,bad),error)
    bad=copy.deepcopy(command);bad['sourceIdentity']['inputSha256']='0'*64
    call(request('bad-source-context',bad),'NATIVE_TOOL_SOURCE_MISMATCH')
    for value in (0.0,True,'0',1):
        bad=copy.deepcopy(command);bad['target']['objectIndex']=value
        call(request('bad-target-'+str(value),bad),'TOOL_SLOT_MISMATCH')
    for value in ('1',True):
        bad=copy.deepcopy(command);bad['deltaMatrix16'][0]=value
        call(request('bad-matrix-number-'+str(value),bad),'INVALID_TOOL_MATRIX')
    for value in ('f'*63,'G'*64):
        call(dict(request('bad-origin-'+value,command),originBodyHash=value),'ORIGIN_BODY_HASH_REQUIRED')
    original_source=source.read_bytes()
    try:
        source.write_bytes(b'changed source'+original_source[14:])
        call(query,'INPUT_IDENTITY_MISMATCH')
    finally:source.write_bytes(original_source)
    for index, value, error in [(3,1e-15,'INVALID_TOOL_AFFINE'),(0,0,'SINGULAR_TOOL_MATRIX'),(12,1e6+1,'INVALID_TOOL_MATRIX'),(4,0.5,'TOOL_SHEAR_UNSUPPORTED_POLICY')]:
        bad = copy.deepcopy(command);bad['deltaMatrix16'][index] = value;call(request('bad-matrix-'+str(index),bad),error)
    call(dict(request('external',dict(type='applyInstanceMatrixCanonicalV1')),replayMode=True),'EXTERNAL_CANONICAL_FORBIDDEN')
    call(request('external-only',dict(type='applyInstanceMatrixCanonicalV1')),'EXTERNAL_CANONICAL_FORBIDDEN')
    prepared = call(request('translate',command))
    assert prepared == call(request('translate',command))
    different=copy.deepcopy(command);different['deltaMatrix16'][0]=1.0
    call(request('translate',different),'REQUEST_ID_CONFLICT')
    assert call(dict(binding,operation='getProjectSnapshot')) == opened
    canonical = prepared['normalizedCommands'][-1]
    assert canonical['type'] == 'applyInstanceMatrixCanonicalV1'
    before, after = canonical['beforeMatrix16'], canonical['absoluteAfterMatrix16']
    assert abs(after[12]-before[12]-2)<1e-9 and before[:12] == after[:12]
    assert not any(k in json.dumps(canonical) for k in ('sessionId','nativeContext','viewEpoch'))
    assert prepared['normalizationBinding']['originBodyHash'] == 'a'*64
    call(dict(binding,operation='adoptProjectRevision',requestId='translate',candidateId=prepared['candidateId'],
              requestHash=prepared['requestHash'],expectedRevision=1,expectedGeometryRevision=1,committedAuthority=prepared['authority']))
    current = call(dict(binding,operation='getProjectSnapshot'))
    assert current['project']['sceneSha256'] == prepared['project']['sceneSha256']
    call(dict(binding,operation='closeProjectSession'))
    api.orca_mobile_slicing_destroy(handle)
    handle = api.orca_mobile_slicing_create(str(out/'fresh-workspace').encode())
    replay = dict(prepared['normalizedRequest'],operation='openProjectSession')
    replay.pop('sessionId',None)
    for field in ('entityAliasTableV1','commandPrefixHashVersion'):
        bad=copy.deepcopy(replay);bad.pop(field)
        call(bad,'CANONICAL_ALIAS_TABLE_REQUIRED' if field=='entityAliasTableV1' else 'CANONICAL_PREFIX_VERSION_REQUIRED')
    bad=copy.deepcopy(replay);bad['entityAliasTableV1']['instanceId']='other';call(bad,'CANONICAL_ALIAS_TABLE_MISMATCH')
    bad=copy.deepcopy(replay);bad['projectCommands'][-1]['absoluteAfterMatrix16'][12]+=1;call(bad,'COMMAND_PREFIX_MISMATCH')
    bad.pop('commandPrefixHash');call(bad,'CANONICAL_HASH_MISMATCH')
    for field,value,error in [('sourceIdentityDigest','0'*64,'CANONICAL_SOURCE_MISMATCH'),
                              ('targetAlias','object-0-instance-0','CANONICAL_ALIAS_MISMATCH')]:
        bad=copy.deepcopy(replay);bad.pop('commandPrefixHash');bad['projectCommands'][-1][field]=value;call(bad,error)
    bad=copy.deepcopy(replay);bad.pop('commandPrefixHash');bad['projectCommands'][0]['values']['wall_loops']=3
    call(bad,'CANONICAL_PREFIX_MISMATCH')
    bad=copy.deepcopy(replay);bad['projectCommands'][0]['values']['wall_loops']=9007199254740992
    call(bad,'TOOL_CANONICAL_NUMBER_RANGE')
    def generic_numbers(value):
        if isinstance(value,bool):return value
        if isinstance(value,int):return float(value)
        if isinstance(value,float) and value.is_integer():return int(value)
        if isinstance(value,list):return [generic_numbers(x) for x in value]
        if isinstance(value,dict):return {k:generic_numbers(v) for k,v in value.items()}
        return value
    transported=copy.deepcopy(replay)
    transported['projectCommands']=generic_numbers(transported['projectCommands'])
    transported['entityAliasTableV1']=generic_numbers(transported['entityAliasTableV1'])
    fresh = call(transported)
    assert fresh['authority']['commandPrefixHash']==prepared['authority']['commandPrefixHash']
    assert fresh['project']['sceneSha256'] == prepared['project']['sceneSha256']
    assert fresh['project']['canonicalFaceMapping']['sha256'] == prepared['project']['canonicalFaceMapping']['sha256']
    fresh_ctx, fresh_query, _ = context(fresh,bind(fresh))
    assert fresh_ctx['targets'][0]['transformMatrix'] == after
    stale=dict(request('old-session-context',command),**bind(fresh),expectedRevision=2,expectedGeometryRevision=2)
    call(stale,'NATIVE_TOOL_CONTEXT_MISMATCH')
    call(dict(bind(fresh),operation='closeProjectSession'))
    # Native integrity validates its fixed matrix tolerance; authorization remains the caller's receipt.
    def semantic(value):
        if isinstance(value,bool):return value
        if isinstance(value,float) and value.is_integer():return int(value)
        if isinstance(value,list):return [semantic(x) for x in value]
        if isinstance(value,dict):return {k:semantic(v) for k,v in value.items()}
        return value
    for offset,accepted in [(1e-10,True),(2e-9,False)]:
        boundary=copy.deepcopy(replay);boundary.pop('commandPrefixHash')
        payload=boundary['projectCommands'][-1];payload['beforeMatrix16'][12]+=offset;payload.pop('canonicalCommandHash')
        payload['canonicalCommandHash']=hashlib.sha256(json.dumps(semantic(payload),sort_keys=True,separators=(',',':')).encode()).hexdigest()
        if accepted:
            tolerated=call(boundary);call(dict(bind(tolerated),operation='closeProjectSession'))
        else:call(boundary,'CANONICAL_BASE_MATRIX_MISMATCH')
    # Undo/redo select a complete existing journal prefix; never reapply a raw delta.
    undone = call(dict(initial,revision=3,geometryRevision=3))
    undo_ctx, _, _ = context(undone,bind(undone))
    assert undo_ctx['targets'][0]['transformMatrix'] == before
    assert undone['project']['entityMapVersion'] != opened['project']['entityMapVersion']
    call(dict(bind(undone),operation='closeProjectSession'))
    redone = call(dict(replay,revision=4,geometryRevision=4))
    redo_ctx, _, _ = context(redone,bind(redone))
    assert redo_ctx['targets'][0]['transformMatrix'] == after
    b4=bind(redone)
    mirror=copy.deepcopy(command)
    mirror.update(nativeContextId=redo_ctx['nativeContextId'],nativeContextHash=redo_ctx['nativeContextHash'],sourceIdentity=redo_ctx['sourceIdentity'],pivotWorld=redo_ctx['pivotWorld'])
    mirror['deltaMatrix16']=[-2,0,0,0,0,3,0,0,0,0,0.5,0,0.123456789012345,-0.0,0,1]
    req=dict(b4,operation='prepareProjectTransaction',requestId='mirror',originBodyHash='b'*64,expectedRevision=4,expectedGeometryRevision=4,commands=[mirror])
    reflected=call(req)
    m=reflected['normalizedCommands'][-1]['absoluteAfterMatrix16']
    assert m[0]==-2 and m[5]==3 and m[10]==0.5 and abs(m[12]-(-2*after[12]+0.123456789012345))<1e-12
    assert call(dict(b4,operation='getProjectSnapshot'))==redone
    def world_vertices(project):
        data=Path(project['scenePath']).read_bytes()
        # ORCASC01 header and payload layout from the production writer.
        assert data[:8]==b'ORCASC01'
        count=struct.unpack_from('<I',data,8)[0]
        return [struct.unpack_from('<3f',data,32+i*12) for i in range(count)]
    old_vertices=world_vertices(redone['project']);new_vertices=world_vertices(reflected['project'])
    assert len(old_vertices)==len(new_vertices)>0
    for old,new in zip(old_vertices,new_vertices):
        expected=(-2*old[0]+0.123456789012345,3*old[1],0.5*old[2])
        assert max(abs(x-y) for x,y in zip(expected,new))<4e-6
    call(dict(b4,operation='discardProjectTransaction',requestId='mirror',candidateId=reflected['candidateId'],requestHash=reflected['requestHash']))
    assert redone['project']['entityMapVersion'] != fresh['project']['entityMapVersion']
    call(dict(b4,operation='closeProjectSession'))
    # Each supported ordinary prefix is exercised with a native descriptor.
    catalog=call(dict(operation='presets',parameterScope='all'))
    variants=[dict(type='applyPreset',kind='device',presetId=catalog['devices'][1]['id']),
              dict(type='assignMaterial',filamentIndex=0),dict(type='material',filamentIndex=0),
              dict(type='selectPlate',plateId='1'),dict(type='updatePlate',plateId='1',name='Renamed')]
    for index,extra in enumerate(variants):
        ordinary=call(dict(initial,projectCommands=initial['projectCommands']+[extra]))
        ordinary_context,_,_=context(ordinary,bind(ordinary))
        assert ordinary_context['entityAliasTableV1']['instanceId']==selected['instanceId']
        call(dict(bind(ordinary),operation='closeProjectSession'))
    unsupported=call(dict(initial,projectCommands=initial['projectCommands']+[dict(type='selectPlate',plateId='1'),dict(type='arrange')]))
    assert unsupported['project']['instanceToolAvailability']==dict(supported=False,reason='ENTITY_ALIAS_UNPROVABLE')
    call(dict(bind(unsupported),operation='getProjectToolContext',selection=query['selection'],callerBinding=query['callerBinding']),'ENTITY_ALIAS_UNPROVABLE')
    (out/'summary.json').write_text(json.dumps(dict(passed=True,calls=len(calls),sdkSha256=sha(a.dll),
      sourceSha256=sha(source),scope='limited Host single-STL canonical matrix; Android/App not run'),indent=2))
finally:
    api.orca_mobile_slicing_destroy(handle)
