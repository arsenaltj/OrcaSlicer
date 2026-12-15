#!/usr/bin/env python3
"""Build and verify the arm64 iOS Slicing XCFramework from one clean Git commit."""

import argparse
import hashlib
import json
from pathlib import Path
import plistlib
import re
import shutil
import subprocess
import sys


SOURCE = Path(__file__).resolve().parents[1]
NAME = 'OrcaMobileSlicingSDK'
MIN_OS = '15.0'
INSTALL_NAME = f'@rpath/{NAME}.framework/{NAME}'
PUBLIC_HEADER = 'orca/mobile/slicing_sdk_c.h'
HEADER = SOURCE / 'src/orca_mobile_slicing_sdk/include' / PUBLIC_HEADER


def run(*args):
    return subprocess.check_output(args, text=True).strip()


def check_source(commit):
    head = run('git', '-C', SOURCE, 'rev-parse', 'HEAD')
    if head != commit or run('git', '-C', SOURCE, 'status', '--porcelain', '--untracked-files=all'):
        raise SystemExit(f'Expected a clean checkout of {commit}, found {head}')


def build_slice(sdk, output, args):
    build = output / f'build-{sdk}'
    subprocess.run(['cmake', '-S', SOURCE / 'mobile-slicing', '-B', build, '-G', 'Ninja',
                    *args.cmake_arg,
                    '-DCMAKE_SYSTEM_NAME=iOS', f'-DCMAKE_OSX_SYSROOT={sdk}',
                    '-DCMAKE_OSX_ARCHITECTURES=arm64', f'-DCMAKE_OSX_DEPLOYMENT_TARGET={MIN_OS}',
                    '-DCMAKE_BUILD_TYPE=Release', '-DBUILD_SHARED_LIBS=OFF',
                    '-DBOOST_CONTEXT_ARCHITECTURE=arm64', '-DBOOST_CONTEXT_ABI=aapcs',
                    '-DCMAKE_CXX_FLAGS=-Wno-missing-template-arg-list-after-template-kw',
                    f'-DORCA_SOURCE_ROOT={SOURCE}', '-DORCA_MOBILE_REAL_TRIANGULATION=ON',
                    f'-DORCA_MOBILE_CGAL_INCLUDE={args.cgal_include.resolve()}'], check=True)
    subprocess.run(['cmake', '--build', build, '--target', 'orca_mobile_slicing_sdk'], check=True)
    return build / 'liborca_mobile_slicing_sdk_c.dylib'


def package_slice(binary, root, sdk, platform, version, commit):
    framework = root / sdk / f'{NAME}.framework'
    framework.mkdir(parents=True)
    executable = framework / NAME
    shutil.copy2(binary, executable)
    subprocess.run(['xcrun', 'install_name_tool', '-id', INSTALL_NAME, executable], check=True)
    subprocess.run(['xcrun', 'strip', '-x', executable], check=True)
    subprocess.run(['codesign', '--force', '--sign', '-', executable], check=True)
    contents = executable.read_bytes()
    if any(value.encode() + b'\0' not in contents for value in (commit, f'orca-mobile-slicing-sdk/{version}')):
        raise SystemExit(f'{executable}: missing frozen revision or SDK version')
    build_info = run('xcrun', 'vtool', '-show-build', executable)
    if not re.search(rf'^\s*platform {platform}\s*$', build_info, re.M) or not re.search(
            r'^\s*minos 15\.0(?:\.0)?\s*$', build_info, re.M):
        raise SystemExit(f'{executable}: invalid platform or deployment target\n{build_info}')
    if run('xcrun', 'lipo', '-archs', executable).split() != ['arm64']:
        raise SystemExit(f'{executable}: expected arm64 only')
    install_name, *dependencies = [line.split(' (compatibility version', 1)[0].strip()
                                   for line in run('xcrun', 'otool', '-L', executable).splitlines()[1:]]
    if install_name != INSTALL_NAME or any(not dep.startswith(('/usr/lib/', '/System/Library/'))
                                           for dep in dependencies):
        raise SystemExit(f'{executable}: invalid install name or unbundled runtime dependencies {dependencies}')
    symbols = set(run('xcrun', 'nm', '-gjU', executable).splitlines())
    expected = {'_' + name for name in re.findall(r'\b(orca_mobile_slicing_\w+)\(', HEADER.read_text())}
    if symbols != expected:
        raise SystemExit(f'{executable}: C ABI differences: missing {expected - symbols}, extra {symbols - expected}')
    header = framework / 'Headers' / PUBLIC_HEADER
    header.parent.mkdir(parents=True)
    shutil.copy2(HEADER, header)
    identity = dict(platform='ios', target=platform, sourceCommit=commit, sdkVersion=version,
                    librarySha256=hashlib.sha256(contents).hexdigest())
    (framework / 'sdk-identity.json').write_text(json.dumps(identity, sort_keys=True) + '\n')
    with (framework / 'Info.plist').open('wb') as plist:
        plistlib.dump(dict(CFBundleExecutable=NAME, CFBundleIdentifier='com.orca.sdk.slicing',
                          CFBundleName=NAME, CFBundlePackageType='FMWK', CFBundleVersion='1',
                          CFBundleShortVersionString=version, MinimumOSVersion=MIN_OS,
                          CFBundleSupportedPlatforms=['iPhoneOS' if sdk == 'iphoneos' else 'iPhoneSimulator']), plist)
    return framework, identity


