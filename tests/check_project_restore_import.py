"""Real journal import, full-history restore, cold rebuild and 3MF round trip."""
import argparse
import ctypes
import hashlib
import json
import os
import xml.etree.ElementTree as ET
import zipfile
from pathlib import Path


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--build', type=Path, required=True)
    p.add_argument('--cube', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--painted', type=Path, help='Optional public multi-plate painted split fixture')
    a = p.parse_args()
    build, cube, out = (x.resolve() for x in (a.build, a.cube, a.output))
    out.mkdir(parents=True, exist_ok=False)
    directories = [os.add_dll_directory(str(x)) for x in {p.parent for p in build.rglob('*.dll')}]
    api = ctypes.CDLL(str(build / 'Release/orca_mobile_slicing_sdk_c.dll'))
    api.orca_mobile_slicing_create.argtypes = [ctypes.c_char_p]
    api.orca_mobile_slicing_create.restype = ctypes.c_void_p
    api.orca_mobile_slicing_execute.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)]
    api.orca_mobile_slicing_destroy.argtypes = [ctypes.c_void_p]
    api.orca_mobile_slicing_free_string.argtypes = [ctypes.c_void_p]
    handles = [api.orca_mobile_slicing_create(str(out / 'workspace').encode()) for _ in range(2)]
    calls = []
    sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
    source_sha = sha(cube)
    imported = out / 'manufacturing.obj'
    imported.write_bytes(cube.read_bytes())
    appearance = out / 'appearance.json'
    appearance.write_text(json.dumps(dict(schemaVersion=1, units='mm', upAxis='Z', geometrySha256=source_sha,
                                         materialIds=[0] * 12)), encoding='utf-8')
    dep = lambda path, kind: dict(path=str(path), sha256=sha(path), sizeBytes=path.stat().st_size, kind=kind)
    texture = out / 'texture.bin'
    texture.write_bytes(b'public-manufacturing-recipe-source')

    def call(request, failure=None, context=0):
        raw = ctypes.c_void_p()
        code = api.orca_mobile_slicing_execute(handles[context], json.dumps(request).encode(), None, None, ctypes.byref(raw))
        try:
            result = json.loads(ctypes.string_at(raw))
        finally:
            api.orca_mobile_slicing_free_string(raw)
        calls.append(dict(request=request, code=code, response=result))
        (out / 'calls.json').write_text(json.dumps(calls, indent=2), encoding='utf-8')
        if failure:
            assert code != 0 and failure in result['error']['message'], result
            return result
        assert code == 0, result
        return result['result']

    try:
        init_commands = [dict(type='createPlate', plateId='1', name='Workspace'),
                         dict(type='assignImportedMembers', plateId='1'), dict(type='selectPlate', plateId='1'), dict(type='arrange')]
        initial = dict(operation='openProjectSession', schemaVersion=2, workspaceId='restore-workspace', projectId='restore-project',
                       inputPath=str(cube), inputSha256=source_sha, revision=1, geometryRevision=1, activationGeneration=1,
                       projectCommands=init_commands, config={}, dependencyRefs=[])
        opened = call(initial)
        binding = {k: opened['authority'][k] for k in ('sessionId', 'workspaceId', 'projectId', 'inputSha256', 'activationGeneration')}
        base_object = opened['project']['objects'][0]
        command = dict(type='importPreparedModel', inputPath=str(imported), inputSha256=sha(imported), targetPlateId='1',
                       units='mm', upAxis='Z', inputRole='manufacturing-copy', appearancePath=str(appearance),
                       appearanceSha256=sha(appearance), dependencyRefs=[dep(appearance, 'appearance'), dep(texture, 'recipeSource')])
        prepare = dict(binding, operation='prepareProjectTransaction', requestId='adopt-model', expectedRevision=1,
                       expectedGeometryRevision=1, commands=[command, dict(type='arrange')])
        call(dict(prepare, requestId='missing-plate', commands=[dict(command, targetPlateId='999')]), 'SELECTED_PLATE_NOT_FOUND')
        call(dict(prepare, requestId='bad-units', commands=[dict(command, units='inch')]), 'PREPARED_MODEL_CONVENTION_REQUIRED')
        original_texture = texture.read_bytes()
        texture.write_bytes(b'changed')
        call(dict(prepare, requestId='bad-dependency'), 'DEPENDENCY_IDENTITY_MISMATCH')
        texture.write_bytes(original_texture)
        candidate = call(prepare)
        assert len(candidate['project']['objects']) == 2
        assert candidate['project']['objects'][0]['objectId'] == base_object['objectId']
        assert candidate['project']['config'] == opened['project']['config']
        assert candidate['project']['objects'][1]['parts'][0]['painted'] is True
        assert candidate['project']['nativePlates'][0]['members'] == [dict(objectIndex=0, instanceIndex=0), dict(objectIndex=1, instanceIndex=0)]
        assert len(candidate['normalizedRequest']['dependencyRefs']) == 3
        assert len(call(dict(binding, operation='getProjectSnapshot'))['project']['objects']) == 1

        def adopt(c, request_id, revision, geometry):
            return call(dict(binding, operation='adoptProjectRevision', requestId=request_id, expectedRevision=revision,
                             expectedGeometryRevision=geometry, candidateId=c['candidateId'], requestHash=c['requestHash'],
                             committedAuthority=c['authority']))

        adopt(candidate, 'adopt-model', 1, 1)
        native = candidate['normalizedRequest']
        saved = call(dict(native, operation='exportProject', exportMode='complete', outputDir=str(out / 'full-save')))
        reopened = call(dict(operation='import', inputPath=saved['artifacts'][0]['path'], completeProject=True,
                             explicitPlateJournal=True, projectId='saved-project', projectRevision=2, outputDir=str(out / 'full-reopen')))
        assert len(reopened['project']['objects']) == 2 and reopened['project']['objects'][1]['parts'][0]['painted']
        unknown = out / 'unknown-semantics.3mf'
        with zipfile.ZipFile(saved['artifacts'][0]['path']) as src, zipfile.ZipFile(unknown, 'w') as dst:
            for item in src.infolist():
                data = src.read(item)
                if item.filename == 'Metadata/model_settings.config':
                    settings = ET.fromstring(data)
                    member = settings.find('.//model_instance')
                    assert member is not None
                    ET.SubElement(member, 'metadata', key='qa_unknown_import_semantic', value='retain-or-reject')
                    data = ET.tostring(settings)
                dst.writestr(item, data)
        bad_import = dict(command, inputPath=str(unknown), inputSha256=sha(unknown))
        call(dict(binding, operation='prepareProjectTransaction', requestId='unknown-semantics', expectedRevision=2,
                  expectedGeometryRevision=2, commands=[bad_import]), 'UNSUPPORTED_PREPARED_MODEL')
        restore = dict(initial, operation='openProjectSession', explicitPlateJournal=True)
        undo = dict(binding, operation='prepareProjectTransaction', requestId='undo-import', expectedRevision=2,
                    expectedGeometryRevision=2, restoreRequest=restore)
        call(dict(undo, restoreRequest=dict(restore, projectId='foreign')), 'RESTORE_IDENTITY_MISMATCH')
        call(dict(undo, restoreRequest=dict(restore, sessionId='foreign')), 'RESTORE_AUTHORITY_OVERRIDE_FORBIDDEN')
        call(dict(undo, restoreRequest={k: v for k, v in restore.items() if k != 'config'}), 'RESTORE_REQUEST_INCOMPLETE')
        texture.write_bytes(b'current-revision-dependency-lost')
        call(dict(binding, operation='getProjectSnapshot'), 'DEPENDENCY_IDENTITY_MISMATCH')
        undo_candidate = call(undo)
        texture.write_bytes(original_texture)
        assert undo_candidate['authority']['revision'] == 3 and undo_candidate['authority']['geometryRevision'] == 3
        assert len(undo_candidate['project']['objects']) == 1
        assert undo_candidate['project']['config'] == opened['project']['config']
        assert len(call(dict(binding, operation='getProjectSnapshot'))['project']['objects']) == 2
        adopt(undo_candidate, 'undo-import', 2, 2)
        redo = call(dict(binding, operation='prepareProjectTransaction', requestId='redo-import', expectedRevision=3,
                         expectedGeometryRevision=3, restoreRequest=native))
        assert len(redo['project']['objects']) == 2 and redo['authority']['geometryRevision'] == 4
        adopt(redo, 'redo-import', 3, 3)
        cold = call(dict(redo['normalizedRequest'], operation='openProjectSession'), context=1)
        assert cold['authority']['revision'] == 4 and len(cold['project']['objects']) == 2
        assert cold['project']['sceneSha256'] == redo['project']['sceneSha256']
        if a.painted:
            painted_sha = sha(a.painted)
            single = out / 'painted-manufacturing.3mf'
            with zipfile.ZipFile(a.painted) as src, zipfile.ZipFile(single, 'w') as dst:
                for item in src.infolist():
                    data = src.read(item)
                    if item.filename == 'Metadata/model_settings.config':
                        settings = ET.fromstring(data)
                        plates = settings.findall('plate')
                        assert len(plates) > 1
                        for plate in plates[1:]:
                            for member in plate.findall('model_instance'):
                                plates[0].append(member)
                            settings.remove(plate)
                        data = ET.tostring(settings)
                    elif item.filename == 'Metadata/project_settings.config':
                        settings = json.loads(data)
                        settings['filament_colour'] = ['#FF0000', '#0000FF', '#00FF00']
                        data = json.dumps(settings).encode('utf-8')
                    dst.writestr(item, data)
            painted_command = dict(type='importPreparedModel', inputPath=str(single), inputSha256=sha(single),
                                   units='mm', upAxis='Z', inputRole='manufacturing-copy', targetPlateId='1', dependencyRefs=[])
            palette_request = dict(binding, operation='prepareProjectTransaction', requestId='painted-3mf',
                                   expectedRevision=4, expectedGeometryRevision=4,
                                   commands=[painted_command, dict(type='arrange')])
            call(dict(palette_request, requestId='missing-remap'), 'PREPARED_MODEL_MATERIAL_REMAP_REQUIRED')
            painted_command['materialSlotMap'] = [1, 1, 1]
            painted_candidate = call(palette_request)
            assert painted_candidate['project']['triangleCount'] == 78
            assert painted_candidate['project']['canonicalFaceMapping']['complete'] is True
            call(dict(binding, operation='discardProjectTransaction', requestId='painted-3mf',
                      candidateId=painted_candidate['candidateId'], requestHash=painted_candidate['requestHash']))
            assert sha(a.painted) == painted_sha
        result = call(dict(redo['normalizedRequest'], operation='slice', outputDir=str(out / 'real-slice'), quality='standard'))
        assert Path(result['gcodePath']).is_file() and result['layerCount'] > 0
        assert sha(cube) == source_sha and sha(imported) == source_sha
        summary = dict(passed=True, calls=len(calls), objects=2, undoRedoAndColdRebuild=True,
                       fullSaveReopen=True, realSlice=True, sourceUnchanged=True)
        (out / 'summary.json').write_text(json.dumps(summary, indent=2))
        print(json.dumps(summary))
    finally:
        for handle in handles:
            api.orca_mobile_slicing_destroy(handle)


if __name__ == '__main__':
    main()
