"""Run and strictly check the fixed Host A cases; no SDK loader or test operation."""
import argparse
import copy
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time
import unittest

from write_project_parameter_capability_batch import generate, sha

MANIFEST = '7aea30b917ef20144a3cb9734a6d24ed9f57c95d9f481a4cff01993deb91f6e6'
DLL = '7b4c2f89d9295ea21bbc1d351d772e2e532e4bffc0ae518ad3f6dfd8199e6ad9'
COMMIT = '23e9998513d35e0edb6d2baea1a56ea18483cea2'


def require(condition, code):
    if not condition:
        raise ValueError(code)


def write(path, value):
    with path.open('x', encoding='utf-8') as f:
        json.dump(value, f, ensure_ascii=False, indent=2)


def verify_bundle(bundle):
    require(sha(bundle / 'manifest.json') == MANIFEST, 'PRODUCER_MANIFEST_MISMATCH')
    manifest = json.loads((bundle / 'manifest.json').read_text(encoding='utf-8'))
    identities = {}
    for name, item in manifest['outputs'].items():
        target = (bundle / name).resolve()
        require(target.is_relative_to(bundle.resolve()), 'PRODUCER_PATH_ESCAPE')
        require(sha(target) == item['sha256'], 'PRODUCER_PAYLOAD_MISMATCH:' + name)
        identities[name] = sha(target)
    require(identities['host/orca_mobile_slicing_sdk_c.dll'] == DLL, 'PRODUCER_DLL_MISMATCH')
    require('host/orca_mobile_slicing_session_gate.exe' in identities, 'CONSUMER_MISSING')
    return identities


def resolve(value, calls):
    if isinstance(value, dict):
        if set(value) == {'$ref'}:
            parts = value['$ref'].split('/')
            result = calls[int(parts[0])]['response']
            for part in parts[1:]:
                part = part.replace('~1', '/').replace('~0', '~')
                result = result[int(part)] if isinstance(result, list) else result[part]
            return result
        return {k: resolve(v, calls) for k, v in value.items()}
    if isinstance(value, list):
        return [resolve(v, calls) for v in value]
    return value


def canonical_hash(value):
    return hashlib.sha256(json.dumps(value, sort_keys=True, ensure_ascii=False,
                                    separators=(',', ':'), allow_nan=False).encode('utf-8')).hexdigest()


