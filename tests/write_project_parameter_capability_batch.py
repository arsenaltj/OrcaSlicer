"""Fixed, small Host parameter preflight through the existing public session gate."""
import argparse
import hashlib
import json
from pathlib import Path

RECIPES = (
    ('layer_height', 0.2, 0.28, '0.28', None),
    ('seam_position', 'aligned', 'random', 'random', None),
    ('machine_start_gcode', ';BASE', ';PARAMETER_印', ';PARAMETER_印', None),
    ('filament_type', ['PLA'], ['PETG'], 'PETG', None),
    ('post_process', [], [], '', 'ANDROID_EXTERNAL_PROCESSING_UNAVAILABLE'),
    ('start_end_points', None, '30x-3,54x245', None, 'PARAMETER_READ_ONLY'),
)


# Frozen SE recipes d156b090b1d6769c296c4c26b6aba033697531c594fa080955629bc6c48b0c6c.
B_RECIPES = [{'key': 'enable_support',
  'baselineJson': False,
  'observedB0': '0',
  'V1': True,
  'expectedNative': '1',
  'negativeCases': [{'id': 'null-json',
                     'patch': {'enable_support': None},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'configuration override must be a scalar or array',
                     'phase': 'native_value before typed parse/policy'},
                    {'id': 'unsupported-scope',
                     'command': {'type': 'setParameters',
                                 'scope': 'scope-not-supported',
                                 'values': {'enable_support': True}},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'PARAMETER_SCOPE_INVALID:enable_support',
                     'phase': 'validate_parameter_patch after parse, before candidate publication'},
                    {'id': 'typed-edge',
                     'patch': {'enable_support': '2'},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'enable_support',
                     'phase': 'native-deserialize'}]},
 {'key': 'sparse_infill_density',
  'baselineJson': '20%',
  'observedB0': '20%',
  'V1': '35%',
  'expectedNative': '35%',
  'negativeCases': [{'id': 'null-json',
                     'patch': {'sparse_infill_density': None},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'configuration override must be a scalar or array',
                     'phase': 'native_value before typed parse/policy'},
                    {'id': 'unsupported-scope',
                     'command': {'type': 'setParameters',
                                 'scope': 'scope-not-supported',
                                 'values': {'sparse_infill_density': '35%'}},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'PARAMETER_SCOPE_INVALID:sparse_infill_density',
                     'phase': 'validate_parameter_patch after parse, before candidate publication'},
                    {'id': 'typed-edge',
                     'patch': {'sparse_infill_density': '101%'},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'PARAMETER_RANGE_INVALID:sparse_infill_density',
                     'phase': 'parameter-range'}]},
 {'key': 'wall_loops',
  'baselineJson': 2,
  'observedB0': '2',
  'V1': 3,
  'expectedNative': '3',
  'negativeCases': [{'id': 'null-json',
                     'patch': {'wall_loops': None},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'configuration override must be a scalar or array',
                     'phase': 'native_value before typed parse/policy'},
                    {'id': 'unsupported-scope',
                     'command': {'type': 'setParameters',
                                 'scope': 'scope-not-supported',
                                 'values': {'wall_loops': 3}},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'PARAMETER_SCOPE_INVALID:wall_loops',
                     'phase': 'validate_parameter_patch after parse, before candidate publication'},
                    {'id': 'typed-edge',
                     'patch': {'wall_loops': 1001},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'PARAMETER_RANGE_INVALID:wall_loops',
                     'phase': 'parameter-range'}]},
 {'key': 'nozzle_temperature',
  'baselineJson': [220],
  'observedB0': '220',
  'V1': [215],
  'expectedNative': '215',
  'negativeCases': [{'id': 'null-json',
                     'patch': {'nozzle_temperature': None},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'configuration override must be a scalar or array',
                     'phase': 'native_value before typed parse/policy'},
                    {'id': 'unsupported-scope',
                     'command': {'type': 'setParameters',
                                 'scope': 'scope-not-supported',
                                 'values': {'nozzle_temperature': [215]}},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'PARAMETER_SCOPE_INVALID:nozzle_temperature',
                     'phase': 'validate_parameter_patch after parse, before candidate publication'},
                    {'id': 'typed-edge',
                     'patch': {'nozzle_temperature': [1501]},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'PARAMETER_RANGE_INVALID:nozzle_temperature',
                     'phase': 'parameter-vector-range'}]},
 {'key': 'retraction_length',
  'baselineJson': [0.8],
  'observedB0': '0.8',
  'V1': [1.2],
  'expectedNative': '1.2',
  'negativeCases': [{'id': 'null-json',
                     'patch': {'retraction_length': None},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'configuration override must be a scalar or array',
                     'phase': 'native_value before typed parse/policy'},
                    {'id': 'unsupported-scope',
                     'command': {'type': 'setParameters',
                                 'scope': 'scope-not-supported',
                                 'values': {'retraction_length': [1.2]}},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'PARAMETER_SCOPE_INVALID:retraction_length',
                     'phase': 'validate_parameter_patch after parse, before candidate publication'},
                    {'id': 'typed-edge',
                     'patch': {'retraction_length': 'nil'},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'Deserializing nil into a non-nullable object',
                     'phase': 'native-deserialize-nullability'}]},
 {'key': 'line_width',
  'baselineJson': '0',
  'observedB0': '0',
  'V1': '120%',
  'expectedNative': '120%',
  'negativeCases': [{'id': 'null-json',
                     'patch': {'line_width': None},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'configuration override must be a scalar or array',
                     'phase': 'native_value before typed parse/policy'},
                    {'id': 'unsupported-scope',
                     'command': {'type': 'setParameters',
                                 'scope': 'scope-not-supported',
                                 'values': {'line_width': '120%'}},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'PARAMETER_SCOPE_INVALID:line_width',
                     'phase': 'validate_parameter_patch after parse, before candidate publication'},
                    {'id': 'typed-edge',
                     'patch': {'line_width': '1001%'},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'PARAMETER_RANGE_INVALID:line_width',
                     'phase': 'parameter-range'}]},
 {'key': 'bridge_speed',
  'baselineJson': [25],
  'observedB0': '25',
  'V1': [30],
  'expectedNative': '30',
  'negativeCases': [{'id': 'null-json',
                     'patch': {'bridge_speed': None},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'configuration override must be a scalar or array',
                     'phase': 'native_value before typed parse/policy'},
                    {'id': 'unsupported-scope',
                     'command': {'type': 'setParameters',
                                 'scope': 'scope-not-supported',
                                 'values': {'bridge_speed': [30]}},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'PARAMETER_SCOPE_INVALID:bridge_speed',
                     'phase': 'validate_parameter_patch after parse, before candidate publication'},
                    {'id': 'typed-edge',
                     'patch': {'bridge_speed': [0]},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'PARAMETER_RANGE_INVALID:bridge_speed',
                     'phase': 'parameter-nullable-numeric-range'}]},
 {'key': 'bed_mesh_probe_distance',
  'baselineJson': '50,50',
  'observedB0': '50,50',
  'V1': '45,55',
  'expectedNative': '45,55',
  'negativeCases': [{'id': 'null-json',
                     'patch': {'bed_mesh_probe_distance': None},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'configuration override must be a scalar or array',
                     'phase': 'native_value before typed parse/policy'},
                    {'id': 'unsupported-scope',
                     'command': {'type': 'setParameters',
                                 'scope': 'scope-not-supported',
                                 'values': {'bed_mesh_probe_distance': '45,55'}},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'PARAMETER_SCOPE_INVALID:bed_mesh_probe_distance',
                     'phase': 'validate_parameter_patch after parse, before candidate publication'},
                    {'id': 'typed-edge',
                     'patch': {'bed_mesh_probe_distance': '45'},
                     'expectedCode': 'SLICING_FAILED',
                     'expectedMessageContains': 'bed_mesh_probe_distance',
                     'phase': 'native-point-deserialize'}]}]

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def ref(value):
    return {'$ref': value}


