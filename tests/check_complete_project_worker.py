"""Exercise cancellation and real slicing through the Windows public C ABI.

Use generated public fixtures. No source inputs are modified or uploaded.
"""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import threading
import time


def sha(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--cube', type=Path, required=True)
    parser.add_argument('--torus', type=Path, required=True)
    parser.add_argument('--multiplate', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    build, cube, torus, multiplate, output = (
        p.resolve() for p in (args.build, args.cube, args.torus, args.multiplate, args.output))
    output.mkdir(parents=True, exist_ok=False)
    inputs = {str(p): sha(p) for p in (cube, torus, multiplate)}
    dll_directories = [os.add_dll_directory(p) for p in sorted(
        {str(p.parent) for p in build.rglob('*.dll')})]
    native = ctypes.CDLL(str(build / 'Release/orca_mobile_slicing_sdk_c.dll'))
    native.orca_mobile_slicing_create.argtypes = [ctypes.c_char_p]
    native.orca_mobile_slicing_create.restype = ctypes.c_void_p
    native.orca_mobile_slicing_execute.argtypes = [ctypes.c_void_p, ctypes.c_char_p,
                                                  ctypes.c_void_p, ctypes.c_void_p,
                                                  ctypes.POINTER(ctypes.c_void_p)]
    native.orca_mobile_slicing_cancel.argtypes = [ctypes.c_void_p]
    native.orca_mobile_slicing_destroy.argtypes = [ctypes.c_void_p]
    native.orca_mobile_slicing_free_string.argtypes = [ctypes.c_void_p]
    handle = native.orca_mobile_slicing_create(str(output / 'workspace').encode('utf-8'))
    assert handle
    checks = []

    def execute(label, body):
        request = {'schemaVersion': 2, 'projectId': 'worker-regression',
                   'projectRevision': 1, **body}
        (output / (label + '-request.json')).write_text(json.dumps(request), encoding='utf-8')
        pointer = ctypes.c_void_p()
        started = time.monotonic()
        code = native.orca_mobile_slicing_execute(
            handle, json.dumps(request).encode('utf-8'), None, None, ctypes.byref(pointer))
        try:
            assert pointer.value, (label, code)
            result = json.loads(ctypes.string_at(pointer.value))
        finally:
            if pointer.value:
                native.orca_mobile_slicing_free_string(pointer)
        (output / (label + '-result.json')).write_text(json.dumps(result, indent=2), encoding='utf-8')
        checks.append({'case': label, 'code': code, 'ok': result.get('ok'),
                       'elapsedSeconds': round(time.monotonic() - started, 3)})
        return code, result

    try:
        # First publish a genuine full-size artifact. Cancellation must not
        # replace it, even when the caller repeats the same output identity.
        export_dir = output / 'complete'
        body = {'operation': 'exportProject', 'inputPath': str(torus),
                'completeProject': True, 'exportMode': 'complete', 'outputDir': str(export_dir)}
        code, reply = execute('baseline-export', body)
        assert code == 0 and reply['ok'], reply
        final = Path(reply['result']['artifacts'][0]['path'])
        published_hash = sha(final)
        assert not list(export_dir.glob('*.complete.partial.3mf'))
        outcome = []
        errors = []

        def export_worker():
            try:
                outcome.append(execute('canceled-export', body))
            except BaseException as error:
                errors.append(error)

        worker = threading.Thread(target=export_worker)
        worker.start()
        deadline = time.monotonic() + 120
        observed_partial = None
        while worker.is_alive() and time.monotonic() < deadline:
            candidates = list(export_dir.glob('*.complete.partial.3mf'))
            if candidates:
                observed_partial = candidates[0]
                native.orca_mobile_slicing_cancel(handle)
                break
            time.sleep(0.002)
        worker.join(timeout=120)
        assert not worker.is_alive(), 'Native export did not stop after cancellation'
        assert not errors, errors
        assert observed_partial is not None, 'Cancellation did not reach the real writer stage'
        code, reply = outcome[0]
        assert code == 5 and reply['error']['code'] == 'CANCELED', reply
        assert sha(final) == published_hash, 'Cancellation replaced the published artifact'

        # Reusing that same context must reset cancellation and execute the
        # real Print/GCodeProcessor pipeline, not just an import/export mock.
        code, invalid = execute('reject-empty-imported-printer', {
            'operation': 'slice', 'inputPath': str(multiplate), 'quality': 'standard',
            'completeProject': True, 'selectedPlateId': '2',
            'projectCommands': [{'type': 'arrange'}]})
        assert code != 0 and 'EMPTY_EXTRUDER_VARIANT:' in invalid['error']['message'], invalid
        confirmed_profile = None
        reference_preview = None
        for label, path, selection in [('legacy-cube-slice', cube, {}),
                                       ('selected-plate-slice', multiplate,
                                        {'completeProject': True, 'selectedPlateId': '2'})]:
            # This synthetic writer fixture has no chosen printer typing.
            # Explicitly apply the exact native profile verified by the first
            # slice, rather than silently inventing manufacturing settings.
            if confirmed_profile is not None:
                selection['config'] = confirmed_profile
                selection['executeEffectiveConfig'] = True
            code, reply = execute(label, {'operation': 'slice', 'inputPath': str(path),
                'quality': 'standard', 'projectCommands': [{'type': 'arrange'}],
                'outputDir': str(output / label), **selection})
            assert code == 0 and reply['ok'], reply
            result = reply['result']
            confirmed_profile = result['effectiveConfig']
            gcode = Path(result['gcodePath'])
            preview = Path(result['previewPath'])
            assert result['layerCount'] > 0 and gcode.stat().st_size > 1000
            assert sha(gcode) == result['gcodeSha256']
            assert preview.read_bytes()[:8] == b'ORCAPV01'
            checks[-1].update(layerCount=result['layerCount'], gcodeBytes=gcode.stat().st_size,
                              gcodeSha256=sha(gcode), previewSha256=sha(preview))
            if reference_preview is None:
                reference_preview = sha(preview)
            else:
                # Plate 2 contains one cube. Its arranged toolpath must equal
                # the standalone cube, rather than including plate 1's cubes.
                assert sha(preview) == reference_preview, 'Slicing included unselected plate geometry'
        assert all(sha(Path(p)) == digest for p, digest in inputs.items())
        summary = {'checks': checks, 'sourceUnchanged': True,
                   'cancelObservedNativePartial': str(observed_partial),
                   'publishedArtifactUnchanged': True, 'inputs': inputs}
        (output / 'summary.json').write_text(json.dumps(summary, indent=2), encoding='utf-8')
        print(json.dumps(summary))
    finally:
        native.orca_mobile_slicing_destroy(handle)
        for directory in dll_directories:
            directory.close()


if __name__ == '__main__':
    main()
