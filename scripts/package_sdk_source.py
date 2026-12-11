#!/usr/bin/env python3
"""Export exact tracked SDK/desktop source; never include downloaded build inputs."""
import argparse
from pathlib import Path
import stat
import subprocess
import zipfile
from check_sdk_source_delivery import violations


def export_source(root, output):
    root, output = Path(root).resolve(), Path(output).resolve()
    if output.is_relative_to(root) or output.exists():
        raise ValueError('Choose a new archive outside source')
    if subprocess.check_output(['git', '-C', root, 'status', '--porcelain']).strip():
        raise ValueError('Frozen clean source required')
    revision = subprocess.check_output(['git', '-C', root, 'rev-parse', 'HEAD'], text=True).strip()
    tree = subprocess.check_output(['git', '-C', root, 'ls-tree', '-rz', revision])
    entries = []
    for row in filter(None, tree.split(b'\0')):
        metadata, name = row.split(b'\t', 1)
        mode, kind, oid = metadata.split()
        name = name.decode('utf8')
        # Symlinks/submodules are unsupported, rather than silently converted.
        if kind != b'blob' or mode not in (b'100644', b'100755'):
            raise ValueError('Unsupported source Git mode: ' + name)
        path = Path(name)
        if path.is_absolute() or '..' in path.parts or chr(92) in name or ':' in name:
            raise ValueError('Unsafe source path: ' + name)
        entries.append((name, oid, 0o755 if mode == b'100755' else 0o644))
    bad = violations([row[0] for row in entries])
    if bad:
        raise ValueError('Source boundary rejected: ' + str(bad))
    reader = subprocess.Popen(['git', '-C', root, 'cat-file', '--batch'],
                              stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    try:
        with zipfile.ZipFile(output, 'x', zipfile.ZIP_DEFLATED) as archive:
            for name, oid, permissions in entries:
                reader.stdin.write(oid + b'\n')
                reader.stdin.flush()
                header = reader.stdout.readline().split()
                if len(header) != 3 or header[0] != oid or header[1] != b'blob':
                    raise RuntimeError('Unsupported source entry: ' + name)
                length = int(header[2])
                data = reader.stdout.read(length)
                if len(data) != length or reader.stdout.read(1) != b'\n':
                    raise RuntimeError('Incomplete source entry')
                info = zipfile.ZipInfo(name)
                info.create_system = 3
                info.external_attr = (stat.S_IFREG | permissions) << 16
                info.compress_type = zipfile.ZIP_DEFLATED
                archive.writestr(info, data)
    finally:
        reader.stdin.close()
        reader.stdout.close()
        if reader.wait() != 0:
            raise RuntimeError('Source object reader failed')
    return revision


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    print(export_source(Path(__file__).resolve().parents[1], args.output))


if __name__ == '__main__':
    main()
