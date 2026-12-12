"""Run from the repository root. No external Python dependencies."""
import base64, subprocess, tempfile, sys
from pathlib import Path
from gcc_wasm import build,names

sources=['-std=c++11','-DHT2_PORTABLE','-Isrc/common','-Isrc/truck','src/truck/drivetrain.cpp','src/common/x87.cpp','web/bridge.cpp']
out=Path('dist')
out.mkdir(exist_ok=True)
if '--emcc' in sys.argv:
    exports=','.join('_'+n for n in names+['vehicle_data'])
    subprocess.run(['em++',*sources,'-O2','--no-entry','-sSINGLE_FILE=1','-sMODULARIZE=1','-sEXPORT_NAME=DriveModule','-sEXPORTED_RUNTIME_METHODS=HEAPF32','-sEXPORTED_FUNCTIONS='+exports,'-o','dist/drive.js'],check=True)
    loader=Path('dist/drive.js').read_text()+'''
async function startEngine(){
 const m=await DriveModule();
 const data=new Float32Array(m.HEAPF32.buffer,m._vehicle_data(),604);
 const api={data};
 for(const name of NAMES)api[name]=m['_'+name];
 return api;
}'''.replace('NAMES',str(names))
else:
    wasm=build()
    (out/'drive.wasm').write_bytes(wasm)
    with tempfile.TemporaryDirectory() as d:
        subprocess.run(['g++-14',*sources,'-O2','web/check.cpp','-o',d+'/check'],check=True)
        subprocess.run(['node','web/check.js','dist/drive.wasm'],input=subprocess.check_output([d+'/check']),check=True)
    loader="""async function startEngine(){
 const bytes=Uint8Array.from(atob('%s'),c=>c.charCodeAt(0));
 const math={sqrt:Math.sqrt,fabs:Math.abs,exp:Math.exp,sin:Math.sin,pow:Math.pow};
 const w=(await WebAssembly.instantiate(bytes,{math})).instance.exports;
 return Object.assign({data:new Float32Array(w.memory.buffer,0,604)},w);
}"""%base64.b64encode(wasm).decode()
page=Path('web/index.html').read_text()
for name,code in [('loader',loader),('drive',Path('web/drive.js').read_text()+'\n'+Path('web/files.js').read_text()),('render',Path('web/render.js').read_text())]:
    page=page.replace('/*'+name+'*/',code)
(out/'HardTruck.html').write_text(page)