def scenario(source, ordinal, suite="a"):
    """Every case has a fresh session and full input history; no native undo store."""
    recipe = B_RECIPES[ordinal] if suite == "b" else None
    key, baseline, value, expected, rejection = (
        (recipe["key"], recipe["baselineJson"], recipe["V1"], recipe["expectedNative"], None)
        if recipe else RECIPES[ordinal])
    opened = dict(operation='openProjectSession', schemaVersion=2,
                  workspaceId=f'parameter-{suite}-{ordinal}', projectId=f'parameter-{suite}-{ordinal}',
                  inputPath=str(source.resolve()), inputSha256=sha(source),
                  revision=1, geometryRevision=1, activationGeneration=1,
                  config={} if baseline is None else {key: baseline},
                  projectCommands=[], dependencyRefs=[])
    binding = {k: ref('0/result/authority/' + k) for k in
               ('sessionId', 'workspaceId', 'projectId', 'inputSha256', 'activationGeneration')}
    requests, indices = [], {}

    def add(label, request, error=None, context=None):
        indices[label] = len(requests)
        item = dict(request=request)
        if error:
            item['expectError'] = error
        if context:
            item['context'] = context
        requests.append(item)
        return len(requests) - 1

    def prep(request_id, revision=1, geometry=1, **patch):
        return dict(binding, operation='prepareProjectTransaction', requestId=request_id,
                    expectedRevision=revision, expectedGeometryRevision=geometry, **patch)

    def adopt(label, candidate, request_id, revision, geometry):
        add(label, dict(binding, operation='adoptProjectRevision', requestId=request_id,
                       expectedRevision=revision, expectedGeometryRevision=geometry,
                       candidateId=ref(f'{candidate}/result/candidateId'),
                       requestHash=ref(f'{candidate}/result/requestHash'),
                       committedAuthority=ref(f'{candidate}/result/authority')))

    get = dict(binding, operation='getProjectSnapshot')
    add('baseline', opened)
    if rejection:
        bad = ['no-external-process'] if key == 'post_process' else value
        add('rejected', prep('reject', config={key: bad}), rejection)
        add('afterRejected', get)
        if key == 'post_process':
            c = add('clearNoop', prep('clear-noop', config={key: []}))
            add('discardClear', dict(binding, operation='discardProjectTransaction', requestId='clear-noop',
                                    candidateId=ref(f'{c}/result/candidateId'), requestHash=ref(f'{c}/result/requestHash')))
            add('afterDiscard', get)
    else:
        if recipe:
            for number, negative in enumerate(recipe['negativeCases']):
                patch = ({'config': negative['patch']} if 'patch' in negative
                         else {'commands': [negative['command']]})
                index = add('bad' + str(number), prep('bad-' + str(number), **patch),
                            negative['expectedMessageContains'])
                requests[index]['expectedCode'] = negative['expectedCode']
                add('afterBad' + str(number), get)
        request = prep('edit', config={key: value})
        c = add('candidate', request)
        add('sameBody', request)
        add('differentBody', dict(request, config={key: baseline}), 'REQUEST_ID_CONFLICT')
        add('beforeDiscard', get)
        add('discard', dict(binding, operation='discardProjectTransaction', requestId='edit',
                            candidateId=ref(f'{c}/result/candidateId'), requestHash=ref(f'{c}/result/requestHash')))
        add('afterDiscard', get)
        c = add('committing', prep('commit', config={key: value}))
        adopt('adopt', c, 'commit', 1, 1)
        add('afterAdopt', get)
        u = add('restore', prep('restore', 2, 1, restoreRequest=opened))
        adopt('adoptRestore', u, 'restore', 2, 1)
        add('afterRestore', get)
        r = add('redo', prep('redo', 3, 2, restoreRequest=ref(f'{c}/result/normalizedRequest')))
        adopt('adoptRedo', r, 'redo', 3, 2)
        add('afterRedo', get)
        add('coldReopen', ref(f'{r}/result/normalizedRequest'), context='cold')
        add('closeCold', dict(operation='closeProjectSession', **{
            k: ref(f'{indices["coldReopen"]}/result/authority/{k}') for k in binding}), context='cold')
    add('close', dict(binding, operation='closeProjectSession'))
    case = dict(caseId=f'{suite}-{ordinal}-{key}', key=key, scope='project',
                submittedValue=value, expectedSerialized=expected,
                expectedRejection=rejection, indices=indices, requests=requests)
    if recipe:
        case.update(baselineExpected=recipe['observedB0'], negativeReadbacks=['afterBad0', 'afterBad1', 'afterBad2'],
                    negativeCases=recipe['negativeCases'], contextExpected={'nozzle_diameter': '0.4'})
    return case


