"""Validate parameter transactions and real G-code through the public SDK ABI."""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--cube', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    build, source, out = (p.resolve() for p in (args.build, args.cube, args.output))
    out.mkdir(parents=True, exist_ok=False)
    directories = [os.add_dll_directory(str(p)) for p in {f.parent for f in build.rglob('*.dll')}]
    api = ctypes.CDLL(str(build / 'Release/orca_mobile_slicing_sdk_c.dll'))
    api.orca_mobile_slicing_create.argtypes = [ctypes.c_char_p]
    api.orca_mobile_slicing_create.restype = ctypes.c_void_p
    api.orca_mobile_slicing_execute.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_void_p,
                                               ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)]
    api.orca_mobile_slicing_free_string.argtypes = [ctypes.c_void_p]
    api.orca_mobile_slicing_destroy.argtypes = [ctypes.c_void_p]
    handle = api.orca_mobile_slicing_create(str(out / 'workspace').encode())
    calls = []
    source_hash = hashlib.sha256(source.read_bytes()).hexdigest()

    def call(request, failure=None):
        p = ctypes.c_void_p()
        code = api.orca_mobile_slicing_execute(handle, json.dumps(request).encode(), None, None, ctypes.byref(p))
        try:
            reply = json.loads(ctypes.string_at(p))
        finally:
            api.orca_mobile_slicing_free_string(p)
        calls.append({'request': request, 'code': code, 'response': reply})
        (out / 'calls.json').write_text(json.dumps(calls, indent=2), encoding='utf-8')
        if failure is not None:
            assert code != 0, reply
            assert failure in reply['error']['message'], reply
            return reply
        assert code == 0, reply
        return reply['result']

    try:
        base = dict(projectId='params', inputPath=str(source), inputSha256=source_hash)
        opened = call(dict(base, operation='openProjectSession', workspaceId='parameter-test', revision=1,
                          geometryRevision=1, activationGeneration=1, projectCommands=[], config={}))
        binding = {k: opened['authority'][k] for k in
                   ('sessionId', 'workspaceId', 'projectId', 'inputSha256', 'activationGeneration')}

        def prepare(patch, label, failure=None):
            r = dict(binding, operation='prepareProjectTransaction', requestId=label, expectedRevision=1,
                     expectedGeometryRevision=1, config=patch, commands=[{'type': 'createPlate', 'plateId': '1'},
                         {'type': 'assignImportedMembers', 'plateId': '1'}, {'type': 'selectPlate', 'plateId': '1'},
                         {'type': 'arrange'}])
            answer = call(r, failure)
            if failure is None:
                call(dict(binding, operation='discardProjectTransaction', requestId=label,
                          candidateId=answer['candidateId'], requestHash=answer['requestHash']))

        prepare({'layer_height': '-1'}, 'range-string', 'PARAMETER_RANGE_INVALID')
        prepare({'layer_height': 'not-a-number'}, 'invalid-number', '')
        prepare({'post_process': ['echo forbidden']}, 'external', 'ANDROID_EXTERNAL_PROCESSING_UNAVAILABLE')
        prepare({'post_process': []}, 'clear-external')
        prepare({'machine_start_gcode': ';QA_SESSION_NATIVE_START\n'}, 'ordinary-gcode')
        assert call(dict(binding, operation='getProjectSnapshot'))['authority']['revision'] == 1
        request = dict(base, operation='slice', schemaVersion=2, projectRevision=1, quality='standard',
                       projectCommands=[{'type': 'arrange'}], config={'machine_start_gcode': ';QA_SESSION_NATIVE_START\n'},
                       outputDir=str(out / 'valid-gcode'))
        result = call(request)
        assert 'QA_SESSION_NATIVE_START' in Path(result['gcodePath']).read_text(errors='replace')
        valid_files = {str(p): hashlib.sha256(p.read_bytes()).hexdigest()
                       for p in (out / 'valid-gcode').rglob('*') if p.is_file()}
        call(dict(request, config={'machine_start_gcode': 'G1 {1+}'}, outputDir=str(out / 'invalid-gcode')),
             'invalid custom G-code')
        assert not list((out / 'invalid-gcode').glob('*.gcode'))
        assert all(hashlib.sha256(Path(p).read_bytes()).hexdigest() == h for p, h in valid_files.items())
        assert hashlib.sha256(source.read_bytes()).hexdigest() == source_hash
        (out / 'summary.json').write_text(json.dumps({'passed': True, 'calls': len(calls),
                                                     'sourceUnchanged': True, 'publishedUnchanged': True}))
        print(json.dumps({'passed': True, 'calls': len(calls)}))
    finally:
        api.orca_mobile_slicing_destroy(handle)


if __name__ == '__main__':
    main()
