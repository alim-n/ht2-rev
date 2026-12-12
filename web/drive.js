const $=s=>document.getElementById(s),keys=new Set(),end=3200;
let api,car,traffic,mode='boot',last=0,acc=0,ctx,osc,gain,muted=true,previous;
const ratios=[0,0,9.2,5.6,3.45,2.25,1.53,1.09,.82,.65];
function reset(){
 car={x:2.1,z:0,v:0,rpm:700,g:2,time:0,steer:0,shift:0,hit:0,damage:0,gas:0};
 traffic=Array.from({length:30},(_,i)=>({x:i%3===1?2.1:-2.1,z:85+i*132,v:i%3===1?11+i%5:-16-i%5,color:['#2478a0','#ebbc4f','#f5e9d2','#ad4944'][i%4]}));
 setMode('ready');
}
function setMode(next){
 keys.clear();mode=next;acc=0;
 $('panel').hidden=!['pause','finish'].includes(next);
 $('garage').hidden=next!=='garage';$('hint').hidden=next!=='ready';
 $('pause').textContent=next==='pause'?'Resume':'Pause';
 $('title').textContent=next==='finish'?'Delivery complete':'Paused';
 $('report').textContent=(car.z/1000).toFixed(2)+' km  ·  '+car.time.toFixed(1)+' s  ·  '+car.damage+' collisions';
 $('resume').hidden=next==='finish';
}
function pause(){
 if(mode==='pause')setMode(car.time?'drive':'ready');
 else if(mode==='drive'||mode==='ready')setMode('pause');
}
function input(k,down){
 if(mode==='ready'&&down&&k==='w')setMode('drive');
 if(down&&mode==='drive')keys.add(k);else keys.delete(k)
}
const keymap={arrowup:'w',arrowdown:'s',arrowleft:'a',arrowright:'d',' ':'s'};
for(const ev of ['keydown','keyup'])addEventListener(ev,e=>{
 let k=e.key.toLowerCase();k=keymap[k]||k;
 if(mode==="boot"||mode==="garage"||e.repeat)return;
 if(ev==='keydown'&&k==='r')reset();
 if(ev==='keydown'&&(k==='p'||k==='escape'))pause();
 if(['w','s','a','d'].includes(k)){e.preventDefault();input(k,ev==='keydown')}
});
document.querySelectorAll('[data-key]').forEach(b=>{
 b.onpointerdown=e=>{b.setPointerCapture(e.pointerId);input(b.dataset.key,true)};
 b.onlostpointercapture=()=>input(b.dataset.key,false)
});
$('pause').onclick=$('resume').onclick=pause;$('restart').onclick=reset;
addEventListener('blur',()=>{if(mode==='drive')pause()});
document.addEventListener('visibilitychange',()=>{if(document.hidden&&mode==='drive')pause();last=0});
$('sound').onclick=()=>{
 if(!ctx){ctx=new AudioContext();osc=ctx.createOscillator();osc.type='triangle';gain=ctx.createGain();gain.gain.value=0;osc.connect(gain);gain.connect(ctx.destination);osc.start()}
 ctx.resume();muted=!muted;$('sound').textContent=muted?'Sound off':'Sound on'
};
function step(dt){
 const c=car;
 c.time+=dt;c.shift-=dt;c.hit=Math.max(0,c.hit-dt);
 const braking=keys.has('s');
 c.gas=keys.has('w')&&!braking?1:0;
 c.steer+=((+keys.has('d')-keys.has('a'))-c.steer)*Math.min(1,dt*7);
 c.x=clamp(c.x+c.steer*Math.min(6,c.v*.53)*dt-curve(c.z)*c.v*dt,-6.5,6.5);
 const shaft=c.v*60/(2*Math.PI*api.data[1])*api.data[27];
 const rpm=shaft*api.data[28+c.g];
 if(c.shift<=0){
  if(rpm>2110&&c.g<9){c.g++;c.shift=.32}
  else if(rpm<1020&&c.g>2){c.g--;c.shift=.25}
 }
 c.rpm=Math.max(c.gas?1000:700,shaft*api.data[28+c.g]);
 const torque=api.Car_EngineTorque(c.rpm,api.data[43],api.data[24],1);
 const idle=api.Car_EngineBrake(c.rpm,api.data[25],0,0);
 const t=api.Car_ThrottleTorque(0,torque,idle,c.gas);
 const force=c.shift>.12?0:api.Car_WheelForce(0,t,c.g);
 const drag=api.Car_Resistance(0,c.v,9800);
 c.v=clamp(c.v+dt*((force-drag)/9800-(braking?7:0)-(Math.abs(c.x)>4.3?3:0)),0,40);
 c.z+=dt*c.v;
 for(const o of traffic){
  o.z+=o.v*dt;
  if(!c.hit&&Math.abs(o.z-c.z)<4&&Math.abs(c.x-o.x)<1.85){
   c.v*=.3;c.hit=1.2;c.damage++;o.z=-100
  }
  if(o.z<c.z-40)o.z+=4200;
 }
 if(c.z>=end){c.z=end;setMode('finish')}
}
function loop(now){
 const dt=last?Math.min(.1,(now-last)/1000):0;last=now;
 if(mode==='drive'){
  acc+=dt;while(acc>=1/120&&mode==='drive'){acc-=1/120;step(1/120)}
 }
 if(ctx){osc.frequency.value=car.rpm/24;gain.gain.setTargetAtTime(muted||mode!=='drive'?0:.06,ctx.currentTime,.05)}
 draw(car,traffic);requestAnimationFrame(loop)
}
$('files').onclick=()=>{if(mode==='garage'||mode==='boot')return;previous=mode;setMode('garage')};
$('back').onclick=()=>setMode(previous);
startEngine().then(w=>{
 api=w;let d=w.data;
 d[1]=.51;d[19]=.48;d[20]=3.9;d[24]=1760;d[25]=.075;d[27]=4.1;d.set(ratios,28);d[43]=1450;
 new Int32Array(d.buffer,d.byteOffset,604)[12]=9;
 reset();requestAnimationFrame(loop)
}).catch(e=>{$('hint').textContent='Engine failed to load: '+e.message});
