"""Build the original engine logic as an ILP32 archive and link a small host-free test."""
import argparse
import concurrent.futures
import os
from pathlib import Path
import shlex
import subprocess
import sys

os.chdir(Path(__file__).resolve().parents[1])
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('target',choices=['wasm','linux32','services'])
parser.add_argument('-j',type=int,default=4)
mode=parser.add_mutually_exclusive_group()
mode.add_argument('--archive-only', action='store_true')
mode.add_argument('--link-check',action='store_true',help='Linux32 only, link without a CRT or execution')
args=parser.parse_args()
if args.link_check and args.target!='linux32':
    parser.error('--link-check requires linux32')
out=Path('build-portable')/args.target
out.mkdir(parents=True,exist_ok=True)
runtime=[Path('portable')/(name+'.cpp') for name in ('platform','files','encoding')]
flags=['-std=c++17','-pthread','-fno-strict-aliasing','-fwrapv','-ffp-contract=off',
       '-fno-exceptions','-fno-rtti','-ffunction-sections','-fdata-sections','-Iportable']
def run(*cmd,**kw):
    return subprocess.run(cmd,check=True,**kw)

if args.target=='services':
    exe=(out/'services').resolve()
    run(os.getenv('CXX','c++'),*flags,'-DHT2_SERVICE_TEST','-Wall','-Wextra','-O2',
        *runtime,'portable/services_test.cpp','-o',exe)
    import tempfile
    with tempfile.TemporaryDirectory() as cwd:
        run(exe,cwd=cwd)
    sys.exit()

wasm=args.target=='wasm'
compiler=os.getenv('EMXX','em++') if wasm else os.getenv('CXX','c++')
ar='emar' if wasm else 'ar'
if not wasm: flags+=['-m32','-malign-double']
flags+=['-Ibuild-portable/src/'+name for name in ('common','truck','ai')]
flags+=shlex.split(os.getenv('HT2_CXXFLAGS','-O1'))
import generate
sources=generate.sources+runtime
def compile_one(p):
    obj=out/(p.stem+'.o')
    with obj.with_suffix('.log').open('w') as log:
        try:
            run(compiler,*flags,'-c',p,'-o',obj,stderr=log)
        except subprocess.CalledProcessError:
            print(obj.with_suffix('.log').read_text()[:2000],file=sys.stderr)
            raise
    return obj
if len(set(p.stem for p in sources))!=len(sources):
    raise ValueError('Object file name collision')
with concurrent.futures.ThreadPoolExecutor(max_workers=args.j) as pool:
    objects=list(pool.map(compile_one,sources))
lib=out/'libht2.a'
lib.unlink(missing_ok=True)
run(ar,'rcs',lib,*objects)
print('Built',lib,'from',len(generate.sources),'game units and',len(runtime),'service units',flush=True)
if not wasm:
    # Merge the entire archive, so colliding definitions cannot hide behind
    # static archive extraction. Keep the outstanding host contract visible.
    combined=out/'combined.o'
    run('ld','-m','elf_i386','-r',*objects,'-o',combined)
    imports=subprocess.check_output(['nm','-u',combined],text=True)
    (out/'imports.txt').write_text(imports)
    for line in imports.splitlines():
        if line.split()[-1].startswith(('FUN_','$L_','KD','__imp__','g_imp','_CxxThrowException')):
            raise RuntimeError('Unbound legacy label '+line)
if args.archive_only:sys.exit()

# Link the actual subsystem objects directly. Pulling data_image.o would
# require bindings for every graphics and input vtable in the executable.
sample=['core','drivetrain','route_search','grid_topology','refinement_math','values','vehicle_physics']
test=[out/(n+'.o') for n in sample]
if args.link_check:
    # Only a link probe. There is no CRT startup and no process entry point.
    probe=compile_one(Path('portable/logic_test.cpp'))
    run('ld','-m','elf_i386','-e','ht2_logic_check','--gc-sections',probe,*test,'-o',out/'logic.link')
    print('Headless gameplay link passed (no execution)')
    sys.exit()
exe=out/('logic.js' if wasm else 'logic')
if wasm:
    run(compiler,*flags,'portable/logic_test.cpp',*test,'-sENVIRONMENT=node','-sEXIT_RUNTIME=1','-sWASM_ASYNC_COMPILATION=0',
        '-sERROR_ON_UNDEFINED_SYMBOLS=1','-o',exe)
    run('node',exe)
else:
    run(compiler,*flags,'portable/logic_test.cpp',*test,'-Wl,--gc-sections','-o',exe)
    run(exe)
print('Headless gameplay checks passed')
