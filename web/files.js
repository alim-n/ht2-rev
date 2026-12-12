// Only inspect resource data. Never execute code from the selected folder.
function titleBitmap(buffer){
 const v=new DataView(buffer),u=p=>v.getUint32(p,true),s=p=>v.getUint16(p,true);
 const pe=u(60);
 if(s(0)!==0x5a4d||u(pe)!==0x4550||s(pe+24)!==0x10b)throw Error('Expected a 32-bit PE executable.');
 const sections=pe+24+s(pe+20),baseRva=u(pe+24+112);
 function offset(rva){
  for(let i=0;i<s(pe+6);i++){
   const p=sections+i*40,delta=rva-u(p+12);
   if(delta>=0&&delta<u(p+16))return u(p+20)+delta
  }
  throw Error('Missing resource section.')
 }
 const root=offset(baseRva);
 function entries(pos){
  const n=s(pos+12)+s(pos+14);
  if(n>8192)throw Error('Invalid resource count.');
  return Array.from({length:n},(_,i)=>{
   let a=pos+16+i*8,r=u(a+4);
   return {id:u(a),dir:!!(r>>>31),at:root+(r&0x7fffffff)}
  })
 }
 const type=entries(root).find(e=>e.id===2&&e.dir);
 if(!type)return null;
 let best=null;
 for(const name of entries(type.at)){
  if(!name.dir)continue;
  const lang=entries(name.at).find(e=>!e.dir);
  if(!lang)continue;
  const p=offset(u(lang.at)),n=u(lang.at+4);
  if(n<40||n>16*1024*1024||p+n>buffer.byteLength||u(p)!==40)continue;
  const w=u(p+4),h=Math.abs(v.getInt32(p+8,true)),bits=s(p+14);
  if(!w||!h||w>4096||h>4096||![1,4,8,16,24,32].includes(bits)||![0,3].includes(u(p+16)))continue;
  const colors=u(p+32)||(bits<=8?1<<bits:0);
  const start=40+colors*4+(u(p+16)===3?12:0);
  if(start+Math.ceil(w*bits/32)*4*h>n)continue;
  if(!best||best.area<w*h)best={p,n,start,area:w*h}
 }
 if(!best)return null;
 const {p,n,start}=best,header=new DataView(new ArrayBuffer(14));
 header.setUint16(0,0x4d42,true);header.setUint32(2,n+14,true);header.setUint32(10,start+14,true);
 return new Blob([header.buffer,buffer.slice(p,p+n)],{type:'image/bmp'})
}
let objectUrl;
$('dir').onchange=async e=>{
 const files=Array.from(e.target.files),img=document.querySelector('#garage img');
 img.hidden=true;if(objectUrl)URL.revokeObjectURL(objectUrl);
 browseClusters(files);
 const info=$('info'),exe=files.find(f=>/^king\.exe$/i.test(f.name));
 const count=ext=>files.filter(f=>f.name.toLowerCase().endsWith(ext)).length;
 const summary=count('.b3d')+' B3D files · '+count('.res')+' RES files. ';
 info.textContent=summary;
 if(!exe){info.textContent+='king.exe was not found.';return}
 try{
  if(exe.size>64*1024*1024)throw Error('Executable exceeds the 64 MiB inspection limit.');
  const bmp=titleBitmap(await exe.arrayBuffer());
  if(!bmp)throw Error('No supported bitmap found.');
  img.src=objectUrl=URL.createObjectURL(bmp);await img.decode();img.hidden=false;
  info.textContent+='Largest supported bitmap from king.exe shown below.'
 }catch(err){info.textContent+=err.message}
};

// Cluster_ReadFile in src/engine/clusters.cpp uses 32-bit word offsets
// and fixed 32-byte names. Fetch only the ranges needed for inspection.
async function inspectCluster(file){
 const read=async(start,n)=>{
  if(start<0||start+n>file.size)throw Error('Truncated B3D file');
  return new DataView(await file.slice(start,start+n).arrayBuffer())
 };
 const header=await read(0,24);
 const names=4*header.getUint32(8,true),nodes=4*header.getUint32(16,true);
 if(nodes&&(await read(nodes,4)).getUint32(0,true)!==111)throw Error('Bad B3D node marker');
 if(!names)return 'No name table';
 const count=(await read(names,4)).getUint32(0,true);
 if(names+4+count*32>file.size)throw Error('Truncated B3D name table');
 const list=[],decoder=new TextDecoder('windows-1251');
 const bytes=await read(names+4,32*Math.min(count,5));
 for(let i=0;i<bytes.byteLength;i+=32){
  const data=new Uint8Array(bytes.buffer,i,32),zero=data.indexOf(0);
  list.push(decoder.decode(zero===-1?data:data.subarray(0,zero)))
 }
 return count+' names · '+list.join(', ')
}
function browseClusters(files){
 const select=$('clusters'),detail=$('detail');
 select.innerHTML='';detail.textContent='';
 const clusters=files.filter(f=>/\.b3d$/i.test(f.name));
 select.hidden=!clusters.length;
 for(const f of clusters)select.add(new Option(f.webkitRelativePath||f.name));
 select.onchange=async()=>{
  const f=clusters[select.selectedIndex];
  try{const names=await inspectCluster(f);if(f===clusters[select.selectedIndex])detail.textContent=names}
  catch(err){detail.textContent=err.message}
 };
 if(clusters.length)select.onchange()
}
