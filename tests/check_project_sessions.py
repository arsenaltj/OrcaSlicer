"""Exercise reconstructible native sessions through persistent public C ABI calls."""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--input', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    build, source, output = (p.resolve() for p in (args.build, args.input, args.output))
    output.mkdir(parents=True, exist_ok=False)
    source_sha = hashlib.sha256(source.read_bytes()).hexdigest()
    dependency = output / 'appearance.bin'
    dependency.write_bytes(b'public-appearance-v1')
    dependency_bytes = dependency.read_bytes()
    dependency_ref = dict(path=str(dependency), sha256=hashlib.sha256(dependency_bytes).hexdigest(),
                          sizeBytes=len(dependency_bytes), kind='appearance')
    directories = [os.add_dll_directory(str(p)) for p in {x.parent for x in build.rglob('*.dll')}]
    api = ctypes.CDLL(str(build / 'Release/orca_mobile_slicing_sdk_c.dll'))
    api.orca_mobile_slicing_create.argtypes = [ctypes.c_char_p]
    api.orca_mobile_slicing_create.restype = ctypes.c_void_p
    api.orca_mobile_slicing_execute.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_void_p,
                                               ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)]
    api.orca_mobile_slicing_destroy.argtypes = [ctypes.c_void_p]
    api.orca_mobile_slicing_free_string.argtypes = [ctypes.c_void_p]
    workspace = output / 'workspace'
    handle = api.orca_mobile_slicing_create(str(workspace).encode())
    other = api.orca_mobile_slicing_create(str(workspace).encode())
    calls = []

    def call(body, failure=None, context=None):
        raw = ctypes.c_void_p()
        code = api.orca_mobile_slicing_execute(context or handle, json.dumps(body).encode(), None, None, ctypes.byref(raw))
        try:
            result = json.loads(ctypes.string_at(raw).decode())
        finally:
            api.orca_mobile_slicing_free_string(raw)
        calls.append({'request': body, 'code': code, 'response': result})
        (output / 'calls.json').write_text(json.dumps(calls, indent=2), encoding='utf-8')
        if failure:
            assert code != 0, result
            assert failure in result['error']['message'], result
            return result
        assert code == 0, result
        return result['result']

    initial = dict(operation='openProjectSession', workspaceId='qa-workspace', projectId='session-project',
                   inputPath=str(source), inputSha256=source_sha, revision=7, geometryRevision=3,
                   activationGeneration=4, projectCommands=[], config={}, completeProject=True,
                   dependencyRefs=[dependency_ref])
    try:
        opened = call(initial)
        assert opened['project']['nativePlates'] == []
        assert all(x['plateId'] is None and x['plateAssignment'] == 'unassigned'
                   for x in opened['project']['sceneRanges'])
        a = opened['authority']
        binding = {k: a[k] for k in ('sessionId', 'workspaceId', 'projectId', 'inputSha256', 'activationGeneration')}
        get = dict(binding, operation='getProjectSnapshot')
        assert call(get)['authority']['revision'] == 7
        dependency.write_bytes(b'changed')
        call(get, 'DEPENDENCY_IDENTITY_MISMATCH')
        dependency.write_bytes(dependency_bytes)
        call(dict(get, activationGeneration=5), 'SESSION_IDENTITY_MISMATCH')
        call(get, 'PROJECT_SESSION_NOT_FOUND', context=other)
        unassigned = dict(binding, operation='prepareProjectTransaction', requestId='unassigned-edit',
                          expectedRevision=7, expectedGeometryRevision=3,
                          commands=[{'type': 'duplicate', 'offset': [30, 0, 0]}])
        u = call(unassigned)
        assert u['project']['plateCount'] == 0 and u['project']['nativePlates'] == []
        assert len(u['project']['objects'][0]['instances']) == 2
        assert all(x['plateId'] is None for x in u['project']['sceneRanges'])
        call(dict(binding, operation='discardProjectTransaction', requestId='unassigned-edit',
                  candidateId=u['candidateId'], requestHash=u['requestHash']))
        saved = call(dict(initial, operation='exportProject', projectRevision=7, exportMode='complete',
                          explicitPlateJournal=True, outputDir=str(output / 'unassigned-save')))
        assert saved['plateCount'] == 0
        reopened = call(dict(operation='import', projectId='unassigned-reopen', projectRevision=7,
                             inputPath=saved['artifacts'][0]['path'], completeProject=True, explicitPlateJournal=True,
                             outputDir=str(output / 'unassigned-reopen')))
        assert reopened['project']['nativePlates'] == [] and reopened['project']['plateCount'] == 0
        prepare = dict(binding, operation='prepareProjectTransaction', requestId='edit-1', expectedRevision=7,
                       expectedGeometryRevision=3, commands=[{'type': 'createPlate', 'plateId': '1', 'name': 'Workspace'},
                           {'type': 'assignImportedMembers', 'plateId': '1'}, {'type': 'selectPlate', 'plateId': '1'},
                           {'type': 'arrange'}], config={'layer_height': 0.24})
        candidate = call(prepare)
        assert candidate['authority']['revision'] == 8
        assert candidate['project']['nativePlates'][0]['origin'] == 'workspace-default'
        assert candidate['project']['plateCount'] == 1
        assert all(x['plateId'] == '1' for x in candidate['project']['sceneRanges'])
        assert call(get)['authority']['revision'] == 7
        assert call(prepare) == candidate
        call(dict(prepare, config={'layer_height': 0.3}), 'REQUEST_ID_CONFLICT')
        call(dict(prepare, requestId='stale', expectedRevision=6), 'PROJECT_REVISION_CONFLICT')
        call(dict(prepare, requestId='busy'), 'PROJECT_CANDIDATE_BUSY')
        adopt = dict(binding, operation='adoptProjectRevision', requestId='edit-1', expectedRevision=7,
                     expectedGeometryRevision=3, candidateId=candidate['candidateId'], requestHash=candidate['requestHash'],
                     committedAuthority=candidate['authority'])
        call(dict(adopt, committedAuthority=a), 'COMMITTED_AUTHORITY_MISMATCH')
        assert call(get)['authority']['revision'] == 7
        artifact = Path(candidate['project']['scenePath'])
        original = artifact.read_bytes()
        artifact.write_bytes(original + b'changed')
        call(adopt, 'CANDIDATE_ARTIFACT_IDENTITY_MISMATCH')
        assert call(get)['authority']['revision'] == 7
        artifact.write_bytes(original)
        assert call(adopt)['authority']['revision'] == 8
        assert call(adopt)['authority']['revision'] == 8
        assert len(call(get)['project']['projectCommands']) == 5
        call(dict(binding, operation='closeProjectSession'))
        assert all(Path(ref['path']).is_file() and hashlib.sha256(Path(ref['path']).read_bytes()).hexdigest() == ref['sha256']
                   for ref in candidate['artifacts'])
        call(get, 'PROJECT_SESSION_NOT_FOUND')
        replay = dict(candidate['normalizedRequest'], operation='openProjectSession', revision=8,
                      geometryRevision=4, commandPrefixHash=candidate['authority']['commandPrefixHash'])
        recovered = call(replay, context=other)
        assert recovered['authority']['revision'] == 8
        assert len(recovered['project']['projectCommands']) == 5
        assert recovered['project']['config']['layer_height'] == candidate['project']['config']['layer_height']
        b = recovered['authority']
        bind2 = {k: b[k] for k in binding}
        pending = dict(bind2, operation='prepareProjectTransaction', requestId='cancel-1', expectedRevision=8,
                       expectedGeometryRevision=4, commands=[], config={'layer_height': 0.28})
        c = call(pending, context=other)
        discard = dict(bind2, operation='discardProjectTransaction', requestId='cancel-1',
                       candidateId=c['candidateId'], requestHash=c['requestHash'])
        assert call(discard, context=other)['state'] == 'discarded'
        assert all(Path(ref['path']).is_file() and hashlib.sha256(Path(ref['path']).read_bytes()).hexdigest() == ref['sha256']
                   for ref in c['artifacts'])
        assert call(discard, context=other)['state'] == 'discarded'
        assert call(pending, context=other)['state'] == 'discarded'
        call(dict(discard, operation='adoptProjectRevision', committedAuthority=c['authority'],
                  expectedRevision=8, expectedGeometryRevision=4), 'PROJECT_CANDIDATE_DISCARDED', context=other)
        assert call(dict(bind2, operation='getProjectSnapshot'), context=other)['authority']['revision'] == 8
        limit = call(dict(initial, revision=9223372036854775807))
        limit_binding = {k: limit['authority'][k] for k in binding}
        call(dict(limit_binding, operation='prepareProjectTransaction', requestId='overflow',
                  expectedRevision=9223372036854775807, expectedGeometryRevision=3, config={'layer_height': 0.2}),
             'PROJECT_REVISION_OVERFLOW')
        call(dict(limit_binding, operation='closeProjectSession'))
        assert hashlib.sha256(source.read_bytes()).hexdigest() == source_sha
        print(json.dumps({'passed': True, 'calls': len(calls), 'sourceUnchanged': True}))
    finally:
        api.orca_mobile_slicing_destroy(handle)
        api.orca_mobile_slicing_destroy(other)


if __name__ == '__main__':
    main()
