#!/usr/bin/env python3
"""Check tracked SDK source delivery boundaries; build caches stay outside Git."""
import argparse
from pathlib import PurePosixPath
import subprocess

def violations(names):
    rejected=[]
    for name in names:
        p=PurePosixPath(name)
        # .obj under tests/data is Wavefront source geometry, not a compiler object.
        forbidden=(name.startswith(('deps_src/','deps/GMP/gmp/','deps/MPFR/mpfr/','deps/WebView2/'))
            or p.name in {'CMakeCache.txt','build.ninja','compile_commands.json','.ninja_log','.ninja_deps'}
            or any(part in {'CMakeFiles','__pycache__','.gradle','.cxx'} for part in p.parts)
            or p.suffix.lower() in {'.pyc','.pdb','.ilk','.a','.lib','.dll','.so','.dylib','.exe','.o'}
            or p.suffix.lower()=='.obj' and not name.startswith('tests/data/'))
        if forbidden:rejected.append(name)
    return rejected

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--root',default='.');args=p.parse_args()
    names=subprocess.check_output(['git','-C',args.root,'ls-files','-z']).decode('utf8').split('\0')
    bad=violations(filter(None,names))
    if bad:raise SystemExit('Non-source SDK delivery files:\n'+'\n'.join(bad))
    print('Tracked SDK source delivery boundary passed')
if __name__=='__main__':main()
