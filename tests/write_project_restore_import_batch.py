"""Generate public assets and a portable real import/restore/slice C ABI batch."""
import argparse
import hashlib
import json
from pathlib import Path


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--cube', type=Path, required=True)
    p.add_argument('--assets', type=Path, required=True)
    p.add_argument('--runtime-root', help='Device path to uploaded assets')
    p.add_argument('--output', type=Path, required=True)
    a = p.parse_args()
    a.assets.mkdir(parents=True, exist_ok=False)
    root = a.runtime_root or str(a.assets.resolve())
    mesh = a.assets / 'cube.obj'
    mesh.write_bytes(a.cube.read_bytes())
    sha = hashlib.sha256(mesh.read_bytes()).hexdigest()
    appearance = a.assets / 'appearance.json'
    appearance.write_text(json.dumps(dict(schemaVersion=1, units='mm', upAxis='Z', geometrySha256=sha,
                                         materialIds=[0] * 12)), encoding='utf-8')
    ref = lambda pointer: {'$ref': pointer}
    check = lambda pointer, value: dict(pointer=pointer, equals=value)
    init = [dict(type='createPlate', plateId='1'), dict(type='assignImportedMembers', plateId='1'),
            dict(type='selectPlate', plateId='1'), dict(type='arrange')]
    initial = dict(operation='openProjectSession', workspaceId='portable-import', projectId='portable-project',
                   inputPath=root + '/cube.obj', inputSha256=sha, revision=1, geometryRevision=1,
                   activationGeneration=1, projectCommands=init, config={}, dependencyRefs=[])
    binding = {key: ref('0/result/authority/' + key) for key in
               ('sessionId', 'workspaceId', 'projectId', 'inputSha256', 'activationGeneration')}
    command = dict(type='importPreparedModel', inputPath=root + '/cube.obj', inputSha256=sha, targetPlateId='1',
                   units='mm', upAxis='Z', inputRole='manufacturing-copy', appearancePath=root + '/appearance.json',
                   appearanceSha256=hashlib.sha256(appearance.read_bytes()).hexdigest(),
                   dependencyRefs=[dict(path=root + '/appearance.json', sha256=hashlib.sha256(appearance.read_bytes()).hexdigest(),
                                        sizeBytes=appearance.stat().st_size, kind='appearance')])
    prepare = dict(binding, operation='prepareProjectTransaction', requestId='import', expectedRevision=1,
                   expectedGeometryRevision=1, commands=[command, dict(type='arrange')])

    def adopt(index, request_id, revision):
        return dict(binding, operation='adoptProjectRevision', requestId=request_id, expectedRevision=revision,
                    expectedGeometryRevision=revision, candidateId=ref(f'{index}/result/candidateId'),
                    requestHash=ref(f'{index}/result/requestHash'), committedAuthority=ref(f'{index}/result/authority'))

    manufacturing = dict(initial, completeProject=True, explicitPlateJournal=True, executeEffectiveConfig=True, projectRevision=2,
                         projectCommands=init + [command, dict(type='arrange')])
    batch = [
        dict(request=initial, checks=[check('/result/project/plateCount', 1)]),
        dict(request=dict(prepare, requestId='bad-plate', commands=[dict(command, targetPlateId='999')]), expectError='SELECTED_PLATE_NOT_FOUND'),
        dict(request=dict(prepare, requestId='bad-units', commands=[dict(command, units='inch')]), expectError='PREPARED_MODEL_CONVENTION_REQUIRED'),
        dict(request=prepare, checks=[check('/result/project/importedManufacturingCopies/0/firstObjectIndex', 1)]),
        dict(request=dict(binding, operation='getProjectSnapshot'), checks=[check('/result/authority/revision', 1)]),
        dict(request=adopt(3, 'import', 1)),
        dict(request=dict(manufacturing, operation='exportProject', exportMode='complete', outputDir=root + '/save')),
        dict(request=dict(operation='import', completeProject=True, explicitPlateJournal=True,
                          inputPath=ref('6/result/artifacts/0/path'), projectId='saved-project', projectRevision=2,
                          outputDir=root + '/reopen'), checks=[check('/result/project/objects/1/parts/0/painted', True)]),
        dict(request=dict(binding, operation='prepareProjectTransaction', requestId='undo', expectedRevision=2,
                          expectedGeometryRevision=2, restoreRequest=initial), checks=[check('/result/authority/geometryRevision', 3)]),
        dict(request=adopt(8, 'undo', 2)),
        dict(request=dict(binding, operation='prepareProjectTransaction', requestId='redo', expectedRevision=3,
                          expectedGeometryRevision=3, restoreRequest=ref('3/result/normalizedRequest'))),
        dict(request=adopt(10, 'redo', 3)),
        dict(request=ref('10/result/normalizedRequest'), context='cold', checks=[check('/result/authority/revision', 4),
             check('/result/project/sceneSha256', ref('10/result/project/sceneSha256'))]),
        dict(request=dict(manufacturing, operation='slice', projectRevision=4, geometryRevision=4,
                          quality='standard', outputDir=root + '/slice')),
        dict(request=dict(binding, operation='closeProjectSession')),
        dict(request=dict(binding, operation='getProjectSnapshot'), expectError='PROJECT_SESSION_NOT_FOUND'),
    ]
    a.output.parent.mkdir(parents=True, exist_ok=True)
    a.output.write_text(json.dumps(dict(requests=batch), indent=2), encoding='utf-8')


if __name__ == '__main__':
    main()
