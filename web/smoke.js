// Run the exact script embedded in the release HTML, with a headless input
// and canvas host. No third-party Node packages required.
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const html=fs.readFileSync('dist/HardTruck.html','utf8');
const handlers={},elements={};
const noop=()=>{};
const ctx=new Proxy({createLinearGradient:()=>({addColorStop:noop}),createRadialGradient:()=>({addColorStop:noop})},{get:(o,k)=>o[k]||noop});
const node=key=>elements[key]||(elements[key]={getContext:()=>ctx});
const host={console,WebAssembly,atob,Blob,TextDecoder,innerWidth:1200,innerHeight:720,devicePixelRatio:1,
 document:{getElementById:node,querySelector:node,createElement:node,querySelectorAll:()=>[],addEventListener:noop},
 addEventListener:(k,cb)=>handlers[k]=cb,requestAnimationFrame:fn=>host.frame=fn};
vm.createContext(host);
const run=s=>vm.runInContext(s,host);
run(html.split('<script>')[1].split('</script>')[0]);
const key=(k,down=true)=>handlers[down?'keydown':'keyup']({key:k,preventDefault:noop});
(async()=>{
 for(let t=0;t<100&&!host.frame;t++)await new Promise(r=>setTimeout(r,10));
 assert(host.frame,node('hint').textContent);
 host.frame(1);key('w');
 for(let i=1;i<=40;i++)host.frame(1+i*50);
 assert(run('car.v>1 && car.z>1'));
 const start=run('car.x');key('a');host.frame(2101);key('a',false);
 assert(run('car.x')<start);
 key('p');const paused=run('car.z');host.frame(9001);assert.equal(run('car.z'),paused);
 key('p');key('s');run('for(let i=0;i<500;i++)step(1/120)');assert.equal(run('car.v'),0);
 key('r');assert.equal(run('car.z'),0);key('w');
 run('for(let i=0;i<600*120&&mode==="drive";i++){let err=2.1-car.x;input("a",err<-.05);input("d",err>.05);step(1/120)}');
 assert.equal(run('mode'),'finish');assert.equal(run('car.z'),3200);
 console.log('Delivery finished in',run('car.time.toFixed(1)'),'s with',run('car.damage'),'collisions');
 key('r');key('w');run('traffic[0].x=car.x;traffic[0].z=car.z;step(1/120)');assert.equal(run('car.damage'),1);
 handlers.blur();assert.equal(run('mode'),'pause');
 const b=Buffer.alloc(64);b.writeUInt32LE(6,8);b.writeUInt32LE(15,16);b.writeUInt32LE(1,24);b.write('Test',28);b.writeUInt32LE(111,60);
 assert.equal(await run('inspectCluster')(new Blob([b])),'1 names · Test');
 b.writeUInt32LE(99,60);await assert.rejects(run('inspectCluster')(new Blob([b])));
 const pe=Buffer.alloc(512);pe.write('MZ');pe.writeUInt32LE(64,60);pe.write('PE',64);pe.writeUInt16LE(1,70);pe.writeUInt16LE(120,84);pe.writeUInt16LE(267,88);
 for(const [p,val] of [[200,4096],[220,4096],[224,256],[228,256],[272,2],[276,0x80000018],[300,0x80000030],[324,72],[328,4176],[332,44],[336,40],[340,1],[344,1]])pe.writeUInt32LE(val,p);
 for(const p of [270,294,318,348])pe.writeUInt16LE(1,p);
 pe.writeUInt16LE(24,350);
 const bmp=run('titleBitmap')(pe.buffer);assert.equal(bmp.size,58);
 assert.equal(Buffer.from(await bmp.arrayBuffer()).toString('ascii',0,2),'BM');
 assert.throws(()=>run('titleBitmap')(new ArrayBuffer(16)));
 console.log('Controls, route, collision, B3D and PE checks passed');
})().catch(e=>{console.error(e);process.exitCode=1});