def validate_lineage(case, calls):
    """Join native publications to the frozen request, not just revision counts.

    Session IDs and artifact paths legitimately change on cold reopen. Object
    projections include parts and instances and remain unchanged in this fixed
    config-only preflight, including the restore candidate and adopted restore.
    """
    opened = case['requests'][case['indices']['baseline']]['request']
    baseline = calls[case['indices']['baseline']]['response']['result']
    immutable = ('workspaceId', 'projectId', 'inputSha256', 'activationGeneration')
    session = baseline['authority']['sessionId']
    require(isinstance(session, str) and bool(session), 'BASELINE_SESSION_MISSING')
    versions = {label: (1, 1) for label in case['indices']}
    for label in ('candidate', 'sameBody', 'committing', 'adopt', 'afterAdopt', 'clearNoop'):
        versions[label] = (2, 1)
    for label in ('restore', 'adoptRestore', 'afterRestore'):
        versions[label] = (3, 2)
    for label in ('redo', 'adoptRedo', 'afterRedo', 'coldReopen'):
        versions[label] = (4, 3)
    for label, index in case['indices'].items():
        call = calls[index]
        if call['code'] != 0:
            continue
        result, request = call['response']['result'], call['request']
        if 'authority' in result:
            authority = result['authority']
            require(all(authority.get(k) == opened[k] for k in immutable), 'AUTHORITY_IDENTITY_MISMATCH:' + label)
            if label == 'coldReopen':
                require(isinstance(authority.get('sessionId'), str) and bool(authority['sessionId']) and
                        authority['sessionId'] != session, 'COLD_SESSION_NOT_NEW')
            else:
                require(authority.get('sessionId') == session, 'SESSION_IDENTITY_MISMATCH:' + label)
            revision, geometry = versions[label]
            require(authority.get('revision') == revision and authority.get('geometryRevision') == geometry,
                    'AUTHORITY_VERSION_MISMATCH:' + label)
        if 'project' in result:
            project = result['project']
            require(project.get('projectId') == opened['projectId'] and
                    project.get('inputSha256') == opened['inputSha256'] and
                    Path(project['inputPath']).resolve() == Path(opened['inputPath']).resolve(),
                    'PROJECT_SOURCE_IDENTITY_MISMATCH:' + label)
            require(project.get('sessionAuthority') == result['authority'], 'PROJECT_AUTHORITY_MISMATCH:' + label)
            require(project.get('projectRevision') == result['authority']['revision'] and
                    project.get('geometryRevision') == result['authority']['geometryRevision'],
                    'PROJECT_VERSION_MISMATCH:' + label)
            require(project.get('objects') == baseline['project']['objects'], 'NON_TARGET_OBJECT_CHANGED:' + label)
            require(canonical_hash(project['projectCommands']) == result['authority']['commandPrefixHash'],
                    'PROJECT_HISTORY_HASH_MISMATCH:' + label)
        if 'normalizedRequest' in result:
            normalized = result['normalizedRequest']
            require(all(normalized.get(k) == opened[k] for k in immutable) and
                    Path(normalized['inputPath']).resolve() == Path(opened['inputPath']).resolve(),
                    'NORMALIZED_SOURCE_IDENTITY_MISMATCH:' + label)
            require(normalized.get('revision') == result['authority']['revision'] and
                    normalized.get('projectRevision') == result['authority']['revision'] and
                    normalized.get('geometryRevision') == result['authority']['geometryRevision'],
                    'NORMALIZED_VERSION_MISMATCH:' + label)
            restore = request.get('restoreRequest')
            commands = (restore or opened)['projectCommands']
            if 'config' in request:
                commands = commands + [dict(type='setParameters', scope='project', values=request['config'])]
            require(normalized.get('projectCommands') == commands and result.get('normalizedCommands') == commands and
                    result['project']['projectCommands'] == commands, 'NORMALIZED_HISTORY_MISMATCH:' + label)
            require(normalized.get('config') == (restore or opened)['config'] and
                    normalized.get('dependencyRefs') == (restore or opened)['dependencyRefs'],
                    'NORMALIZED_BASELINE_MISMATCH:' + label)
            require(normalized.get('commandPrefixHash') == result['authority']['commandPrefixHash'] and
                    result.get('requestId') == request['requestId'] and
                    result.get('requestHash') == canonical_hash(request), 'CANDIDATE_REQUEST_JOIN_MISMATCH:' + label)
        if request['operation'] == 'adoptProjectRevision':
            require(result['authority'] == request['committedAuthority'] and result.get('requestId') == request['requestId'],
                    'ADOPT_CANDIDATE_JOIN_MISMATCH:' + label)
        if request['operation'] == 'closeProjectSession':
            require(result.get('sessionId') == request['sessionId'], 'CLOSE_SESSION_MISMATCH:' + label)


