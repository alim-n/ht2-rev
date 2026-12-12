const canvas=document.querySelector('canvas'),g=canvas.getContext('2d');
let W,H,mid,horizon,sky;
const clamp=(v,a,b)=>Math.max(a,Math.min(b,v));
const curve=z=>.13*Math.sin(z/105+.55)+.055*Math.sin(z/49+1.3);
const road=z=>-13.65*Math.cos(z/105+.55)-2.695*Math.cos(z/49+1.3);
const seed=n=>{let v=Math.sin(n*124.13+33)*12345;return v-Math.floor(v)};
function box(x,y,w,h,c){g.fillStyle=c;g.fillRect(x,y,w,h)}
function poly(c,...p){g.fillStyle=c;g.beginPath();g.moveTo(p[0],p[1]);for(let i=2;i<p.length;i+=2)g.lineTo(p[i],p[i+1]);g.closePath();g.fill()}
function text(t,x,y,size,c='#fff',align='left',font='bold'){
 g.fillStyle=c;g.font=font+' '+size+'px Arial';g.textAlign=align;g.fillText(t,x,y)
}
function grad(y,h,...cs){const q=g.createLinearGradient(0,y,0,y+h);cs.forEach((c,i)=>q.addColorStop(i/(cs.length-1),c));return q}
function resize(){
 H=720;W=Math.round(H*innerWidth/innerHeight);mid=W/2;horizon=264;
 const scale=Math.min(2,devicePixelRatio*innerHeight/H);
 canvas.width=Math.round(W*scale);canvas.height=Math.round(H*scale);g.setTransform(scale,0,0,scale,0,0);
 box(0,0,W,310,grad(0,275,'#2c6d9a','#87b8c5','#ffd699','#ff9d68'));
 const sun=W*.69;
 let halo=g.createRadialGradient(sun,162,28,sun,162,180);
 halo.addColorStop(0,'#fffac5');halo.addColorStop(1,'#ffce8000');box(0,0,W,290,halo);
 g.fillStyle='#fffacb';g.beginPath();g.arc(sun,162,43,0,7);g.fill();
 for(let i=0;i<28;i++){
  let x=seed(i)*W,y=70+seed(i+16)*135;
  poly('#ffe6be55',x-100,y,x+70,y-4,x+150,y+1,x-40,y+2)
 }
 for(let j=0;j<3;j++){
  let points=[];
  for(let x=-40;x<W+50;x+=16){
   let t=x/W;
   let y=206+j*28-Math.abs(t-.56)*165+25*Math.sin(t*13+j*4)+14*Math.sin(t*27+j)+seed(x+j)*18;
   points.push(x,y)
  }
  poly(['#a38a89','#746e80','#43566a'][j],...points,W+50,315,-40,315);
  for(let i=2;i<points.length;i+=2){
   let x=points[i],y=points[i+1];if(points[i-1]>y)
    poly(['#f1b390','#b58c88','#626b78'][j],x-16,points[i-1],x,y,x-30,y+44,x-21,y+24,x-48,y+55)
  }
 }
 box(0,247,W,70,grad(247,60,'#ffc18c','#86a9ad','#50819a'));
 for(let i=0;i<160;i++)box(seed(i)*W,249+seed(i+1)*55,seed(i+18)*65,1,'#fff5cf66');
 sky=document.createElement('canvas');sky.width=canvas.width;sky.height=canvas.height;sky.getContext('2d').drawImage(canvas,0,0)
}
resize();addEventListener('resize',resize);
function pine(x,y,s,i){
 const h=s*(4+seed(i)*6),w=h*.21;
 box(x-w*.09,y-h*.5,w*.18,h*.5,'#453d37');
 for(let j=0;j<4;j++){
  let v=y-h+j*h*.165,r=w*(.55+.16*j);
  poly(['#2e544e','#214641','#183e3e','#193538'][j],x,v,x-r,v+h*.39,x,v+h*.35,x+r,v+h*.39);
  poly('#a3a76560',x,v,x-r,v+h*.39,x-r*.24,v+h*.29)
 }
}
function vehicle(x,y,s,c,front,braking){
 g.save();g.translate(x,y);g.scale(s,s);
 box(-1.3,-.15,2.6,.22,'#171c25');
 box(-1.22,-1.72,2.44,1.47,c);box(-1.12,-1.62,2.24,.72,'#273e50');
 box(-1.22,-.55,2.44,.24,'#303744');
 for(let sign of [-1,1])box(sign*.88-.22,-.71,.44,.24,front?'#fffad9':braking?'#ff7151':'#af2927');
 g.restore()
}
function truck(x,y,k,c){
 g.save();g.translate(x,y);g.scale(k,k);g.transform(1,0,-.04*c.steer,1,0,0);
 g.fillStyle='#11172188';g.beginPath();g.ellipse(1,-6,116,22,0,0,7);g.fill();
 for(let q of [-1,1]){
  g.save();g.scale(q,1);
  box(45,-52,41,53,'#13191c');box(63,-52,4,53,'#080e16');
  box(65,-169,10,114,'#1b252d');box(67,-167,3,99,'#dddcce');
  box(62,-132,30,5,'#22272b');box(85,-137,11,27,'#1a2731');box(86,-135,6,22,'#607888');
  g.restore()
 }
 poly('#802b23',-75,-45,-70,-145,-57,-169,57,-169,70,-145,75,-45);
 box(-69,-148,138,93,grad(-148,96,'#f16b3b','#ba3527','#922e23'));
 poly('#ff844b',-70,-147,-57,-169,57,-169,70,-147);
 box(-59,-165,118,3,'#ffc588');
 box(-52,-137,104,43,'#722824');box(-49,-135,98,37,'#212f3b');
 box(-45,-132,90,30,grad(-132,32,'#445b6a','#253443'));
 for(let i=-3;i<=3;i++)box(i*13,-132,2,31,'#172531');
 for(let q of [-1,1]){
  g.save();g.scale(q,1);box(54,-143,7,75,'#a73423');box(61,-142,2,72,'#fb8a54');
  box(42,-157,12,5,'#ffd175');box(43,-68,45,26,'#242c34');box(44,-67,43,5,'#c1462c');
  box(46,-39,39,34,'#20252a');box(45,-12,40,2,'#525659');g.restore()
 }
 box(-65,-86,130,4,'#ffbb61');box(-65,-79,130,2,'#ffd581');
 box(-42,-71,84,41,'#182129');box(-34,-63,68,7,'#626667');
 box(-18,-62,36,16,'#242933');box(-88,-46,176,22,'#1b2026');box(-88,-46,176,4,'#9f9991');
 box(-20,-40,40,13,'#eddfac');text('HT  02',0,-30,10,'#2b302f','center');
 for(let q of [-1,1]){
  let a=q*65-17;box(a,-40,34,11,'#771b19');box(a+2,-39,20,8,keys.has('s')?'#ffefbb':'#ff4333');box(a+24,-39,8,8,'#ffaf40')
 }
 g.restore()
}
function draw(c,traffic){
 g.drawImage(sky,0,0,W,H);
 const focal=Math.min(820,W*.89),v=road(c.z),slope=curve(c.z),h=horizon;
 function project(z){
  const d=z-c.z+10, s=focal/d;
  return {x:mid+(road(z)-v-(z-c.z)*slope-c.x)*s,y:h+2860/d,s}
 }
 const start=Math.floor(c.z/3)*3;
 const objects=traffic.filter(o=>o.z>=c.z-2&&o.z<c.z+300).sort((a,b)=>b.z-a.z);
 let a=project(start+303);
 for(let i=100;i>=-2;i--){
  let z=start+i*3,b=project(z),stripe=Math.abs(z/3)%2===0;
  function strip(l,r,col){poly(col,a.x+a.s*l,a.y-1,a.x+a.s*r,a.y-1,b.x+b.s*r,b.y,b.x+b.s*l,b.y)}
  box(0,a.y-.1,W,b.y-a.y+.1,stripe?'#98944f':'#a59b55');
  strip(-6,6,stripe?'#c59c65':'#cba873');strip(-4.75,4.75,stripe?'#52565b':'#55595c');
  strip(-4.46,-4.32,'#f6dfb0');strip(4.32,4.46,'#f6dfb0');
  if(stripe)strip(-.075,.075,'#fff1bc');
  if(z>=end&&z<end+3)for(let j=-10;j<10;j++)strip(j*.45,(j+1)*.45,j%2?'white':'#222');
  a=b
 }
 // Draw roadside objects from the horizon toward the camera.
 let j=0;
 for(let i=100;i>=-1;i--){
  const z=start+3*i,p=project(z),n=z/3;
  for(let side of [-1,1]){
   let x=p.x+side*5.15*p.s;
   if(n%4===0){box(x,p.y-p.s,.13*p.s,p.s,'#eee6ce');box(x,p.y-.9*p.s,.13*p.s,.26*p.s,'#373c41')}
   if((side===-1||n%5===0)&&n%2===0){
    let tx=p.x+side*(7+seed(n+45)*7)*p.s;
    if(tx>-p.s*3&&tx<W+3*p.s)pine(tx,p.y,p.s,n)
   }
   if(side===1&&n%4===0){
    let q=project(z+12);
    poly('#c4c4b6',x,p.y-.65*p.s,q.x+5.15*q.s,q.y-.65*q.s,q.x+5.15*q.s,q.y-.46*q.s,x,p.y-.46*p.s)
   }
  }
  if((n-14)%100===0&&z<end){
   let x=p.x+6.7*p.s,y=p.y-3.5*p.s;
   box(x-.07*p.s,y,.14*p.s,3.5*p.s,'#4b5358');box(x-1.55*p.s,y,3.1*p.s,1.45*p.s,'#e0e7d6');box(x-1.49*p.s,y+.06*p.s,2.98*p.s,1.33*p.s,'#186651');
   text('SUMMIT',x,y+.59*p.s,.4*p.s,'white','center');text(((end-z)/1000).toFixed(1)+' km',x,y+1.1*p.s,.35*p.s,'#fffac8','center')
  }
  while(j<objects.length&&objects[j].z>=z){
   let o=objects[j++],q=project(o.z);vehicle(q.x+q.s*o.x,q.y,q.s,o.color,o.v<0,false)
  }
 }
 truck(mid,558,Math.min(1,W/650),c);
 if(c.hit>.95)box(0,0,W,H,'#ff533533');
 box(0,0,W,120,grad(0,120,'#0c1b2cc9','#14213400'));
 box(0,530,W,190,grad(530,190,'#0a172400','#0a1724ea'));
 const left=W*.034,small=W<740;
 if(W>640&&innerWidth>640){
  text('HARD TRUCK',left,51,31,'#fff','left','italic 900');
  text('SUMMIT RUN   /   BROWSER TEST',left+2,74,12,'#ffcf7c');
 }
 const touch=typeof matchMedia==='function'&&matchMedia('(pointer:coarse)').matches;
 const y=(small||touch||innerWidth<=760)?H-41-Math.min(62,innerHeight*.12)*H/innerHeight-15*H/innerHeight:659;
 text(Math.round(c.v*3.6),left,y,54,'white','left','italic 900');
 text('KM/H',left+104,y,14,'#ffcf7c');
 text('A'+(c.g-1)+'    '+Math.round(c.rpm)+' RPM',left,y+26,15);
 const right=W-left;
 text(((end-c.z)/1000).toFixed(2)+' km',right,y,small?24:32,'white','right');
 text('TO SUMMIT',right,y+24,13,'#ffcf7c','right');
 if(W>920&&innerWidth>920){
  box(mid-155,29,310,39,'#0c1b2cbf');text('DEPOT',mid-140,53,12);text('SUMMIT',mid+140,53,12,'#fff','right');
  box(mid-83,47,160,3,'#72838c');box(mid-83,47,160*c.z/end,3,'#ffc060');box(mid-86+160*c.z/end,44,8,9,'#ffc060')
 }
 if(c.hit||Math.abs(c.x)>4.3)text(c.hit?'COLLISION':'SHOULDER',mid,114,20,'#ffdf8f','center')
}
