#!/usr/bin/env python3
"""Build the complete iOS 1.0.1 Model/Slicing profile from pinned sources.

Requires Python 3.12+, Xcode, CMake and Ninja. All inputs and outputs stay
outside the source checkout. This produces build evidence, not a mobile bundle.
"""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]


def run(*args):
    return subprocess.check_output([str(x) for x in args], text=True).strip()


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def pins():
    text = (ROOT / 'mobile-slicing/CMakeLists.txt').read_text()
    rows = re.findall(r'FetchContent_Declare\((\w+)\s+URL\s+(\S+)\s+URL_HASH SHA256=([a-fA-F0-9]{64})', text)
    for name, relative in [('cgal', 'deps/CGAL/CGAL.cmake'), ('expat', 'deps/Expat/EXPAT.cmake')]:
        text = (ROOT / relative).read_text()
        match = re.search(r'URL\s+(https://\S+)\s+URL_HASH SHA256=([a-fA-F0-9]{64})', text)
        if not match:
            raise ValueError('Missing pinned dependency: ' + name)
        rows.append((name, *match.groups()))
    if len(rows) != 13 or len({row[0] for row in rows}) != len(rows):
        raise ValueError('Dependency declarations changed; review the iOS dependency profile')
    return rows


def safe_name(name):
    path = PurePosixPath(name)
    if path.is_absolute() or '..' in path.parts or '\\' in name:
        raise ValueError('Unsafe dependency archive member')


def inventory(root):
    result = {}
    for path in root.rglob('*'):
        if path.is_symlink():
            raise ValueError('Linked dependency input is forbidden')
        if path.is_file():
            result[path.relative_to(root).as_posix()] = sha(path)
    return result


def dependency(cache, name, url, digest, archive_dirs):
    digest = digest.lower()
    directory = cache / 'pinned' / (name + '-' + digest[:16])
    receipt = directory.with_suffix('.json')
    if directory.exists():
        expected = json.loads(receipt.read_text())
        if expected['sha256'] != digest or inventory(directory) != expected['files']:
            raise ValueError('Dependency sources were modified: ' + name)
        return directory
    archives = [p for archive_dir in archive_dirs for p in archive_dir.rglob(url.rsplit('/', 1)[1]) if p.is_file()]
    archive = next((p for p in archives if sha(p) == digest), None)
    if archive is None:
        downloads = cache / 'downloads'
        downloads.mkdir(parents=True, exist_ok=True)
        archive = downloads / (name + '-' + url.rsplit('/', 1)[1])
        if not archive.exists():
            # Same archive bytes, served by GitHub's archive endpoint.
            download_url = re.sub(r'https://github.com/([^/]+/[^/]+)/archive/(.*)\.(zip|tar.gz)$',
                lambda m: 'https://codeload.github.com/' + m[1] + ('/zip/' if m[3] == 'zip' else '/tar.gz/') + m[2], url)
            with urllib.request.urlopen(download_url, timeout=90) as response, archive.open('wb') as stream:
                shutil.copyfileobj(response, stream)
        if sha(archive) != digest:
            raise ValueError('Dependency archive hash differs: ' + name)
    directory.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=directory.parent, prefix='.extract-') as temp:
        stage = Path(temp)
        if zipfile.is_zipfile(archive):
            with zipfile.ZipFile(archive) as package:
                for member in package.infolist():
                    safe_name(member.filename)
                    if member.external_attr >> 16 & 0o170000 == 0o120000:
                        raise ValueError('Dependency archive contains a symlink')
                package.extractall(stage)
        else:
            with tarfile.open(archive) as package:
                for member in package.getmembers():
                    safe_name(member.name)
                    if member.issym():
                        safe_name(member.linkname)
                    elif not member.isfile() and not member.isdir():
                        raise ValueError('Dependency archive contains a nonregular member')
                package.extractall(stage, filter='data')
                # A pinned NLopt documentation image is a relative symlink.
                # Materialize contained regular files so receipts remain link-free.
                for link in stage.rglob('*'):
                    if link.is_symlink():
                        resolved = link.resolve(strict=True)
                        if not resolved.is_relative_to(stage.resolve()) or not resolved.is_file():
                            raise ValueError('Dependency link escapes its source tree')
                        content = resolved.read_bytes()
                        link.unlink()
                        link.write_bytes(content)
        children = list(stage.iterdir())
        if len(children) != 1 or not children[0].is_dir():
            raise ValueError('Unexpected dependency archive root')
        children[0].rename(directory)
    receipt.write_text(json.dumps(dict(sha256=digest, files=inventory(directory)), sort_keys=True) + '\n')
    return directory


