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
    with zipfile.ZipFile(a.output,'x',zipfile.ZIP_DEFLATED) as z:
        for n in names:z.writestr(n,subprocess.check_output(['git','-C',root,'cat-file','blob',revision+':'+n]))
    print(revision)
if __name__=='__main__':main()
