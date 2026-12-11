"""v1.3 frozen Android plan inspection only; no build/package execution path."""
from pathlib import Path, PurePosixPath
import argparse
import hashlib
import json
import os
import re
import stat
import subprocess
import tempfile
from contextlib import contextmanager
from artifact_owner import memory_policy

SCHEMA = 'orca-android-v13-plan-v1'
STAGE_SOURCES = {
    'model-android': ('src/orca_model_sdk/model_sdk.cpp',),
    'slicing-android': ('src/orca_mobile_slicing_sdk/c_api.cpp',
                        'src/orca_mobile_slicing_sdk/engine.cpp',
                        'src/libslic3r/GCode/GCodeProcessor.cpp'),
}
REQUIRED_SOURCE = {
    'mobile-slicing/CMakeLists.txt', 'src/orca_model_sdk/CMakeLists.txt',
    'src/libslic3r/GCode/GCodeProcessor.cpp', 'src/libslic3r/GCode/GCodeProcessor.hpp',
    'src/orca_mobile_slicing_sdk/c_api.cpp', 'src/orca_mobile_slicing_sdk/engine.cpp',
    'src/orca_model_sdk/model_sdk.cpp',
}
TOOLS = {'cmake', 'ninja', 'clang', 'readelf', 'ndkToolchain', 'ndkProperties'}
DEPS = {'boost', 'cereal', 'eigen', 'libnoise', 'nlopt', 'tbb', 'png', 'zlib', 'cgal', 'expat'}
SCOPE = 'android-arm64-source-plan-only-runtime-unrun'


def need(value, message):
    if not value:
        raise ValueError(message)


def keys(value, expected):
    need(type(value) is dict and set(value) == set(expected), 'Unexpected or missing fields')


def digest(value):
    return hashlib.sha256(value).hexdigest()


def canonical(value):
    return json.dumps(value, sort_keys=True, separators=(',', ':'), allow_nan=False).encode()


def file_pin(path):
    path = Path(path)
    need(path.is_absolute() and path.is_file() and not path.is_symlink(), 'Regular absolute file required')
    sha = hashlib.sha256()
    with path.open('rb') as stream:
        while chunk := stream.read(1024 * 1024):
            sha.update(chunk)
    return dict(path=str(path.resolve()), bytes=path.stat().st_size, sha256=sha.hexdigest())


def checked(pin):
    keys(pin, {'path', 'bytes', 'sha256'})
    need(type(pin['bytes']) is int and pin['bytes'] >= 0 and
         isinstance(pin['sha256'], str) and re.fullmatch('[a-f0-9]{64}', pin['sha256']), 'Invalid pin identity')
    need(file_pin(pin['path']) == pin, 'Pinned file changed')
    return Path(pin['path'])


def safe_relative(name):
    need(isinstance(name, str) and name and '\\' not in name and ':' not in name and
         not PurePosixPath(name).is_absolute() and all(p not in ('', '.', '..') for p in name.split('/')),
         'Unsafe relative path')
    return name


def git(root, *args):
    return subprocess.check_output(['git', '-C', str(root), *args],
        env=dict(os.environ, GIT_NO_LAZY_FETCH='1', GIT_TERMINAL_PROMPT='0'))


def repository(binding):
    keys(binding, {'path', 'commit', 'tree'})
    root = Path(binding['path'])
    need(root.is_absolute() and root.is_dir() and root.resolve() == root, 'Canonical repository required')
    for name in ('commit', 'tree'):
        need(isinstance(binding[name], str) and re.fullmatch('[a-f0-9]{40}', binding[name]), 'Exact Git OID required')
    need(git(root, 'rev-parse', 'HEAD').decode().strip() == binding['commit'] and
         git(root, 'rev-parse', 'HEAD^{tree}').decode().strip() == binding['tree'], 'Source commit/tree differs')
    # ls-files does not invoke user clean filters. The independent tree/index/
    # disk comparison below, not Git status, proves all tracked files unchanged.
    need(not git(root,'ls-files','--others','--exclude-standard','-z'),'Repository must be clean (untracked files)')
    # Status respects assume-unchanged/skip-worktree. Independently compare every
    # disk file to the exact HEAD tree, including the packaging tool repository.
    try:
        source_inventory(root)
    except ValueError as error:
        raise ValueError('Repository must be clean: '+str(error)) from error
    return root