def validate(case, report):
    require(report.get('consumer') == 'public-cabi-session-batch' and report.get('passed') is True,
            'CONSUMER_NOT_PASSED')
    calls = report.get('calls', [])
    require(len(calls) == len(case['requests']), 'INCOMPLETE_CALLS')
    for i, (item, call) in enumerate(zip(case['requests'], calls)):
        require(call['request'] == resolve(item['request'], calls[:i]), 'REQUEST_MISMATCH')
        require(call.get('passed') is True, 'CALL_NOT_PASSED')
        response = call['response']
        require(response.get('sourceCommit') == COMMIT, 'SOURCE_COMMIT_MISMATCH')
        if item.get('expectError'):
            require(call['code'] != 0 and response.get('ok') is False and
                    item['expectError'] in response.get('error', {}).get('message', ''), 'WRONG_REJECTION')
            if 'expectedCode' in item:
                require(response.get('error', {}).get('code') == item['expectedCode'], 'WRONG_REJECTION_CODE')
        else:
            require(call['code'] == 0 and response.get('ok') is True and 'result' in response, 'ABI_NOT_SUCCEEDED')
    at = lambda label: calls[case['indices'][label]]['response']['result']
    baseline = at('baseline')
    validate_lineage(case, calls)
    key = case['key']
    if 'baselineExpected' in case:
        require(baseline['project']['config'].get(key) == case['baselineExpected'], 'BASELINE_NATIVE_MISMATCH')
        require(all(baseline['project']['config'].get(k) == v for k, v in case['contextExpected'].items()),
                'BASELINE_CONTEXT_MISMATCH')
    for label in ('afterRejected', 'beforeDiscard', 'afterDiscard', *case.get('negativeReadbacks', [])):
        if label in case['indices']:
            require(at(label)['project'] == baseline['project'], 'FAILED_OR_DISCARDED_CHANGED_PROJECT')
            require(at(label)['authority'] == baseline['authority'], 'FAILED_OR_DISCARDED_CHANGED_AUTHORITY')
    if case['expectedRejection']:
        if 'clearNoop' in case['indices']:
            require(at('clearNoop')['project']['config'][key] == '', 'CLEAR_NOOP_INVALID')
        return dict(key=key, scope='project', status=('intrinsic_readonly_verified_in_Host' if key == 'start_end_points'
                   else 'restricted_clear_noop_accepted_nonempty_rejected'), complete3mf='not_executed',
                    manufacturing='not_executed', Android='not_executed', AppUI='not_executed')
    initial = baseline['project']['config']
    require(initial[key] != case['expectedSerialized'], 'NO_ACTUAL_CHANGE')
    require(at('sameBody') == at('candidate'), 'REPLAY_CHANGED_CANDIDATE')
    for label in ('candidate', 'committing', 'afterAdopt', 'redo', 'afterRedo', 'coldReopen'):
        project = at(label)['project']
        require(project['config'][key] == case['expectedSerialized'], 'EFFECTIVE_VALUE_MISMATCH:' + label)
        require({k: v for k, v in project['config'].items() if k != key} ==
                {k: v for k, v in initial.items() if k != key}, 'NON_TARGET_CONFIG_CHANGED')
        require(project['objects'] == baseline['project']['objects'], 'NON_TARGET_OBJECT_CHANGED')
    require(at('afterRestore')['project']['config'] == initial, 'RESTORE_CONFIG_MISMATCH')
    for label, revision, geometry in [('afterAdopt', 2, 1), ('afterRestore', 3, 2), ('afterRedo', 4, 3), ('coldReopen', 4, 3)]:
        require(at(label)['authority']['revision'] == revision, 'REVISION_MISMATCH')
        require(at(label)['authority']['geometryRevision'] == geometry, 'GEOMETRY_REVISION_MISMATCH')
    return dict(key=key, scope='project', status='editable_verified_in_Host', restore='passed',
                reopen='passed', complete3mf='not_executed', manufacturing='not_executed', Android='not_executed', AppUI='not_executed')


def run_child(command, cwd, directory, timeout, environment):
    # Regular files have no collector threads/pipes to leave alive. Only this
    # exact Popen child is terminated; the fixed consumer never spawns children.
    with (directory / 'stdout.bin').open('xb') as stdout, (directory / 'stderr.bin').open('xb') as stderr:
        child = subprocess.Popen(command, cwd=cwd, env=environment, stdout=stdout, stderr=stderr)
        try:
            write(directory / 'child.json', dict(pid=child.pid, command=command, timeoutSeconds=timeout))
            return child.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            child.kill()
            child.wait(timeout=10)
            raise ValueError('OWN_CHILD_TIMEOUT')
        finally:
            if child.poll() is None:
                child.kill()
                child.wait(timeout=10)
            write(directory / 'child-end.json', dict(pid=child.pid, exitCode=child.returncode,
                  waitCompleted=child.poll() is not None))