def generate(source, suite='a'):
    if suite not in ('a', 'b'):
        raise ValueError('FIXED_SUITE_REQUIRED')
    if suite == 'b' and sha(source) != 'eb07cc088b42a704b63a38105f26fd5f806c2d391d3693f1587f4a136d20c763':
        raise ValueError('FIXED_PUBLIC_CUBE_REQUIRED')
    cases = [scenario(Path(source), i, suite) for i in range(len(B_RECIPES) if suite == 'b' else len(RECIPES))]
    limit, count, calls = (224, 8, 200) if suite == 'b' else (128, 6, 87)
    if not (len(cases) == count and sum(len(c['requests']) for c in cases) == calls <= limit):
        raise ValueError('FIXED_SUITE_CALL_BUDGET_MISMATCH')
    return dict(schemaVersion=1, suite='parameter-host-' + suite, fixtureSha256=sha(source),
                cases=cases, totalExecuteCalls=sum(len(c['requests']) for c in cases),
                unexecutedLayers=['complete3mf', 'manufacturing', 'Android', 'AppUI'])


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--suite', choices=('a', 'b'), default='a')
    p.add_argument('--input', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    a = p.parse_args()
    with a.output.open('x', encoding='utf-8') as f:
        json.dump(generate(a.input, a.suite), f, ensure_ascii=False, indent=2)


if __name__ == '__main__':
    main()
