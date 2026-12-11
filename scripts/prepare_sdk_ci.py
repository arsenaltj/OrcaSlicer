#!/usr/bin/env python3
"""Resolve and verify immutable SDK inputs before a CI configure."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def components_for(runner_os):
    if runner_os not in ('Windows', 'Linux', 'macOS'):
        raise ValueError('Unsupported runner OS: ' + runner_os)
    return 'core,tools,windows' if runner_os == 'Windows' else 'core'


def prepare(root, cache_dir, runner_os, git_database=None):
    root = Path(root).resolve()
    cache_dir = Path(cache_dir).resolve()
    if cache_dir.is_relative_to(root):
        raise ValueError('CI dependency cache must be outside the checkout')
    lock = root / 'cmake/sdk-external-inputs.lock.json'
    fingerprint = hashlib.sha256(lock.read_bytes()).hexdigest()
    components = components_for(runner_os)
    cache = cache_dir / ('sdk-inputs-' + fingerprint + '-' + components.replace(',', '-'))
    command = [sys.executable, str(root / 'scripts/resolve_sdk_dependencies.py'),
               '--cache', str(cache), '--components', components]
    if git_database is not None:
        command += ['--git-database', str(Path(git_database).resolve())]
    destination = Path(subprocess.check_output(command, text=True).strip()).resolve()
    expected = cache / ('inputs-' + fingerprint[:20] + '-' + components.replace(',', '-'))
    if destination != expected or destination.is_relative_to(root):
        raise RuntimeError('Resolver returned an unexpected external input root')
    subprocess.run([sys.executable, str(root / 'scripts/resolve_sdk_dependencies.py'),
                    '--verify', str(destination)], check=True, stdout=subprocess.DEVNULL)
    marker = json.loads((destination / 'resolved-components.json').read_text(encoding='utf8'))
    if marker.get('components') != components.split(','):
        raise RuntimeError('Resolved components differ from the requested CI target')
    return destination


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runner-os', required=True)
    parser.add_argument('--cache-dir', type=Path, default=os.environ.get('RUNNER_TEMP'))
    parser.add_argument('--github-env', type=Path, default=os.environ.get('GITHUB_ENV'))
    parser.add_argument('--git-database', type=Path, help='Explicit verified offline object cache')
    args = parser.parse_args()
    if args.cache_dir is None:
        parser.error('--cache-dir or RUNNER_TEMP is required')
    destination = prepare(ROOT, args.cache_dir, args.runner_os, args.git_database)
    if args.github_env:
        with args.github_env.open('a', encoding='utf8', newline='\n') as stream:
            stream.write('ORCA_EXTERNAL_DEPS_ROOT=' + destination.as_posix() + '\n')
    print(destination.as_posix())


if __name__ == '__main__':
    main()
