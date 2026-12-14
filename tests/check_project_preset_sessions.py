"""Native catalog preset transactions, ordered user edits and source script clear."""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import zipfile


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--build', type=Path, required=True)
    p.add_argument('--cube', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    args = p.parse_args()
    build, source, out = (v.resolve() for v in (args.build, args.cube, args.output))
    out.mkdir(parents=True, exist_ok=False)
    directories = [os.add_dll_directory(str(v)) for v in {p.parent for p in build.rglob('*.dll')}]
    api = ctypes.CDLL(str(build / 'Release/orca_mobile_slicing_sdk_c.dll'))
    api.orca_mobile_slicing_create.argtypes = [ctypes.c_char_p]
    api.orca_mobile_slicing_create.restype = ctypes.c_void_p
    api.orca_mobile_slicing_execute.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)]
    api.orca_mobile_slicing_destroy.argtypes = [ctypes.c_void_p]
    api.orca_mobile_slicing_free_string.argtypes = [ctypes.c_void_p]
    handle = api.orca_mobile_slicing_create(str(out / 'workspace').encode())
    calls = []
    sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
    source_sha = sha(source)

    def call(request, failure=None):
        raw = ctypes.c_void_p()
        code = api.orca_mobile_slicing_execute(handle, json.dumps(request).encode(), None, None, ctypes.byref(raw))
        try:
            response = json.loads(ctypes.string_at(raw))
        finally:
            api.orca_mobile_slicing_free_string(raw)
        calls.append(dict(request=request, code=code, response=response))
        (out / 'calls.json').write_text(json.dumps(calls, indent=2), encoding='utf-8')
        if failure:
            assert code != 0 and failure in response['error']['message'], response
            return response
        assert code == 0, response
        return response['result']

    def bind(opened):
        return {k: opened['authority'][k] for k in ('sessionId', 'workspaceId', 'projectId', 'inputSha256', 'activationGeneration')}

    def adopt(binding, candidate, request_id, revision, geometry):
        return call(dict(binding, operation='adoptProjectRevision', requestId=request_id, expectedRevision=revision,
                         expectedGeometryRevision=geometry, candidateId=candidate['candidateId'], requestHash=candidate['requestHash'],
                         committedAuthority=candidate['authority']))

    try:
        catalog = call(dict(operation='presets', parameterScope='all'))
        device, material = catalog['devices'][1]['id'], catalog['materials'][2]['id']
        init = [dict(type='createPlate', plateId='1'), dict(type='assignImportedMembers', plateId='1'),
                dict(type='selectPlate', plateId='1'), dict(type='arrange')]
        base = dict(operation='openProjectSession', workspaceId='preset-workspace', projectId='preset-project',
                    inputPath=str(source), inputSha256=source_sha, revision=1, geometryRevision=1, activationGeneration=1,
                    projectCommands=init, config={}, dependencyRefs=[])
        opened = call(base)
        binding = bind(opened)
        preset = call(dict(binding, operation='prepareProjectTransaction', requestId='presets', expectedRevision=1,
                           expectedGeometryRevision=1, commands=[dict(type='applyPreset', kind='device', presetId=device),
                            dict(type='applyPreset', kind='material', presetId=material), dict(type='applyPreset', kind='process', presetId='fine')]))
        assert preset['project']['devicePresetId'] == device and preset['project']['materialPresetId'] == material
        assert preset['project']['quality'] == 'fine' and preset['project']['processPresetId'] == 'fine'
        assert preset['project']['devicePresetSourceRefs'] and preset['project']['materialPresetSourceRefs']
        assert preset['normalizedRequest']['executeEffectiveConfig'] is True
        adopt(binding, preset, 'presets', 1, 1)
        edited = call(dict(binding, operation='prepareProjectTransaction', requestId='user-edit', expectedRevision=2,
                           expectedGeometryRevision=2, config={'layer_height': 0.18}, commands=[]))
        assert edited['project']['config']['layer_height'] == '0.18'
        assert edited['project']['presetUserDifferences']['process']['layer_height']['current'] == '0.18'
        assert edited['authority']['geometryRevision'] == 2
        assert edited['normalizedCommands'][-1] == dict(type='setParameters', scope='project', values={'layer_height': 0.18})
        adopt(binding, edited, 'user-edit', 2, 2)
        sliced = call(dict(edited['normalizedRequest'], operation='slice', quality='fine', outputDir=str(out / 'preset-slice')))
        assert 'layer_height = 0.18' in Path(sliced['gcodePath']).read_text(errors='replace')
        restored = call(dict(binding, operation='prepareProjectTransaction', requestId='undo-edit', expectedRevision=3,
                             expectedGeometryRevision=2, restoreRequest=preset['normalizedRequest']))
        assert restored['project']['config'] == preset['project']['config']
        assert restored['project']['presetUserDifferences']['process'] == {}
        adopt(binding, restored, 'undo-edit', 3, 2)
        native_source = call(dict(binding, operation='prepareProjectTransaction', requestId='source-profile', expectedRevision=4,
                                 expectedGeometryRevision=3, commands=[dict(type='applyPreset', kind='device', presetId='source/current')]))
        assert native_source['project']['devicePresetId'] == 'source/current'
        assert 'processPresetId' not in native_source['project']
        call(dict(binding, operation='discardProjectTransaction', requestId='source-profile', candidateId=native_source['candidateId'], requestHash=native_source['requestHash']))
        exported = call(dict(restored['normalizedRequest'], operation='exportProject', exportMode='complete', outputDir=str(out / 'script-source-base')))
        scripted = out / 'source-with-script.3mf'
        with zipfile.ZipFile(exported['artifacts'][0]['path']) as src, zipfile.ZipFile(scripted, 'w') as dst:
            for entry in src.infolist():
                data = src.read(entry)
                if entry.filename == 'Metadata/project_settings.config':
                    settings = json.loads(data)
                    settings['post_process'] = ['unavailable_external.py']
                    data = json.dumps(settings).encode()
                dst.writestr(entry, data)
        script_sha = sha(scripted)
        script_base = dict(base, projectId='script-project', inputPath=str(scripted), inputSha256=script_sha,
                           projectCommands=[dict(type='selectPlate', plateId='1')])
        source_project = call(script_base)
        assert any(f['id'] == 'external_processing:post_process' for f in source_project['project']['blockingFeatures'])
        sb = bind(source_project)
        cleared = call(dict(sb, operation='prepareProjectTransaction', requestId='clear-script', expectedRevision=1,
                            expectedGeometryRevision=1, config={'post_process': []}))
        assert cleared['project']['blockingFeatures'] == []
        assert cleared['project']['resolvedSourceFeatures'][0]['resolution'] == 'explicit-clear'
        adopt(sb, cleared, 'clear-script', 1, 1)
        call(dict(cleared['normalizedRequest'], operation='slice', outputDir=str(out / 'cleared-slice')))
        clear_save = call(dict(cleared['normalizedRequest'], operation='exportProject', exportMode='complete', outputDir=str(out / 'cleared-save')))
        clear_reopen = call(dict(operation='import', inputPath=clear_save['artifacts'][0]['path'], completeProject=True,
                                 explicitPlateJournal=True, outputDir=str(out / 'cleared-reopen')))
        assert clear_reopen['project']['blockingFeatures'] == []
        undo_clear = call(dict(sb, operation='prepareProjectTransaction', requestId='undo-clear', expectedRevision=2,
                               expectedGeometryRevision=1, restoreRequest=script_base))
        assert any(f['id'] == 'external_processing:post_process' for f in undo_clear['project']['blockingFeatures'])
        assert sha(source) == source_sha and sha(scripted) == script_sha
        summary = dict(passed=True, calls=len(calls), nativePresets=True, orderedUserDiff=True, exactSlice=True,
                       sourceScriptClearUndoSave=True, sourceUnchanged=True)
        (out / 'summary.json').write_text(json.dumps(summary, indent=2))
        print(json.dumps(summary))
    finally:
        api.orca_mobile_slicing_destroy(handle)


if __name__ == '__main__':
    main()
