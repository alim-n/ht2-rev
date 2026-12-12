const fs=require('fs'), assert=require('assert');
const w=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync(process.argv[2])),
    {math:{sqrt:Math.sqrt,fabs:Math.abs,pow:Math.pow,exp:Math.exp,sin:Math.sin}}).exports;
let a=new Float32Array(w.memory.buffer);
a[1]=.51;a[20]=3.9;a[19]=.48;a[27]=4.1;
for(let i=0;i<15;++i)a[28+i]=12/(i+1);
const rows=fs.readFileSync(0,'utf8').trim().split('\n');
assert.equal(rows.length,401);
rows.forEach((row,i)=>{
 const rpm=i*10,t=(i-100)*Math.fround(.005),v=i*.125;
 const results=[w.Car_RollingFactor(v,.1),w.Car_EngineBrake(rpm,.15,.1,2),
   w.Car_EngineTorque(rpm,1450,1760,1),w.Car_ThrottleTorque(0,1760,-100,t),
   w.Car_WheelForce(0,rpm,i%15),w.Car_Resistance(0,v,9800)];
 row.split(' ').map(Number).forEach((ref,j)=>assert(Math.abs(results[j]-ref)<=1e-6*Math.max(1,Math.abs(ref)),[i,j,results[j],ref]));
});
console.log('2406 native / Wasm comparisons passed');