def run(bundle, source, output, suite_name='a'):
    bundle, source, output = (p.resolve() for p in (bundle, source, output))
    output.mkdir(parents=True, exist_ok=False)
    started = time.monotonic()
    summary = dict(passed=False, cases=[], layersNotExecuted=['complete3mf', 'manufacturing', 'Android', 'AppUI'])
    current_case = None
    try:
        before = verify_bundle(bundle)
        suite = generate(source, suite_name)
        summary['cases'] = [dict(caseId=c['caseId'], key=c['key'], scope='project', status='not_executed') for c in suite['cases']]
        summary['suite'] = suite['suite']
        summary['fullMatrix'] = dict(keys=881, declaredKeyScopePairs=1374, preflightCases=len(suite['cases']),
                                     remainingKeyScopePairsNotExecuted=1374-len(suite['cases']))
        write(output / 'suite.json', suite)
        harness = {p.name: sha(p) for p in [Path(__file__), Path(__file__).with_name('write_project_parameter_capability_batch.py')]}
        write(output / 'input-identity.json', dict(bundle=before, fixture=sha(source),
              harness=harness))
        environment = dict(os.environ)
        # Windows resolves the executable's import DLL from its own frozen host
        # directory; PATH contains no development build or unrelated DLL dirs.
        environment['PATH'] = str(bundle / 'host') + os.pathsep + str(Path(os.environ['SystemRoot']) / 'System32')
        for ordinal, case in enumerate(suite['cases']):
            current_case = summary['cases'][ordinal]
            current_case['status'] = 'running'
            remaining = 900 - (time.monotonic() - started)
            require(remaining > 0, 'TOTAL_DEADLINE')
            # The frozen Windows producer uses std::ofstream and traditional
            # MAX_PATH. Keep owned paths short; never alter SDK path handling.
            directory = output / ('c' + str(ordinal))
            directory.mkdir()
            profile = directory / 'w' / 'session-artifacts' / ('0' * 32) / ('0' * 64 + '.source-profile.json.partial')
            write(directory / 'path-budget.json', dict(maxGeneratedProfileCharacters=len(str(profile)), limitExclusive=260,
                                                       caseId=case['caseId']))
            require(len(str(profile)) < 260, 'FIXED_WINDOWS_PROFILE_PATH_TOO_LONG')
            script, result = directory / 'requests.json', directory / 'response.json'
            write(script, dict(requests=case['requests']))
            script_hash = sha(script)
            command = [str(bundle / 'host/orca_mobile_slicing_session_gate.exe'), str(directory / 'w'), str(script), str(result)]
            code = run_child(command, str(bundle / 'host'), directory, min(45, remaining), environment)
            require(code == 0, 'CONSUMER_EXIT:' + str(code))
            require(sha(script) == script_hash, 'REQUEST_FILE_CHANGED')
            checked = validate(case, json.loads(result.read_text(encoding='utf-8')))
            checked.update(requestsSha256=sha(script), responsesSha256=sha(result), calls=len(case['requests']))
            checked['caseId'] = case['caseId']
            summary['cases'][ordinal] = checked
            current_case = None
        require(verify_bundle(bundle) == before and sha(source) == suite['fixtureSha256'], 'INPUT_CHANGED')
        require(all(sha(Path(__file__).parent / name) == digest for name, digest in harness.items()), 'HARNESS_CHANGED')
        require(time.monotonic() - started <= 900, 'TOTAL_DEADLINE')
        summary.update(passed=True, totalExecuteCalls=suite['totalExecuteCalls'], inputsUnchanged=True)
    except Exception as error:
        if current_case is not None:
            current_case.update(status='failed_unverified', error=str(error))
        summary.update(error=str(error), exceptionClass=type(error).__name__)
        raise
    finally:
        summary['seconds'] = time.monotonic() - started
        write(output / 'summary.json', summary)