def build_input(cache, name, pinned):
    # Upstream zlib renames zconf.h and OpenCV creates a cache sentinel during
    # configure. Keep the verified extraction immutable and isolate these exact
    # side effects in the CMake input copy; reject every other change on reuse.
    target = cache / 'ios-cmake-inputs' / pinned.name
    expected = inventory(pinned)
    if not target.exists():
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copytree(pinned, target)
    actual = inventory(target)
    if name == 'zlib' and 'zconf.h' not in actual and actual.get('zconf.h.included') == expected.get('zconf.h'):
        actual['zconf.h'] = actual.pop('zconf.h.included')
    if name == 'opencv' and actual.get('.cache/.gitignore') == hashlib.sha256(b'*\n').hexdigest():
        actual.pop('.cache/.gitignore')
    if actual != expected:
        raise ValueError('CMake dependency inputs were modified: ' + name)
    return target


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cache', required=True, type=Path)
    parser.add_argument('--git-database', type=Path)
    parser.add_argument('--archive-cache', type=Path, action='append', default=[])
    parser.add_argument('--platform', choices=['iphoneos', 'iphonesimulator', 'all'], default='all')
    parser.add_argument('--jobs', type=int, default=4)
    parser.add_argument('--allow-dirty', action='store_true', help='Development evidence only; never a release source identity')
    args = parser.parse_args()
    if sys.version_info < (3, 12):
        parser.error('Python 3.12 or newer is required')
    cache = args.cache.resolve()
    if cache.is_relative_to(ROOT) or args.jobs < 1:
        parser.error('use an external cache and a positive job count')
    dirty = bool(run('git', '-C', ROOT, 'status', '--porcelain', '--untracked-files=normal'))
    if dirty and not args.allow_dirty:
        parser.error('release builds require an exact committed source tree; --allow-dirty is development-only')
    commit = run('git', '-C', ROOT, 'rev-parse', 'HEAD')
    tree = run('git', '-C', ROOT, 'rev-parse', 'HEAD^{tree}')
    cache.mkdir(parents=True, exist_ok=True)
    resolve = [sys.executable, ROOT / 'scripts/resolve_sdk_dependencies.py', '--cache', cache]
    if args.git_database:
        resolve += ['--git-database', args.git_database]
    external = run(*resolve).splitlines()[-1]
    rows = []
    for name, url, digest in pins():
        pinned = dependency(cache, name, url, digest, args.archive_cache)
        source = build_input(cache, name, pinned)
        rows.append(dict(name=name, url=url, sha256=digest.lower(), source=str(source)))
    (cache / 'ios-dependencies.json').write_text(json.dumps(rows, indent=2) + '\n')
    sources = {row['name']: Path(row['source']) for row in rows}
    # Model's existing dependency entry expects these conventional child names.
    model_root = cache / 'ios-model-inputs'
    model_root.mkdir(exist_ok=True)
    for name in ('boost', 'eigen', 'cereal', 'tbb'):
        link = model_root / (name + '-src')
        if link.is_symlink() and link.resolve() == sources[name]:
            continue
        if link.exists() or link.is_symlink():
            raise ValueError('Model dependency alias differs: ' + str(link))
        link.symlink_to(sources[name], target_is_directory=True)
    platforms = ['iphoneos', 'iphonesimulator'] if args.platform == 'all' else [args.platform]
    products = {}
    for platform in platforms:
        build = cache / ('ios-build-' + platform)
        command = ['cmake', '-S', ROOT / 'ios-sdk', '-B', build, '-G', 'Ninja',
            '-DCMAKE_SYSTEM_NAME=iOS', '-DCMAKE_OSX_ARCHITECTURES=arm64', '-DCMAKE_OSX_SYSROOT=' + platform,
            '-DCMAKE_OSX_DEPLOYMENT_TARGET=15.0', '-DCMAKE_BUILD_TYPE=Release',
            '-DCMAKE_CXX_FLAGS=-Wno-missing-template-arg-list-after-template-kw',
            '-DOPENCV_DOWNLOAD_PATH=' + str(build / 'opencv-downloads'),
            '-DPython3_EXECUTABLE=' + sys.executable, '-DORCA_EXTERNAL_DEPS_ROOT=' + external,
            '-DORCA_MODEL_DEPENDENCY_ROOT=' + str(model_root), '-DORCA_MOBILE_CGAL_INCLUDE=' + str(sources['cgal'] / 'include'),
            '-DORCA_MOBILE_EXPAT_SOURCE=' + str(sources['expat']), '-DORCA_MODEL_SOURCE_COMMIT=' + commit,
            '-DORCA_MOBILE_SLICING_SOURCE_COMMIT=' + commit]
        command += ['-DFETCHCONTENT_SOURCE_DIR_' + name.upper() + '=' + str(source) for name, source in sources.items() if name not in ('cgal', 'expat')]
        subprocess.run([str(x) for x in command], check=True)
        subprocess.run(['cmake', '--build', str(build), '--target', 'orca_model_sdk', 'orca_mobile_slicing_sdk', '--parallel', str(args.jobs)], check=True)
        products[platform] = {name: dict(path=str(path), rawSha256=sha(path)) for name, path in {
            'model': build / 'model/liborca_model_sdk_c.dylib', 'slicing': build / 'slicing/liborca_mobile_slicing_sdk_c.dylib'}.items()}
    # Cached upstream paths must not redirect generated files into verified
    # extractions. Recheck after configure/build before issuing source evidence.
    for name, url, digest in pins():
        pinned = dependency(cache, name, url, digest, args.archive_cache)
        build_input(cache, name, pinned)
    if run('git', '-C', ROOT, 'rev-parse', 'HEAD') != commit or (not dirty and run('git', '-C', ROOT, 'status', '--porcelain', '--untracked-files=normal')):
        raise ValueError('Source identity changed during the build')
    evidence = dict(releaseVersion='1.0.1', sourceCommit=commit, sourceTree=tree, developmentOnly=dirty,
        externalInputLockSha256=sha(ROOT / 'cmake/sdk-external-inputs.lock.json'), products=products,
        dependencies=[{k: row[k] for k in ('name', 'url', 'sha256')} for row in rows])
    (cache / ('ios-build-receipt-' + args.platform + '.json')).write_text(json.dumps(evidence, indent=2) + '\n')


if __name__ == '__main__':
    main()
