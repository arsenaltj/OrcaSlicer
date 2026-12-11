#!/usr/bin/env python3
"""Materialize exact external build inputs. No dependency payload belongs in source."""
import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import subprocess
import uuid

ROOT = Path(__file__).resolve().parents[1]
LOCK = ROOT / 'cmake/sdk-external-inputs.lock.json'

def require(value, message):
    if not value:
        raise RuntimeError(message)

def run(args):
    return subprocess.check_output([str(v) for v in args])

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def relative(value):
    p = PurePosixPath(value)
    require(bool(value) and not p.is_absolute() and '..' not in p.parts and '\\' not in value
            and ':' not in value and '\x00' not in value and str(p) == value, 'Unsafe dependency path')
    return p

def group(name):
    return 'core' if name.startswith('deps_src/') else 'tools' if name.startswith('tools/') else 'windows'

def verify(destination, lock):
    require(destination.is_dir() and not destination.is_relative_to(ROOT), 'Dependencies must exist outside the source checkout')
    marker = json.loads((destination / 'resolved-components.json').read_text(encoding='utf8'))
    components = marker.get('components', [])
    require(components and len(components) == len(set(components)) and set(components) <= {'core','windows','tools'}, 'Invalid dependency components')
    files = [r for r in lock['resolvedFiles'] if group(r['path']) in components]
    expected = {r['path'] for r in files} | {'resolved-components.json'}
    actual = set()
    for p in destination.rglob('*'):
        require(not p.is_symlink() and not p.is_junction(), 'Linked dependency input is not allowed')
        if p.is_file():
            actual.add(p.relative_to(destination).as_posix())
    require(actual == expected, 'Missing or extra external dependency inputs')
    for row in files:
        p = destination / relative(row['path'])
        require(p.stat().st_size == row['bytes'] and sha(p) == row['sha256'], 'Dependency content differs: ' + row['path'])

def resolve(cache, git_database=None, components=('core',)):
    lock = json.loads(LOCK.read_text(encoding='utf8'))
    cache = cache.resolve()
    require(not cache.is_relative_to(ROOT), 'Dependency cache must be outside the source checkout')
    cache.mkdir(parents=True, exist_ok=True)
    fingerprint = sha(LOCK)
    components = sorted(set(components))
    require(components and set(components) <= {'core','windows','tools'}, 'Choose core, windows and/or tools')
    destination = cache / ('inputs-' + fingerprint[:20] + '-' + '-'.join(components))
    if destination.exists():
        verify(destination, lock)
        return destination
    database = Path(git_database).resolve() if git_database else cache / 'official.git'
    if git_database:
        require(database.exists(), 'Explicit Git object database missing')
    elif not database.exists():
        run(['git', 'init', '--bare', database])
        run(['git', '--git-dir', database, 'remote', 'add', 'origin', lock['origin']])
    git = ['git', '--git-dir', database] if (database / 'HEAD').exists() else ['git', '-C', database]
    try:
        commit = run([*git, 'rev-parse', '--verify', lock['commit'] + '^{commit}']).decode().strip()
    except subprocess.CalledProcessError:
        require(not git_database, 'Explicit offline Git database lacks the pinned commit')
        run([*git, 'fetch', '--depth=1', '--filter=blob:none', lock['origin'], lock['commit']])
        commit = run([*git, 'rev-parse', '--verify', lock['commit'] + '^{commit}']).decode().strip()
    require(commit == lock['commit'], 'Dependency source commit differs')
    for row in lock['trees']:
        tree = run([*git, 'rev-parse', commit + ':' + row['path']]).decode().strip()
        require(tree == row['tree'], 'Dependency tree identity differs')
    # A filtered official object database has trees but may omit blobs. Request
    # declared blob IDs in one fetch rather than one network round-trip per file.
    selected = [r for r in lock['upstreamFiles'] if group(r['path']) in components]
    if not git_database:
        entries = run([*git, 'ls-tree', '-r', commit, '--', *[r['path'] for r in lock['trees']]])
        wanted = {r['path'] for r in selected}
        objects = {line.split()[2].decode() for line in entries.splitlines() if line.split(b'\t',1)[1].decode() in wanted}
        query = ''.join(value + '\n' for value in sorted(objects)).encode()
        env = {**os.environ, 'GIT_NO_LAZY_FETCH': '1', 'GIT_TERMINAL_PROMPT': '0'}
        checked = subprocess.check_output([*map(str, git), 'cat-file', '--batch-check'], input=query, env=env)
        missing = [line.split()[0].decode() for line in checked.splitlines() if line.endswith(b' missing')]
        if missing:
            subprocess.run([*map(str, git), 'fetch', '--stdin', '--no-tags', '--no-write-fetch-head', lock['origin']],
                input=''.join(value + '\n' for value in missing).encode(), check=True, env=env, timeout=300)
    patch = ROOT / relative(lock['patch']['path'])
    require(sha(patch) == lock['patch']['sha256'], 'SDK dependency patch differs')
    stage = cache / ('staging-' + uuid.uuid4().hex)
    stage.mkdir(exist_ok=False)
    names = [r['path'] for r in selected]
    require(len(names) == len(set(names)), 'Duplicate dependency input')
    # Batch reads exact Git objects; checkout filters/CRLF and untracked files never participate.
    batch = subprocess.Popen([*git, 'cat-file', '--batch'], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    try:
        for row in selected:
            name = relative(row['path'])
            batch.stdin.write((commit + ':' + str(name) + '\n').encode())
            batch.stdin.flush()
            header = batch.stdout.readline().decode().strip().split()
            require(len(header) == 3 and header[1] == 'blob', 'Missing dependency Git blob')
            length = int(header[2])
            require(length == row['bytes'] and length <= 64 * 1024 * 1024, 'Unexpected dependency blob size')
            data = batch.stdout.read(length)
            require(batch.stdout.read(1) == b'\n' and len(data) == length, 'Incomplete dependency Git blob')
            require(hashlib.sha256(data).hexdigest() == row['sha256'], 'Upstream dependency SHA differs')
            target = stage / name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
    finally:
        batch.stdin.close()
        batch.stdout.close()
        code = batch.wait()
        require(code == 0, 'Dependency Git reader failed')
    if 'core' in components:
        run(['git', '-c', 'core.autocrlf=false', '-C', stage, 'apply', '--check', '--no-index', patch])
        run(['git', '-c', 'core.autocrlf=false', '-C', stage, 'apply', '--no-index', patch])
    (stage/'resolved-components.json').write_text(json.dumps({'components':components},sort_keys=True)+'\n',encoding='utf8')
    verify(stage, lock)
    # Never replace or silently repair an existing (possibly corrupt) immutable cache.
    require(not destination.exists(), 'Concurrent cache publication; verify and retry')
    stage.rename(destination)
    return destination

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--cache', type=Path)
    p.add_argument('--git-database', type=Path, help='Optional exact offline object cache; all content is still verified')
    p.add_argument('--verify', type=Path)
    p.add_argument('--components', default='core', help='Comma-separated core,windows,tools; SDK builds only need core')
    args = p.parse_args()
    require(bool(args.cache) != bool(args.verify), 'Choose --cache or --verify')
    lock = json.loads(LOCK.read_text(encoding='utf8'))
    if args.verify:
        verify(args.verify.resolve(), lock)
        print(args.verify.resolve().as_posix())
    else:
        print(resolve(args.cache, args.git_database, args.components.split(',')).as_posix())

if __name__ == '__main__':
    main()
