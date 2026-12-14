"""Producer build input policy and fail-closed proof validation."""
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import re

VERSIONS = {'boost': '1.84.0', 'cereal': '1.3.0', 'eigen': '5.0.1', 'tbb': '2021.5.0',
            'nlopt': '2.5.0', 'libnoise': '1.0', 'png': '1.6.59', 'zlib': '1.2.13',
            'cgal': '6.2.1', 'expat': '2.10.0', 'android-ndk': '28.2.13676358'}
OUTPUTS = ('liborca_mobile_slicing_sdk_c.so', 'orca_mobile_slicing_json_gate', 'orca_mobile_slicing_session_gate')
GENERATED_SUFFIXES = {'.h', '.hh', '.hpp', '.hxx', '.c', '.cc', '.cpp', '.cxx',
                      '.inc', '.inl', '.ipp', '.tcc', '.cmake', '.ninja', '.def', '.rc'}


def digest_map(value):
    return hashlib.sha256(json.dumps(value, sort_keys=True).encode()).hexdigest()


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def layout(root):
    root = Path(root).resolve()
    build = root / '.tmp/dev/android'
    values = {}
    for line in (build / 'CMakeCache.txt').read_text().splitlines():
        match = re.match(r'([^:#]+):[^=]+=(.*)', line)
        if match:
            values[match[1]] = match[2]
    if Path(values['CMAKE_HOME_DIRECTORY']).resolve() != root / 'mobile-slicing':
        raise ValueError('BUILD_ROOT_MISMATCH')
    if values['ANDROID_ABI'] != 'arm64-v8a' or values['ANDROID_PLATFORM'] != 'android-24' or values['CMAKE_BUILD_TYPE'] != 'Release':
        raise ValueError('BUILD_CONFIGURATION_MISMATCH')
    toolchain = Path(values['CMAKE_TOOLCHAIN_FILE']).resolve()
    ndk = toolchain.parents[2]
    if 'Pkg.Revision = 28.2.13676358' not in (ndk / 'source.properties').read_text():
        raise ValueError('NDK_VERSION_MISMATCH')
    if any(not values.get('FETCHCONTENT_SOURCE_DIR_' + n.upper()) for n in VERSIONS if n not in ('cgal', 'android-ndk')):
        raise ValueError('DEPENDENCY_SOURCE_ROOT_REQUIRED')
    deps = {name: Path(values['FETCHCONTENT_SOURCE_DIR_' + name.upper()]).resolve()
            for name in VERSIONS if name not in ('cgal', 'android-ndk')}
    deps['cgal'] = Path(values['ORCA_MOBILE_CGAL_INCLUDE']).resolve()
    deps['android-ndk'] = ndk
    version = '.'.join(values['CMAKE_CACHE_' + n + '_VERSION'] for n in ('MAJOR', 'MINOR', 'PATCH'))
    configs = [build / 'CMakeCache.txt', build / 'build.ninja', toolchain,
               *[build / 'CMakeFiles' / version / ('CMake' + n + 'Compiler.cmake') for n in ('ASM', 'C', 'CXX')]]
    # Configured/extracted compilation inputs live outside the source trees:
    # MeshParameterization.cpp, copied libnoise headers, Expat/PNG/zlib/NLopt
    # config headers and Ninja rules must be bound as actual bytes too.
    generated = sorted(p.resolve() for p in build.rglob('*')
                       if p.is_file() and p.suffix.lower() in GENERATED_SUFFIXES)
    configs = list(dict.fromkeys([*configs, *generated]))
    configs += [Path(values['CMAKE_MAKE_PROGRAM']).resolve(), Path(values['CMAKE_COMMAND']).resolve()]
    roots = [root / p for p in ('src', 'deps', 'deps_src', 'mobile-slicing', 'resources', 'cmake', 'scripts', 'tests',
                                'Docs/mobile-slicing', 'CMakeLists.txt', 'tools/package_project_geometry_producer.py',
                                'tools/project_build_proof.py', 'tools/freeze_project_producer.py')]
    return roots, deps, configs, [build / name for name in OUTPUTS]


def input_paths(roots, deps, configs):
    paths = set()
    for root in [*roots, *deps.values(), *configs]:
        if not root.exists():
            raise ValueError('INPUT_MISSING:' + str(root))
        for path in ([root] if root.is_file() else root.rglob('*')):
            if path.is_file() and '__pycache__' not in path.parts:
                paths.add(str(path.resolve()))
    return paths


def capture(paths):
    with ThreadPoolExecutor(max_workers=16) as pool:
        return dict(zip(sorted(paths), pool.map(sha, sorted(paths))))


def validate(proof, root):
    roots, deps, configs, outputs = layout(root)
    required = {'schemaVersion', 'state', 'buildExitCode', 'changedInputs', 'before', 'after',
                'inputSnapshotSha256', 'inputRoots', 'buildConfigs', 'dependencies', 'outputs', 'command'}
    if not isinstance(proof, dict) or not required <= proof.keys():
        raise ValueError('PROOF_STRUCTURE_INVALID')
    if proof['schemaVersion'] != 3 or proof['state'] != 'passed' or type(proof['buildExitCode']) is not int or proof['buildExitCode'] != 0 or proof['changedInputs'] != []:
        raise ValueError('PROOF_NOT_PASSED')
    before = proof['before']
    if not isinstance(before, dict) or before != proof['after'] or digest_map(before) != proof['inputSnapshotSha256']:
        raise ValueError('PROOF_INPUT_DIGEST_INVALID')
    if proof['inputRoots'] != list(map(str, roots)) or proof['buildConfigs'] != list(map(str, configs)):
        raise ValueError('PROOF_ROOTS_INVALID')
    dependency_rows = proof['dependencies']
    if not isinstance(dependency_rows, list) or len(dependency_rows) != len(deps):
        raise ValueError('PROOF_DEPENDENCIES_INVALID')
    for row in dependency_rows:
        name = row['name']
        if name not in deps or row['version'] != VERSIONS[name] or row['root'] != str(deps[name]):
            raise ValueError('PROOF_DEPENDENCY_ROOT_INVALID')
    if len({row['name'] for row in dependency_rows}) != len(deps):
        raise ValueError('PROOF_DUPLICATE_DEPENDENCY')
    if set(before) != input_paths(roots, deps, configs):
        raise ValueError('PROOF_INPUT_SET_INVALID')
    if not all(isinstance(v, str) and re.fullmatch('[0-9a-f]{64}', v) for v in before.values()):
        raise ValueError('PROOF_HASH_INVALID')
    if capture(before) != before:
        raise ValueError('PROOF_CURRENT_INPUT_CHANGED')
    for row in dependency_rows:
        entries = {str(Path(p).relative_to(deps[row['name']])): h for p, h in before.items()
                   if Path(p).is_relative_to(deps[row['name']])}
        if row['fileCount'] != len(entries) or row['treeSha256'] != digest_map(entries):
            raise ValueError('PROOF_DEPENDENCY_DIGEST_INVALID')
    expected_command = [str(configs[-1]), '--build', str(Path(root).resolve() / '.tmp/dev/android'), '--target',
                        'orca_mobile_slicing_sdk', 'orca_mobile_slicing_json_gate', 'orca_mobile_slicing_session_gate', '--parallel', '1']
    if proof['command'] != expected_command or set(proof['outputs']) != set(map(str, outputs)):
        raise ValueError('PROOF_OUTPUT_BINDING_INVALID')
    if {str(p): sha(p) for p in outputs} != proof['outputs']:
        raise ValueError('PROOF_OUTPUT_CHANGED')
    return deps