class CheckerTests(unittest.TestCase):
    def test_wrong_producer_manifest_rejected_before_execution(self):
        with tempfile.TemporaryDirectory() as name:
            directory = Path(name)
            (directory / 'manifest.json').write_text('{}')
            with self.assertRaisesRegex(ValueError, 'PRODUCER_MANIFEST_MISMATCH'):
                verify_bundle(directory)
    def test_incomplete_and_unproved_report_rejected(self):
        for report in [dict(passed=True, calls=[]), dict(consumer='public-cabi-session-batch', passed=True, calls=[])]:
            with self.assertRaises(ValueError):
                validate(dict(requests=[{}]), report)

    def test_wrong_commit_and_request_rejected(self):
        case = dict(requests=[dict(request=dict(operation='getProjectSnapshot'))])
        report = dict(consumer='public-cabi-session-batch', passed=True, calls=[dict(request={}, passed=True, code=0,
                      response=dict(ok=True, sourceCommit=COMMIT, result={}))])
        with self.assertRaisesRegex(ValueError, 'REQUEST_MISMATCH'):
            validate(case, report)
        report['calls'][0]['request'] = case['requests'][0]['request']
        report['calls'][0]['response']['sourceCommit'] = 'wrong'
        with self.assertRaisesRegex(ValueError, 'SOURCE_COMMIT_MISMATCH'):
            validate(case, report)

    def test_timeout_joins_exact_child_and_closes_output_files(self):
        with tempfile.TemporaryDirectory() as name:
            directory = Path(name)
            with self.assertRaisesRegex(ValueError, 'OWN_CHILD_TIMEOUT'):
                run_child([sys.executable, '-c', 'import time; time.sleep(10)'], name, directory, 0.1, os.environ.copy())
            end = json.loads((directory / 'child-end.json').read_text(encoding='utf-8'))
            self.assertTrue(end['waitCompleted'])
            self.assertIsNotNone(end['exitCode'])
            # On Windows rename/removal fails for a still-open regular file.
            for filename in ('stdout.bin', 'stderr.bin'):
                (directory / filename).unlink()


