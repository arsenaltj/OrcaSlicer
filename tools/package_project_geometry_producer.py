"""Package a separately reviewed Project geometry source into a new local producer.

Requires a passed frozen-input Android build proof; never installs a consumer.
"""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import zipfile
from project_build_proof import validate


def verify_staged(package, expected):
    for relative, digest in expected.items():
        if hashlib.sha256((package / relative).read_bytes()).hexdigest() != digest:
            raise ValueError('STAGED_FINAL_PROOF_MISMATCH:' + relative)


def copy_bound(source, target, expected):
    shutil.copyfile(source, target)
    if hashlib.sha256(target.read_bytes()).hexdigest() != expected:
        raise ValueError('STAGED_COPY_PROOF_MISMATCH:' + target.name)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--root', type=Path, required=True)
    p.add_argument('--proof', type=Path, required=True)
    p.add_argument('--host-manifest', type=Path, required=True)
    p.add_argument('--output-parent', type=Path, required=True)
    p.add_argument('--readelf', type=Path, required=True)
    p.add_argument('--dependency-evidence', type=Path,
                   help='Actual SDK Cereal tar/current desktop ZIP header comparison')
    a = p.parse_args()
    root = a.root.resolve()
    sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
    write = lambda path, value: path.write_text(json.dumps(value, indent=2, ensure_ascii=False), encoding='utf-8')
    proof_bytes = a.proof.read_bytes()
    proof_hash = hashlib.sha256(proof_bytes).hexdigest()
    proof = json.loads(proof_bytes)
    deps = validate(proof, root)
    if a.readelf.resolve() != deps['android-ndk'] / 'toolchains/llvm/prebuilt/windows-x86_64/bin/llvm-readelf.exe':
        raise ValueError('READELF_TOOLCHAIN_MISMATCH')
    host_bytes = a.host_manifest.read_bytes()
    host_hash = hashlib.sha256(host_bytes).hexdigest()
    host = json.loads(host_bytes)
    assert all(sha(root / f['path']) == f['sha256'] for f in host['files'] if not f.get('deleted') and Path(f['path']).suffix.lower() != '.md' and not f['path'].lower().startswith(('docs/', 'docs\\')))
    variants = {}
    if a.dependency_evidence:
        evidence = json.loads(a.dependency_evidence.read_text(encoding='utf-8'))
        sdk_archive, desktop_archive = Path(evidence['actualSdkArchive']), Path(evidence['currentRecipeArchive'])
        sdk_hash = '9e6aac6fa2835bbc0361718945d0fe468c6b1283a212a271257a1f1a8c418991'
        desktop_hash = '71642cb54658e98c8f07a0f0d08bf9766f1c3771496936f6014169d3726d9657'
        if sha(sdk_archive) != sdk_hash or sha(desktop_archive) != desktop_hash:
            raise ValueError('CEREAL_ARCHIVE_IDENTITY_MISMATCH')
        includes = deps['cereal'] / 'include'
        with zipfile.ZipFile(desktop_archive) as archive:
            expected = {n.removeprefix('cereal-1.3.0/include/'): hashlib.sha256(archive.read(n)).hexdigest()
                        for n in archive.namelist() if n.startswith('cereal-1.3.0/include/') and not n.endswith('/')}
        actual = {f.relative_to(includes).as_posix(): sha(f) for f in includes.rglob('*') if f.is_file()}
        if actual != expected:
            raise ValueError('CEREAL_HEADER_VARIANT_MISMATCH')
        variants['cereal'] = dict(version='1.3.0', sourceRoot=str(deps['cereal']), sdkArchive=str(sdk_archive),
                                  sdkArchiveSha256=sdk_hash, desktopArchiveSha256=desktop_hash,
                                  publicHeadersEqual=True, publicHeaderCount=len(actual),
                                  note='Different tar/ZIP archives with identical consumed public headers')
    names = set()
    for cmd in (['diff', '--name-only', '-z', 'HEAD'], ['ls-files', '--others', '--exclude-standard', '-z']):
        names.update(x.decode() for x in subprocess.check_output(['git', '-C', str(root), *cmd]).split(b'\0') if x)
    sources = {name: root / name for name in sorted(names) if (root / name).is_file()}
    files = {name: sha(path) for name, path in sources.items()}
    for name, digest in files.items():
        expected = proof['before'].get(str(sources[name].resolve()))
        if expected is not None and digest != expected:
            raise ValueError('SOURCE_SNAPSHOT_PROOF_MISMATCH:' + name)
    snapshot = hashlib.sha256(json.dumps(files, sort_keys=True, separators=(',', ':')).encode()).hexdigest()
    head = subprocess.check_output(['git', '-C', str(root), 'rev-parse', 'HEAD'], text=True).strip()
    bundle = 'sdk-project04-geometry-' + snapshot[:12]
    final_package = a.output_parent.resolve() / bundle
    if final_package.exists():
        raise FileExistsError(final_package)
    a.output_parent.mkdir(parents=True, exist_ok=True)
    staged_expected = {}

    def copy(relative, source):
        source = source.resolve()
        expected = proof['before'].get(str(source), proof['outputs'].get(str(source)))
        if source == a.proof.resolve():
            expected = proof_hash
        elif source == a.host_manifest.resolve():
            expected = host_hash
        if expected is None:
            expected = files.get(source.relative_to(root).as_posix(), sha(source))
        target = package / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        copy_bound(source, target, expected)
        staged_expected[relative] = expected

    with tempfile.TemporaryDirectory(prefix='.project-stage-', dir=a.output_parent) as staging:
        package = Path(staging) / bundle
        package.mkdir()
        android = root / '.tmp/dev/android'
        elf = {}
        for name in ('liborca_mobile_slicing_sdk_c.so', 'orca_mobile_slicing_json_gate', 'orca_mobile_slicing_session_gate'):
            source = android / name
            assert str(source.resolve()) in proof['outputs']
            copy('android/arm64-v8a/' + name, source)
            text = subprocess.check_output([str(a.readelf), '-h', '-lW', '-dW', str(source)], text=True)
            assert 'AArch64' in text
            align = [int(line.split()[-1], 16) for line in text.splitlines() if line.strip().startswith('LOAD ')]
            assert align and min(align) >= 16384
            needed = re.findall(r'\(NEEDED\).*?\[(.*?)\]', text)
            assert 'libc++_shared.so' not in needed
            elf[name] = dict(sha256=proof['outputs'][str(source.resolve())], needed=needed, loadAlignments=align)
        copy('include/orca/mobile/slicing_sdk_c.h', root / 'src/orca_mobile_slicing_sdk/include/orca/mobile/slicing_sdk_c.h')
        for f in (root / 'src/orca_mobile_slicing_sdk/schemas').glob('*.json'):
            copy('schemas/' + f.name, f)
        for relative in ('Docs/mobile-slicing/PROJECT-SESSIONS-v1.md', 'src/orca_mobile_slicing_sdk/PROJECT-GEOMETRY.md'):
            copy('docs/' + Path(relative).name, root / relative)
        for relative in ('tests/check_project_geometry_sessions.py', 'tools/package_project_geometry_producer.py'):
            copy('consumers/' + Path(relative).name, root / relative)
        for name in ('project_build_proof.py', 'freeze_project_producer.py'):
            copy('consumers/' + name, root / 'tools' / name)
        for name in ('LICENSE', 'LICENSE.md', 'LICENSE.txt', 'COPYING'):
            if (root / name).is_file():
                copy('licenses/' + name, root / name)
        copy('proofs/android-frozen.json', a.proof)
        copy('proofs/reviewed-host-manifest.json', a.host_manifest)
        with zipfile.ZipFile(package / 'source-overlay.zip', 'x', zipfile.ZIP_DEFLATED) as archive:
            for name, path in sources.items():
                data = path.read_bytes()
                if hashlib.sha256(data).hexdigest() != files[name]:
                    raise ValueError('SOURCE_OVERLAY_COPY_MISMATCH:' + name)
                archive.writestr(name, data)
        (package / 'source.patch').write_bytes(subprocess.check_output(['git', '-C', str(root), 'diff', '--binary', 'HEAD']))
        source_identity = dict(kind='git-base-plus-overlay', baseCommit=head, dirtySnapshotSha256=snapshot,
                               snapshotAlgorithm='sha256(json sorted relative-path:sha256 map, compact separators)',
                               files=files, overlayPath='source-overlay.zip', overlaySha256=sha(package / 'source-overlay.zip'))
        write(package / 'source-identity.json', source_identity)
        write(package / 'android-elf.json', elf)
        write(package / 'dependency-variants.json', variants)
        # These capabilities are a host-source comparison, not Android execution evidence.
        host_dll = a.host_manifest.parent / 'host/Release/orca_mobile_slicing_sdk_c.dll'
        api = ctypes.CDLL(str(host_dll))
        api.orca_mobile_slicing_capabilities.restype = ctypes.c_char_p
        capabilities = json.loads(api.orca_mobile_slicing_capabilities())
        assert capabilities['sourceCommit'] == head and capabilities['geometryToolReplay']
        write(package / 'capabilities.json', capabilities)
        manifest = dict(schemaVersion=1, producer='task-20261112-tablet-pro-project', candidate='project04-geometry',
                        bundleId=bundle, engineVersion=capabilities['engineVersion'], abiVersion='1.0', executeSchemaVersion=2,
                        contractVersion='1.2', sourceCommit=head, sourceIdentity=source_identity, buildType='Release',
                        platform='android', androidAbi='arm64-v8a', apiLevel=24, ndkVersion='28.2.13676358', cppRuntime='static',
                        builds={'android': {'proofPath': 'proofs/android-frozen.json', 'proofSha256': proof_hash,
                                            'inputSnapshotSha256': proof['inputSnapshotSha256'], 'outputs': proof['outputs'],
                                            'command': proof['command'], 'dependencies': proof['dependencies']}},
                        capabilitiesEvidence={'platform': 'windows-host', 'manifestSha256': host_hash, 'dllSha256': sha(host_dll)},
                        dependencyVariants=variants,
                        scope='Project session geometryTool journal replay; caller-owned CAS history',
                        independentReview='pending', independentQA='pending', deviceExecution='not_run',
                        remaining=['Android/JNI/App runtime validation', 'cut/base inner cancellation', 'base multi-instance support', 'full M3'])
        manifest['files'] = {f.relative_to(package).as_posix(): {'sha256': sha(f), 'sizeBytes': f.stat().st_size}
                             for f in sorted(package.rglob('*')) if f.is_file()}
        # Inputs can change during IO/ELF inspection; no completed manifest is
        # published until the complete input/output binding has been rechecked.
        validate(proof, root)
        verify_staged(package, staged_expected)
        with zipfile.ZipFile(package / 'source-overlay.zip') as archive:
            if set(archive.namelist()) != set(files):
                raise ValueError('STAGED_OVERLAY_PATH_MISMATCH')
            for name, expected in files.items():
                if hashlib.sha256(archive.read(name)).hexdigest() != expected:
                    raise ValueError('STAGED_OVERLAY_PROOF_MISMATCH:' + name)
        if any(sha(package / name) != row['sha256'] for name, row in manifest['files'].items()):
            raise ValueError('STAGED_MANIFEST_FILES_CHANGED')
        if not all(sha(root / name) == digest for name, digest in files.items()):
            raise ValueError('SOURCE_SNAPSHOT_CHANGED')
        write(package / 'producer-manifest.json', manifest)
        package.rename(final_package)
        print(json.dumps(dict(bundle=str(final_package), sourceSnapshot=snapshot, producerManifestSha256=sha(final_package / 'producer-manifest.json'))))



if __name__ == '__main__':
    main()
