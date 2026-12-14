"""Write a portable public-C-ABI session scenario for host or Android gates."""
import argparse
import hashlib
import json
from pathlib import Path


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--input', type=Path, required=True)
    p.add_argument('--runtime-input', help='Override input path on an Android device')
    p.add_argument('--output', type=Path, required=True)
    args = p.parse_args()
    source = args.input.resolve()
    sha = hashlib.sha256(source.read_bytes()).hexdigest()
    path = args.runtime_input or str(source)
    ref = lambda x: {'$ref': x}
    binding = {k: ref('0/result/authority/' + k) for k in
               ('sessionId', 'workspaceId', 'projectId', 'inputSha256', 'activationGeneration')}
    check = lambda pointer, value: {'pointer': pointer, 'equals': value}
    commands = [{'type': 'createPlate', 'plateId': '1', 'name': 'Workspace'},
                {'type': 'assignImportedMembers', 'plateId': '1'}, {'type': 'selectPlate', 'plateId': '1'},
                {'type': 'arrange'}]
    opened = dict(operation='openProjectSession', schemaVersion=2, workspaceId='public-cabi-workspace',
                  projectId='public-cabi-session', inputPath=path, inputSha256=sha, revision=7,
                  geometryRevision=3, activationGeneration=4, config={}, projectCommands=[],
                  dependencyRefs=[dict(path=path, sha256=sha, sizeBytes=source.stat().st_size, kind='meshSource')])
    prepare = dict(binding, operation='prepareProjectTransaction', requestId='initialize-workspace',
                   expectedRevision=7, expectedGeometryRevision=3, commands=commands, config={})
    adopt = dict(binding, operation='adoptProjectRevision', requestId='initialize-workspace',
                 expectedRevision=7, expectedGeometryRevision=3, candidateId=ref('2/result/candidateId'),
                 requestHash=ref('2/result/requestHash'), committedAuthority=ref('2/result/authority'))
    get = dict(binding, operation='getProjectSnapshot')
    batch = [
        dict(request=opened, checks=[check('/result/project/nativePlates', [])]),
        dict(request=get, checks=[check('/result/authority/revision', 7)]),
        dict(request=prepare, checks=[check('/result/authority/revision', 8),
             check('/result/authority/geometryRevision', 4), check('/result/project/nativePlates/0/origin', 'workspace-default')]),
        dict(request=get, checks=[check('/result/authority/revision', 7)]),
        dict(request=prepare, checks=[check('/result/candidateId', ref('2/result/candidateId'))]),
        dict(request=dict(prepare, config={'layer_height': 0.3}), expectError='REQUEST_ID_CONFLICT'),
        dict(request=dict(adopt, committedAuthority=ref('0/result/authority')), expectError='COMMITTED_AUTHORITY_MISMATCH'),
        dict(request=adopt, checks=[check('/result/authority/revision', 8)]),
        dict(request=adopt, checks=[check('/result/authority/revision', 8)]),
        dict(request=get, context='other', expectError='PROJECT_SESSION_NOT_FOUND'),
        dict(request=ref('2/result/normalizedRequest'), context='other', checks=[check('/result/authority/revision', 8),
             check('/result/project/projectCommands', commands)]),
        dict(request=dict(binding, operation='closeProjectSession')),
        dict(request=get, expectError='PROJECT_SESSION_NOT_FOUND'),
    ]
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps({'requests': batch}, indent=2), encoding='utf-8')


if __name__ == '__main__':
    main()