class EvidenceRegressionTests(unittest.TestCase):
    evidence = None

    def test_real_evidence_passes_and_semantic_mutations_are_rejected(self):
        if self.evidence is None:
            self.skipTest('Supply --evidence to exercise actual frozen response regression')
        suite = json.loads((self.evidence / 'suite.json').read_text(encoding='utf-8'))
        for ordinal, case in enumerate(suite['cases']):
            report = json.loads((self.evidence / ('c' + str(ordinal)) / 'response.json').read_text(encoding='utf-8'))
            validate(case, report)
            shortened = copy.deepcopy(report)
            shortened['calls'].pop()
            with self.assertRaisesRegex(ValueError, 'INCOMPLETE_CALLS'):
                validate(case, shortened)
            swapped = copy.deepcopy(report)
            swapped['calls'][0], swapped['calls'][1] = swapped['calls'][1], swapped['calls'][0]
            with self.assertRaises(ValueError):
                validate(case, swapped)
            if case['expectedRejection'] is None:
                stale = copy.deepcopy(report)
                stale['calls'][case['indices']['afterAdopt']]['response']['result']['project']['config'][case['key']] = 'not-the-new-value'
                with self.assertRaisesRegex(ValueError, 'EFFECTIVE_VALUE_MISMATCH'):
                    validate(case, stale)
            if 'baselineExpected' in case:
                changed = copy.deepcopy(report)
                changed['calls'][case['indices']['baseline']]['response']['result']['project']['config'][case['key']] = 'wrong-B0'
                with self.assertRaisesRegex(ValueError, 'BASELINE_NATIVE_MISMATCH'):
                    validate(case, changed)
                for number in range(3):
                    # A rejection of the wrong kind or a successful readback
                    # with changed state must never count as the intended bad case.
                    for field, value in [('code', 'WRONG_CODE'), ('message', 'some unrelated error')]:
                        changed = copy.deepcopy(report)
                        changed['calls'][case['indices']['bad' + str(number)]]['response']['error'][field] = value
                        with self.assertRaises(ValueError):
                            validate(case, changed)
                    changed = copy.deepcopy(report)
                    changed['calls'][case['indices']['afterBad' + str(number)]]['response']['result']['project']['config'][case['key']] = case['expectedSerialized']
                    with self.assertRaisesRegex(ValueError, 'FAILED_OR_DISCARDED_CHANGED_PROJECT'):
                        validate(case, changed)
                typed_wrong = {'sparse_infill_density': '35', 'line_width': '120',
                               'nozzle_temperature': '215,215', 'bridge_speed': 'nil',
                               'bed_mesh_probe_distance': '55,45'}.get(case['key'])
                if typed_wrong is not None:
                    changed = copy.deepcopy(report)
                    changed['calls'][case['indices']['afterAdopt']]['response']['result']['project']['config'][case['key']] = typed_wrong
                    with self.assertRaisesRegex(ValueError, 'EFFECTIVE_VALUE_MISMATCH'):
                        validate(case, changed)

    def test_publication_identity_and_restore_closure_mutations_are_rejected(self):
        if self.evidence is None:
            self.skipTest('Supply --evidence for original reviewer counterexamples')
        suite = json.loads((self.evidence / 'suite.json').read_text(encoding='utf-8'))
        for ordinal, case in enumerate(suite['cases']):
            report = json.loads((self.evidence / ('c' + str(ordinal)) / 'response.json').read_text(encoding='utf-8'))
            # Includes the exact three original mutations, expanded to every
            # successful candidate/adopt/restore/redo/cold publication.
            for label, index in case['indices'].items():
                result = report['calls'][index]['response'].get('result', {})
                mutations = []
                if 'authority' in result:
                    mutations += [('authority', k, 'different-project' if k != 'activationGeneration' else 999)
                                  for k in ('workspaceId', 'projectId', 'inputSha256', 'activationGeneration')]
                if 'project' in result:
                    mutations += [('project', 'inputSha256', '0' * 64), ('project', 'objects', [])]
                if 'normalizedRequest' in result:
                    mutations += [('normalizedRequest', 'inputSha256', '0' * 64),
                                  ('normalizedRequest', 'projectCommands', [{'type': 'foreign'}])]
                for section, field, value in mutations:
                    with self.subTest(key=case['key'], label=label, section=section, field=field):
                        changed = copy.deepcopy(report)
                        changed['calls'][index]['response']['result'][section][field] = value
                        with self.assertRaises((ValueError, KeyError)):
                            validate(case, changed)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--bundle', type=Path)
    p.add_argument('--suite', choices=('a', 'b'), default='a')
    p.add_argument('--input', type=Path)
    p.add_argument('--output', type=Path)
    p.add_argument('--self-test', action='store_true')
    p.add_argument('--evidence', type=Path, help='Prior complete run, used only by checker self-tests')
    a = p.parse_args()
    if a.self_test:
        EvidenceRegressionTests.evidence = a.evidence
        unittest.main(argv=['checker'], exit=True)
    require(all([a.bundle, a.input, a.output]), 'BUNDLE_INPUT_OUTPUT_REQUIRED')
    run(a.bundle, a.input, a.output, a.suite)


if __name__ == '__main__':
    main()
