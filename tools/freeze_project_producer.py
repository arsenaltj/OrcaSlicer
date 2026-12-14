"""Run the fixed Project Android build with complete input identity capture."""
import argparse
import datetime
import json
from pathlib import Path
import subprocess
from project_build_proof import VERSIONS, layout, input_paths, capture, digest_map, sha

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--root', type=Path, required=True)
p.add_argument('--proof', type=Path, required=True)
p.add_argument('--log', type=Path, required=True)
a = p.parse_args()
if a.proof.exists() or a.log.exists():
    raise ValueError('NEW_PROOF_AND_LOG_REQUIRED')
roots, deps, configs, outputs = layout(a.root)
command = [str(configs[-1]), '--build', str(a.root.resolve() / '.tmp/dev/android'), '--target',
           'orca_mobile_slicing_sdk', 'orca_mobile_slicing_json_gate', 'orca_mobile_slicing_session_gate', '--parallel', '1']
before = capture(input_paths(roots, deps, configs))
state = dict(schemaVersion=3, startedUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
             state='started', command=command, before=before, inputRoots=list(map(str, roots)), buildConfigs=list(map(str, configs)))
a.proof.parent.mkdir(parents=True, exist_ok=True)
a.proof.write_text(json.dumps(state, indent=2))
with a.log.open('x', encoding='utf-8') as log:
    result = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT)
after = capture(input_paths(roots, deps, configs))
changed = [p for p in set(before) | set(after) if before.get(p) != after.get(p)]
state.update(after=after, changedInputs=changed, buildExitCode=result.returncode,
             inputSnapshotSha256=digest_map(before), outputs={str(p): sha(p) for p in outputs},
             finishedUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
             state='passed' if result.returncode == 0 and not changed else 'failed')
state['dependencies'] = []
for name, root in deps.items():
    entries = {str(Path(p).relative_to(root)): h for p, h in before.items() if Path(p).is_relative_to(root)}
    state['dependencies'].append(dict(name=name, version=VERSIONS[name], root=str(root), fileCount=len(entries), treeSha256=digest_map(entries)))
a.proof.write_text(json.dumps(state, indent=2))
print(json.dumps(dict(state=state['state'], inputs=len(before), changed=len(changed), exitCode=result.returncode)))
raise SystemExit(79 if changed else result.returncode)
