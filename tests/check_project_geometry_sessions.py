"""Exercise geometry replay inside caller-owned Project transaction sessions."""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--build', type=Path, required=True)
    p.add_argument('--cube', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    args = p.parse_args()
    build, source, out = (x.resolve() for x in (args.build, args.cube, args.output))
    out.mkdir(parents=True, exist_ok=False)
    directories = [os.add_dll_directory(str(x)) for x in {v.parent for v in build.rglob('*.dll')}]
    api = ctypes.CDLL(str(build / 'Release/orca_mobile_slicing_sdk_c.dll'))
    api.orca_mobile_slicing_create.argtypes = [ctypes.c_char_p]
    api.orca_mobile_slicing_create.restype = ctypes.c_void_p
    api.orca_mobile_slicing_execute.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)]
    api.orca_mobile_slicing_free_string.argtypes = [ctypes.c_void_p]
    api.orca_mobile_slicing_destroy.argtypes = [ctypes.c_void_p]
    handle = api.orca_mobile_slicing_create(str(out / 'workspace').encode())
    digest = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
    original = digest(source)
    calls = []

    def call(request, error=None):
        raw = ctypes.c_void_p()
        code = api.orca_mobile_slicing_execute(handle, json.dumps(request).encode(), None, None, ctypes.byref(raw))
        try:
            body = json.loads(ctypes.string_at(raw))
        finally:
            api.orca_mobile_slicing_free_string(raw)
        calls.append(dict(request=request, response=body, code=code))
        (out / 'calls.json').write_text(json.dumps(calls, indent=2), encoding='utf-8')
        if error:
            assert code != 0 and error in body['error']['message'], body
            return body
        assert code == 0, body
        return body['result']

    initial = dict(operation='openProjectSession', workspaceId='geometry-workspace', projectId='geometry-project',
                   inputPath=str(source), inputSha256=original, revision=1, geometryRevision=1,
                   activationGeneration=1, projectCommands=[], config={}, dependencyRefs=[])
    try:
        caps = call(dict(operation='capabilities'))
        assert {'repair', 'cut', 'base', 'split', 'support'} <= set(caps['projectGeometryTools'])
        opened = call(initial)
        binding = {k: opened['authority'][k] for k in ('sessionId', 'workspaceId', 'projectId', 'inputSha256', 'activationGeneration')}

        def prepare(name, command, error=None):
            return call(dict(binding, operation='prepareProjectTransaction', requestId=name,
                             expectedRevision=1, expectedGeometryRevision=1,
                             commands=[dict(type='geometryTool', objectIndex=0, instanceIndex=0, volumeIndex=0, **command)]), error)

        def discard(name, candidate):
            call(dict(binding, operation='discardProjectTransaction', requestId=name,
                      candidateId=candidate['candidateId'], requestHash=candidate['requestHash']))

        cut = dict(tool='cut', normal=[0, 0, 1], offsetMm=10, units='mm', coordinateSpace='volume-local', acceptTopologyChange=True)
        candidate = prepare('cut', cut)
        assert len(candidate['project']['objects'][0]['parts']) == 2
        assert candidate['requiresCallerCommit'] is True
        assert candidate['authority']['revision'] == 2 and candidate['authority']['geometryRevision'] == 2
        assert call(dict(binding, operation='getProjectSnapshot')) == opened
        assert prepare('cut', cut) == candidate
        prepare('cut', dict(cut, offsetMm=9), 'REQUEST_ID_CONFLICT')
        for ref in candidate['artifacts']:
            assert digest(Path(ref['path'])) == ref['sha256']
        discard('cut', candidate)
        prepare('missing-consent', dict(cut, acceptTopologyChange=False), 'TOPOLOGY_CHANGE_CONFIRMATION_REQUIRED')
        prepare('bad-selection', dict(tool='support', supportScope='invalid'), 'INVALID_SUPPORT_SCOPE')
        prepare('connected-split', dict(tool='split', acceptTopologyChange=True), 'MESH_ALREADY_CONNECTED')
        for name, command in [('repair', dict(tool='repair', acceptTopologyChange=True)),
                              ('base', dict(tool='base', totalHeightMm=30, baseHeightMm=3)),
                              ('support', dict(tool='support', supportScope='object'))]:
            value = prepare(name, command)
            if name == 'base':
                assert len(value['project']['objects'][0]['parts']) >= 2
            if name == 'support':
                assert value['project']['geometryToolReport']['supportConfig']['enable_support'] == '1'
            discard(name, value)
        value = prepare('adopt-cut', cut)
        adopted = call(dict(binding, operation='adoptProjectRevision', requestId='adopt-cut', expectedRevision=1,
                            expectedGeometryRevision=1, candidateId=value['candidateId'], requestHash=value['requestHash'],
                            committedAuthority=value['authority']))
        assert len(adopted['project']['objects'][0]['parts']) == 2
        call(dict(binding, operation='closeProjectSession'))
        reopened = call(value['normalizedRequest'])
        assert len(reopened['project']['objects'][0]['parts']) == 2
        assert reopened['authority']['revision'] == 2
        rb = {k: reopened['authority'][k] for k in binding}
        for name, restore, revision, parts in [('undo', initial, 2, 1), ('redo', value['normalizedRequest'], 3, 2)]:
            restored = call(dict(rb, operation='prepareProjectTransaction', requestId=name,
                                 expectedRevision=revision, expectedGeometryRevision=revision, restoreRequest=restore))
            assert len(restored['project']['objects'][0]['parts']) == parts
            call(dict(rb, operation='adoptProjectRevision', requestId=name, expectedRevision=revision,
                      expectedGeometryRevision=revision, candidateId=restored['candidateId'],
                      requestHash=restored['requestHash'], committedAuthority=restored['authority']))
        call(dict(rb, operation='closeProjectSession'))
        vertices, faces = [], []
        for line in source.read_text().splitlines():
            if line.startswith('v '):
                vertices.append([float(v) for v in line.split()[1:4]])
            if line.startswith('f '):
                faces.append([int(v.split('/')[0]) for v in line.split()[1:4]])
        for name, points, triangles, command in [
            ('split', vertices + [[v[0] + 40, v[1], v[2]] for v in vertices],
             faces + [[i + len(vertices) for i in face] for face in faces], dict(tool='split', acceptTopologyChange=True)),
            ('hole', vertices, faces[:-1], dict(tool='repair', acceptTopologyChange=True))]:
            fixture = out / (name + '.obj')
            fixture.write_text(''.join('v ' + ' '.join(map(str, v)) + '\n' for v in points) +
                               ''.join('f ' + ' '.join(map(str, face)) + '\n' for face in triangles))
            fixture_hash = digest(fixture)
            base = dict(initial, projectId=name, inputPath=str(fixture), inputSha256=fixture_hash)
            opened = call(base)
            b = {k: opened['authority'][k] for k in binding}
            prepared = call(dict(b, operation='prepareProjectTransaction', requestId=name,
                                 expectedRevision=1, expectedGeometryRevision=1,
                                 commands=[dict(type='geometryTool', objectIndex=0, instanceIndex=0, volumeIndex=0, **command)]))
            if name == 'split':
                assert len(prepared['project']['objects'][0]['parts']) == 2
            else:
                assert prepared['project']['geometryToolReport']['modified']
            assert call(dict(b, operation='getProjectSnapshot')) == opened
            assert digest(fixture) == fixture_hash
            call(dict(b, operation='closeProjectSession'))
        assert digest(source) == original
        (out / 'summary.json').write_text(json.dumps(dict(passed=True, nativeCalls=len(calls), sourceUnchanged=True), indent=2))
    finally:
        api.orca_mobile_slicing_destroy(handle)


if __name__ == '__main__':
    main()
