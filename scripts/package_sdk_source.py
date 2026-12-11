#!/usr/bin/env python3
"""Export exact tracked SDK/desktop source; never include downloaded build inputs."""
import argparse
import subprocess
import zipfile
from pathlib import Path
from check_sdk_source_delivery import violations

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
    root=Path(__file__).resolve().parents[1]
    if a.output.resolve().is_relative_to(root) or a.output.exists():raise SystemExit('Choose a new archive outside source')
    if subprocess.check_output(['git','-C',root,'status','--porcelain']).strip():raise SystemExit('Frozen clean source required')
    revision=subprocess.check_output(['git','-C',root,'rev-parse','HEAD'],text=True).strip()
    names=subprocess.check_output(['git','-C',root,'ls-files','-z']).decode().split('\0');names=list(filter(None,names))
    bad=violations(names)
    if bad:raise SystemExit('Source boundary rejected: '+str(bad))
    reader=subprocess.Popen(['git','-C',root,'cat-file','--batch'],stdin=subprocess.PIPE,stdout=subprocess.PIPE)
    try:
        with zipfile.ZipFile(a.output,'x',zipfile.ZIP_DEFLATED) as z:
            for n in names:
                reader.stdin.write((revision+':'+n+'\n').encode());reader.stdin.flush()
                header=reader.stdout.readline().split()
                if len(header)!=3 or header[1]!=b'blob':raise RuntimeError('Unsupported source entry: '+n)
                data=reader.stdout.read(int(header[2]))
                if len(data)!=int(header[2]) or reader.stdout.read(1)!=b'\n':raise RuntimeError('Incomplete source entry')
                z.writestr(n,data)
    finally:
        reader.stdin.close();reader.stdout.close()
        if reader.wait()!=0:raise RuntimeError('Source object reader failed')
    print(revision)
if __name__=='__main__':main()
