#!/usr/bin/env python3
"""Prepare offline Flatpak build inputs and a manifest in external scratch space."""
import argparse
import io
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tarfile

ROOT = Path(__file__).resolve().parents[1]


def write_tar(output, entries):
    with tarfile.open(output, 'x') as archive:
        for name, path, mode in sorted(entries):
            if path.is_symlink() or not path.is_file():
                raise ValueError('Unsupported Flatpak build input: ' + str(path))
            data = path.read_bytes()
            info = tarfile.TarInfo(name)
            info.size, info.mode, info.mtime = len(data), mode, 0
            archive.addfile(info, io.BytesIO(data))


def prepare(root, inputs, template, output):
    root, inputs, template, output = map(lambda p: Path(p).resolve(), (root, inputs, template, output))
    if output.is_relative_to(root) or output.exists():
        raise ValueError('Choose a new Flatpak manifest outside the checkout')
    subprocess.run([sys.executable, str(root / 'scripts/resolve_sdk_dependencies.py'),
                    '--verify', str(inputs)], check=True, stdout=subprocess.DEVNULL)
    if json.loads((inputs / 'resolved-components.json').read_text(encoding='utf8'))['components'] != ['core']:
        raise ValueError('Flatpak requires the exact core input component')
    output.parent.mkdir(parents=True, exist_ok=True)
    recipes, external = output.parent / 'deps-recipes.tar', output.parent / 'sdk-inputs.tar'
    tree = subprocess.check_output(['git', '-C', root, 'ls-files', '-s', '-z', '--',
                                   'deps', 'cmake', 'scripts/resolve_sdk_dependencies.py'])
    entries = []
    for row in filter(None, tree.split(b'\0')):
        metadata, name = row.split(b'\t', 1)
        mode = metadata.split()[0]
        name = name.decode('utf8')
        if mode not in (b'100644', b'100755'):
            raise ValueError('Unsupported recipe Git mode: ' + name)
        entries.append((name, root / name, 0o755 if mode == b'100755' else 0o644))
    write_tar(recipes, entries)
    write_tar(external, [('sdk-external-inputs/' + p.relative_to(inputs).as_posix(), p, 0o644)
                         for p in inputs.rglob('*') if p.is_file()])
    replacements = {'deps.tar': recipes, '__ORCA_SDK_INPUTS_ARCHIVE__': external}
    text = template.read_text(encoding='utf8')
    if text.count('path: __ORCA_SDK_INPUTS_ARCHIVE__') != 1:
        raise ValueError('Flatpak template lacks the external SDK input source')
    def absolute_source(match):
        source = match.group(2).strip()
        path = replacements.get(source, (template.parent / source).resolve())
        if not path.exists():
            raise ValueError('Flatpak source missing: ' + str(path))
        return match.group(1) + json.dumps(path.as_posix())
    text = re.sub(r'(?m)^(\s+path: )([^\r\n]+)$', absolute_source, text)
    output.write_text(text, encoding='utf8', newline='\n')
    return output


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--inputs', type=Path, default=os.environ.get('ORCA_EXTERNAL_DEPS_ROOT'))
    parser.add_argument('--template', type=Path, default=ROOT / 'scripts/flatpak/com.orcaslicer.OrcaSlicer.yml')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    if args.inputs is None:
        parser.error('Resolve external inputs first (ORCA_EXTERNAL_DEPS_ROOT)')
    print(prepare(ROOT, args.inputs, args.template, args.output))


if __name__ == '__main__':
    main()