@contextmanager
def blob_reader(root):
    process = subprocess.Popen(['git', '-C', str(root), 'cat-file', '--batch'],
        env=dict(os.environ, GIT_NO_LAZY_FETCH='1', GIT_TERMINAL_PROMPT='0'),
        stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    def read(oid):
        need(re.fullmatch('[0-9a-f]{40}|[0-9a-f]{64}', oid), 'Invalid requested Git blob')
        process.stdin.write((oid+'\n').encode('ascii'));process.stdin.flush()
        header=process.stdout.readline().decode('ascii').split()
        need(len(header)==3 and header[0]==oid and header[1]=='blob' and header[2].isdigit(),
             'Invalid batch blob frame')
        size=int(header[2]);remaining=size;sha=hashlib.sha256();prefix=b''
        git_hash=hashlib.sha1() if len(oid)==40 else hashlib.sha256()
        git_hash.update(b'blob '+str(size).encode('ascii')+b'\0')
        while remaining:
            chunk=process.stdout.read(min(remaining,1024*1024))
            need(chunk,'Truncated batch blob')
            prefix+=chunk[:max(0,1024-len(prefix))];sha.update(chunk);git_hash.update(chunk);remaining-=len(chunk)
        need(process.stdout.read(1)==b'\n','Invalid batch blob delimiter')
        need(git_hash.hexdigest()==oid,'Git blob object hash differs from requested OID')
        need(not prefix.startswith(b'version https://git-lfs.github.com/spec/'),
             'LFS source is not supported by this plan profile')
        return size,sha.hexdigest()
    try:
        yield read
    finally:
        process.stdin.close()
        # Every requested frame is consumed before read returns or rejects a
        # pointer, so closing input lets this read-only Git child exit naturally.
        process.stdout.close()
        error=process.stderr.read();code=process.wait();process.stderr.close()
        need(code==0,'Git batch failed: '+error.decode('utf8',errors='replace'))


def lf_checkout_identity(path):
    """Only CRLF checkout expansion of LF text is tolerated; no clean filters."""
    sha = hashlib.sha256()
    size = 0
    pending = b''
    with path.open('rb') as stream:
        while chunk := stream.read(1024 * 1024):
            chunk = pending + chunk
            pending = b'\r' if chunk.endswith(b'\r') else b''
            if pending:
                chunk = chunk[:-1]
            need(b'\0' not in chunk, 'Binary source bytes differ from Git blob')
            chunk = chunk.replace(b'\r\n', b'\n')
            need(b'\r' not in chunk, 'Unsupported source EOL conversion')
            sha.update(chunk)
            size += len(chunk)
    need(not pending, 'Unsupported source trailing CR')
    return size, sha.hexdigest()


def committed_attributes(root, names):
    """Batch evaluate only HEAD attributes via an isolated index/object reader."""
    common=Path(git(root,'rev-parse','--path-format=absolute','--git-common-dir').decode().strip())
    tree=git(root,'rev-parse','HEAD^{tree}').decode().strip()
    with tempfile.TemporaryDirectory(prefix='v13-committed-attributes-') as directory:
        temp=Path(directory);(temp/'empty-template').mkdir()
        (temp/'empty-config').write_bytes(b'');(temp/'empty-attributes').write_bytes(b'')
        env={k:v for k,v in os.environ.items() if not k.startswith('GIT_')}
        env.update(GIT_CONFIG_NOSYSTEM='1',GIT_ATTR_NOSYSTEM='1',GIT_NO_LAZY_FETCH='1',
            GIT_TERMINAL_PROMPT='0',GIT_CONFIG_GLOBAL=str(temp/'empty-config'),
            GIT_ALTERNATE_OBJECT_DIRECTORIES=str(common/'objects'))
        command=['git','-C',str(temp),'-c','core.attributesFile='+str(temp/'empty-attributes')]
        subprocess.check_output(command+['init','--quiet','--template='+str(temp/'empty-template')],env=env)
        subprocess.check_output(command+['read-tree',tree],env=env)
        result=subprocess.check_output(command+['check-attr','--cached','-z','--stdin',
            'text','eol','filter','working-tree-encoding'],env=env,
            input=b''.join(name.encode('utf-8')+b'\0' for name in names)).split(b'\0')
        need(result[-1]==b'' and (len(result)-1)%3==0,'Malformed attribute response')
        values={name:{} for name in names}
        for i in range(0,len(result)-1,3):
            name,attribute,value=(x.decode('utf-8') for x in result[i:i+3])
            need(name in values and attribute not in values[name],'Unexpected/duplicate attribute response')
            values[name][attribute]=value
        need(all(set(row)=={'text','eol','filter','working-tree-encoding'} for row in values.values()),
             'Missing committed attributes')
        return values


def source_inventory(root):
    committed = {}
    for entry in git(root, 'ls-tree', '-r', '-z', '--full-tree', 'HEAD').split(b'\0'):
        if not entry:
            continue
        metadata, name = entry.split(b'\t', 1)
        mode, kind, oid = metadata.decode().split(' ')
        need(kind == 'blob' and mode in ('100644', '100755'), 'Only regular committed source files supported')
        committed[safe_relative(name.decode('utf-8'))] = (mode, oid)
    with blob_reader(root) as read:
        identities={oid:read(oid) for oid in sorted({oid for mode,oid in committed.values()})}
    attributes=committed_attributes(root,committed)
    result = []
    seen = set()
    eols={}
    for row in git(root,'ls-files','--eol','-z').split(b'\0'):
        if row:
            metadata,name=row.split(b'\t',1);eols[name.decode('utf-8')]=metadata
    for entry in git(root, 'ls-files', '--stage', '-z').split(b'\0'):
        if not entry:
            continue
        metadata, name = entry.split(b'\t', 1)
        mode, oid, stage = metadata.decode().split(' ')
        relative = safe_relative(name.decode('utf-8'))
        need(mode in ('100644', '100755') and stage == '0', 'Only regular merged source files supported')
        need(relative not in seen and committed.get(relative) == (mode, oid),
             'Index differs from committed HEAD tree')
        seen.add(relative)
        path = root / relative
        need(path.resolve().is_relative_to(root), 'Source escapes repository')
        pin = file_pin(path)
        expected = identities[oid]
        if (pin['bytes'], pin['sha256']) != expected:
            eol = eols[relative]
            attr=attributes[relative]
            need(b'i/lf' in eol and b'w/crlf' in eol and attr['text'] in ('set','auto') and
                 attr['filter'] in ('unspecified','unset') and
                 attr['working-tree-encoding'] in ('unspecified','unset') and
                 attr['eol'] in ('unspecified','unset','lf','crlf'),
                 'Source bytes differ from committed Git blob; not a supported CRLF checkout')
            need(lf_checkout_identity(path) == expected, 'Source bytes differ from committed Git blob')
        result.append(dict(relative=relative, gitBlob=oid, file=pin))
    need(seen == set(committed), 'Index omits committed HEAD files')
    return sorted(result, key=lambda row: row['relative'])


def _inventory_no_links(metadata):
    need(not stat.S_ISLNK(metadata.st_mode) and
         not getattr(metadata, 'st_file_attributes', 0) & getattr(stat, 'FILE_ATTRIBUTE_REPARSE_POINT', 0x400),
         'Dependency link escapes closure')


def _inventory_pin(path, root):
    """Check the file's canonical boundary before opening; rehash every byte."""
    canonical_path = path.resolve(strict=True)
    need(canonical_path.is_relative_to(root) and canonical_path == path,
         'Dependency link escapes closure')
    path = canonical_path
    sha = hashlib.sha256()
    count = 0
    with path.open('rb') as stream:
        before = os.fstat(stream.fileno())
        need(stat.S_ISREG(before.st_mode), 'Nonregular dependency file')
        for block in iter(lambda: stream.read(1024*1024), b''):
            sha.update(block)
            count += len(block)
        after = os.fstat(stream.fileno())
    current = path.stat(follow_symlinks=False)
    _inventory_no_links(current)
    need(stat.S_ISREG(current.st_mode) and
         (before.st_dev, before.st_ino) == (after.st_dev, after.st_ino) == (current.st_dev, current.st_ino) and
         before.st_size == after.st_size == current.st_size == count and
         before.st_mtime_ns == after.st_mtime_ns == current.st_mtime_ns,
         'Dependency changed during inventory')
    return dict(path=str(path), bytes=count, sha256=sha.hexdigest())


def directory_inventory(root):
    root = Path(root)
    need(root.is_absolute() and root.is_dir() and root.resolve() == root, 'Canonical dependency root required')
    result = []
    pending = [root]
    directories = []
    while pending:
        directory = pending.pop()
        metadata = directory.stat(follow_symlinks=False)
        _inventory_no_links(metadata)
        need(stat.S_ISDIR(metadata.st_mode), 'Nonregular dependency directory')
        directories.append((directory, metadata.st_dev, metadata.st_ino))
        with os.scandir(directory) as entries:
            for entry in entries:
                metadata = entry.stat(follow_symlinks=False)
                _inventory_no_links(metadata)
                path = Path(entry.path)
                if stat.S_ISDIR(metadata.st_mode):
                    pending.append(path)
                else:
                    need(stat.S_ISREG(metadata.st_mode), 'Nonregular dependency file')
                    result.append(dict(relative=path.relative_to(root).as_posix(), file=_inventory_pin(path, root)))
    for directory, device, inode in directories:
        metadata = directory.stat(follow_symlinks=False)
        _inventory_no_links(metadata)
        need(stat.S_ISDIR(metadata.st_mode) and (metadata.st_dev, metadata.st_ino) == (device, inode),
             'Dependency directory changed during inventory')
    need(root.resolve() == root, 'Dependency root changed during inventory')
    need(result, 'Empty dependency directory')
    return sorted(result, key=lambda row: Path(row['file']['path']))


def validate(plan, freeze):
    keys(plan, {'schema', 'task', 'source', 'buildSourceCommit', 'packagingTool', 'sourceFiles',
                'tools', 'dependencies', 'outputRoot', 'stages', 'resources', 'licenses', 'approvals',
                'resourcePolicy', 'runtimeQualification'})
    keys(freeze, {'schema', 'task', 'source', 'packagingTool', 'planSha256', 'approvals'})
    need(plan['schema'] == SCHEMA and freeze['schema'] == 'orca-android-v13-root-freeze-v1', 'Wrong profile')
    need(isinstance(plan['task'], str) and plan['task'].startswith('task-') and
         freeze['task'] == plan['task'], 'Task identity differs')
    need(plan['source'] == freeze['source'] and plan['packagingTool'] == freeze['packagingTool'] and
         digest(canonical(plan)) == freeze['planSha256'], 'Plan is not the exact separately frozen plan')
    source = repository(plan['source'])
    tool = repository(plan['packagingTool'])
    need(source != tool and plan['source']['commit'] != plan['packagingTool']['commit'], 'Separate source/tool checkouts required')
    for name in ('v13_profile.py', 'artifact_owner.py'):
        actual = Path(__file__).with_name(name)
        candidate = tool / 'tools/sdk_candidate' / name
        need(candidate.is_file() and candidate.read_bytes() == actual.read_bytes() and
             git(tool, 'ls-files', '--error-unmatch', '--', 'tools/sdk_candidate/' + name),
             'Packaging tool does not bind the actual inspector/resource policy')
    need(plan['buildSourceCommit'] == plan['source']['commit'], 'Build source differs')
    need(plan['runtimeQualification'] == 'not-run' and plan['resourcePolicy'] == memory_policy(), 'Runtime/resource scope differs')
    actual = source_inventory(source)
    need(plan['sourceFiles'] == actual, 'Incomplete or changed Git/worktree source inventory')
    names = {row['relative'] for row in actual}
    need(REQUIRED_SOURCE <= names, 'Required Model/Slicing/D Core sources missing')
    for role in ('resources', 'licenses'):
        need(type(plan[role]) is list and plan[role] and len(set(plan[role])) == len(plan[role]) and
             set(plan[role]) <= names, 'Resource/license closure differs')
    keys(plan['tools'], TOOLS)
    for pin in plan['tools'].values():
        checked(pin)
    props = checked(plan['tools']['ndkProperties']).read_text(encoding='utf-8')
    need(re.search(r'^Pkg.Revision\s*=\s*28\.2\.13676358\s*$', props, re.M), 'Pinned NDK r28c required')
    keys(plan['dependencies'], DEPS)
    for dependency in plan['dependencies'].values():
        keys(dependency, {'root', 'files'})
        need(dependency['files'] == directory_inventory(dependency['root']), 'Incomplete or changed dependency closure')
    output = Path(plan['outputRoot'])
    need(output.is_absolute() and output.is_dir() and output.resolve() == output and not list(output.iterdir()),
         'Fresh empty canonical output root required; old objects forbidden')
    roots = [source, tool] + [Path(d['root']) for d in plan['dependencies'].values()]
    need(all(not output.is_relative_to(p) and not p.is_relative_to(output) for p in roots), 'Output overlaps input closure')
    keys(plan['stages'], {'model-android', 'slicing-android'})
    for stage, entry in [('model-android', 'src/orca_model_sdk'), ('slicing-android', 'mobile-slicing')]:
        row = plan['stages'][stage]
        keys(row, {'buildDirectory', 'sourceDirectory', 'targets', 'abi', 'api', 'stl', 'hostBuild'})
        target = output / stage
        need(row['buildDirectory'] == str(target) and not target.exists() and
             row['sourceDirectory'] == str(source / entry), 'Foreign or existing build directory')
        expected = ['orca_model_sdk', 'orca_model_runner'] if stage == 'model-android' else [
            'orca_mobile_slicing_sdk', 'orca_mobile_stl_gate', 'orca_mobile_slicing_json_gate']
        need(row['targets'] == expected and row['abi'] == 'arm64-v8a' and row['api'] == 24 and
             row['stl'] == 'c++_static' and row['hostBuild'] is False, 'Android target scope differs')
    need(plan['approvals'] == freeze['approvals'] and type(plan['approvals']) is list and
         len(plan['approvals']) == 2, 'Exact independent review and QA inputs required')
    actors = set()
    for approval, role in zip(plan['approvals'], ['review', 'qa']):
        keys(approval, {'role', 'report'})
        report = json.loads(checked(approval['report']).read_text(encoding='utf-8'))
        keys(report, {'schema', 'task', 'role', 'agent', 'source', 'scope', 'outcome', 'evidence'})
        need(approval['role'] == role == report['role'] and report['schema'] == 'orca-android-v13-source-approval-v1'
             and report['task'] == plan['task'] and report['source'] == plan['source'] and
             report['scope'] == SCOPE and report['outcome'] == 'source-passed' and
             isinstance(report['agent'], str) and report['agent'], 'Report scope/subject differs')
        need(type(report['evidence']) is list and report['evidence'], 'Actual review evidence required')
        for ref in report['evidence']:
            checked(ref)
        actors.add(report['agent'])
    need(len(actors) == 2, 'Independent review/QA agents required')
    return dict(schema=SCHEMA, task=plan['task'], outcome='PLAN_READY_NOT_PRODUCED',
                planSha256=digest(canonical(plan)), runtimeQualification='not-run',
                executionImplemented=False, source=plan['source'], sourceFiles=len(actual))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--plan', required=True)
    parser.add_argument('--freeze', required=True)
    parser.add_argument('--freeze-sha256', required=True)
    parser.add_argument('--execute', action='store_true')
    args = parser.parse_args()
    need(not args.execute, 'TOOL_EXECUTION_NOT_IMPLEMENTED: no build, package or GO execution')
    raw = Path(args.freeze).read_bytes()
    need(digest(raw) == args.freeze_sha256, 'Root freeze hash differs')
    print(json.dumps(validate(json.loads(Path(args.plan).read_text(encoding='utf-8')), json.loads(raw)), indent=2))


if __name__ == '__main__':
    main()