def link_probe(root, framework, sdk):
    probe = root / 'link_probe.c'
    probe.write_text(f'#include <{PUBLIC_HEADER}>\n'
                     'int main(void) { return !orca_mobile_slicing_version() || !orca_mobile_slicing_capabilities(); }\n')
    target = f'arm64-apple-ios{MIN_OS}' + ('-simulator' if sdk == 'iphonesimulator' else '')
    subprocess.run(['xcrun', '--sdk', sdk, 'clang', '-target', target,
                    '-isysroot', run('xcrun', '--sdk', sdk, '--show-sdk-path'),
                    '-I', framework / 'Headers', '-F', framework.parent, '-framework', NAME,
                    probe, '-o', root / f'link-probe-{sdk}'], check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-commit', required=True, help='Full frozen OrcaSlicer commit SHA')
    parser.add_argument('--cgal-include', type=Path, required=True, help='Verified CGAL 6.2.1 include directory')
    parser.add_argument('--output', type=Path, required=True, help='New directory outside the source worktree')
    parser.add_argument('--cmake-arg', action='append', default=[], help='Additional CMake argument, e.g. --cmake-arg=-DFETCHCONTENT_SOURCE_DIR_TBB=...')
    args = parser.parse_args()
    output = args.output.resolve()
    if sys.platform != 'darwin':
        parser.error('iOS builds require macOS with Xcode')
    if not re.fullmatch('[0-9a-f]{40}', args.source_commit):
        parser.error('a full source commit is required')
    if output.is_relative_to(SOURCE) or output.exists():
        parser.error('output must be a new directory outside the source worktree')
    check_source(args.source_commit)
    version = re.search(r'^#define ORCA_MOBILE_SLICING_SDK_VERSION "(\d+\.\d+\.\d+)"$',
                        HEADER.read_text(), re.M).group(1)
    output.mkdir(parents=True)
    frameworks = []
    identity_by_slice = {}
    targets = [('iphoneos', 'IOS', ''), ('iphonesimulator', 'IOSSIMULATOR', 'simulator')]
    for sdk, platform, variant in targets:
        binary = build_slice(sdk, output, args)
        framework, identity = package_slice(binary, output / 'frameworks', sdk, platform, version, args.source_commit)
        frameworks.extend(['-framework', framework])
        identity_by_slice[variant] = (sdk, identity)
    check_source(args.source_commit)
    xcframework = output / f'{NAME}.xcframework'
    subprocess.run(['xcodebuild', '-create-xcframework', *frameworks, '-output', xcframework], check=True)
    slices = plistlib.loads((xcframework / 'Info.plist').read_bytes())['AvailableLibraries']
    if len(slices) != len(targets) or {entry.get('SupportedPlatformVariant', '') for entry in slices} != identity_by_slice.keys():
        raise SystemExit(f'{xcframework}: expected one device and one simulator framework')
    for entry in slices:
        sdk, identity = identity_by_slice[entry.get('SupportedPlatformVariant', '')]
        framework = xcframework / entry['LibraryIdentifier'] / entry['LibraryPath']
        if (entry['SupportedPlatform'] != 'ios' or entry['SupportedArchitectures'] != ['arm64']
                or json.loads((framework / 'sdk-identity.json').read_text()) != identity
                or hashlib.sha256((framework / NAME).read_bytes()).hexdigest() != identity['librarySha256']):
            raise SystemExit(f'{framework}: packaged slice identity mismatch')
        link_probe(output, framework, sdk)
    print(f'Verified {xcframework}')


if __name__ == '__main__':
    main()
