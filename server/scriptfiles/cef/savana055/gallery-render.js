/* CEF-native preview: generic procedural geometry, without moving the
   player or rendering proprietary GTA model assets. */
(function(){
const cv=document.getElementById("game-scene"),ctx=cv.getContext("2d");
const state={selected:0,heading:125,paint:"#000000"};
let W=1,H=1,D=1;
const add=(a,b)=>a.map((v,i)=>v+b[i]),sub=(a,b)=>a.map((v,i)=>v-b[i]),mul=(a,k)=>a.map(v=>v*k),dot=(a,b)=>a.reduce((v,x,i)=>v+x*b[i],0);
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
const unit=a=>mul(a,1/Math.hypot(...a));
const hexRgb=x=>[parseInt(x.slice(1,3),16),parseInt(x.slice(3,5),16),parseInt(x.slice(5,7),16)];
const shade=(x,k)=>"rgb("+hexRgb(x).map(c=>Math.round(Math.max(0,Math.min(255,c*k+8)))).join(",")+")";
function resize(){D=Math.min(devicePixelRatio||1,2);W=Math.max(1,cv.clientWidth);H=Math.max(1,cv.clientHeight);cv.width=Math.round(W*D);cv.height=Math.round(H*D);ctx.setTransform(D,0,0,D,0,0);draw()}
function updateAngle(){const node=document.getElementById("angle");if(node)node.textContent=Math.round(state.heading)+"°"}
function draw(){
 updateAngle();
 ctx.clearRect(0,0,W,H);
 const a=state.heading*Math.PI/180;
 const camera=[Math.sin(a)*10.7,3.6,Math.cos(a)*10.7],target=[0,0.75,0];
 const forward=unit(sub(target,camera)),right=unit(cross(forward,[0,1,0])),up=cross(right,forward);
 const focal=Math.min(H*1.65,W*1.12), center=[W*.5,H*.51];
 const project=p=>{let q=sub(p,camera),z=dot(q,forward);if(z<0.15)return null;return [center[0]+dot(q,right)*focal/z,center[1]-dot(q,up)*focal/z,z]};
 const faces=[];
 function face(ps,color,stroke=null){let v=ps.map(project);if(v.some(p=>!p))return;faces.push({v,color,stroke,z:v.reduce((n,p)=>n+p[2],0)/v.length})}
 function paint(f){ctx.beginPath();f.v.forEach((p,i)=>i?ctx.lineTo(p[0],p[1]):ctx.moveTo(p[0],p[1]));ctx.closePath();ctx.fillStyle=f.color;ctx.fill();if(f.stroke){ctx.strokeStyle=f.stroke;ctx.lineWidth=.65;ctx.stroke()}}
 function room(){
  ctx.fillStyle="#303536";ctx.fillRect(0,0,W,H);
  // Representative neutral modular showroom backdrop.
  let horizon=H*.35;
  const wall=ctx.createLinearGradient(0,0,0,horizon+H*.25);wall.addColorStop(0,"#252a2d");wall.addColorStop(.72,"#414849");wall.addColorStop(1,"#505758");ctx.fillStyle=wall;ctx.fillRect(0,0,W,H*.66);
  const floor=ctx.createLinearGradient(0,H*.49,0,H);floor.addColorStop(0,"#555d5d");floor.addColorStop(1,"#343c3e");ctx.fillStyle=floor;ctx.fillRect(0,H*.51,W,H*.49);
  const offset=((state.heading/90)%1)*W*.17;
  ctx.strokeStyle="#1b1c1c80";ctx.lineWidth=1.4;
  for(let x=-W*.15+offset;x<W*1.2;x+=W*.16){ctx.beginPath();ctx.moveTo(x,0);ctx.lineTo(x,H*.51);ctx.stroke()}
  ctx.fillStyle="#9f83513b";ctx.fillRect(W*.19-offset,0,W*.025,H*.51);ctx.fillRect(W*.76-offset,0,W*.025,H*.51);
  ctx.fillStyle="#e7d7b28c";ctx.fillRect(0,H*.105,W,Math.max(2,H*.007));
  ctx.strokeStyle="#25282466";ctx.lineWidth=1;
  for(let y=H*.54;y<H;y+=Math.pow((y-H*.5)/H+.12,1.2)*H*.15+6){ctx.beginPath();ctx.moveTo(0,y);ctx.lineTo(W,y);ctx.stroke()}
  for(let i=-9;i<=9;i++){ctx.beginPath();ctx.moveTo(W*.5+i*W*.035,H*.51);ctx.lineTo(W*.5+i*W*.19,H);ctx.stroke()}
  const glow=ctx.createRadialGradient(W*.5,H*.49,H*.06,W*.5,H*.49,H*.43);glow.addColorStop(0,"#c8b7811b");glow.addColorStop(1,"#0000");ctx.fillStyle=glow;ctx.fillRect(0,0,W,H);
 }
 room();
 const style=state.selected===3?"suv":state.selected>=4?"sport":"sedan";
 const body=state.paint;
 const length=[2.20,2.38,2.48,2.30,2.30,2.16][state.selected],width=[.90,.96,.97,1.03,.99,1.01][state.selected],height=[1.40,1.48,1.44,1.73,1.31,1.24][state.selected];
 // A generic, stylized car, with adjustable dimensions by category.
 function box(x1,x2,y1,y2,z1,z2,base){
  face([[x1,y2,z1],[x2,y2,z1],[x2,y2,z2],[x1,y2,z2]],shade(base,1.57));
  face([[x1,y1,z1],[x2,y1,z1],[x2,y2,z1],[x1,y2,z1]],shade(base,.87));
  face([[x2,y1,z1],[x2,y1,z2],[x2,y2,z2],[x2,y2,z1]],shade(base,1.0));
  face([[x1,y1,z2],[x1,y1,z1],[x1,y2,z1],[x1,y2,z2]],shade(base,1.13));
  face([[x1,y1,z2],[x2,y1,z2],[x2,y2,z2],[x1,y2,z2]],shade(base,.9));
 }
 const wheelR=style==="suv"?.42:.35, wheelY=wheelR;
 // Soft contact shadow (canvas gradient).
 let sh=project([0,0,0]);if(sh){ctx.save();ctx.translate(sh[0],sh[1]+4);ctx.scale(1,.26);const g=ctx.createRadialGradient(0,0,10,0,0,H*.25);g.addColorStop(0,"#0009");g.addColorStop(1,"#0000");ctx.fillStyle=g;ctx.fillRect(-H*.25,-H*.25,H*.5,H*.5);ctx.restore()}
 function wheel(x,z){
  const n=24,inner=x+(x<0?.13:-.13),outer=x+(x<0?-.065:.065);
  const ring=(xx,r,i)=>[xx,wheelY+Math.cos(i/n*2*Math.PI)*r,z+Math.sin(i/n*2*Math.PI)*r];
  for(let i=0;i<n;i++){face([ring(inner,wheelR,i),ring(outer,wheelR,i),ring(outer,wheelR,(i+1)%n),ring(inner,wheelR,(i+1)%n)],shade("#161717",.85+Math.abs(Math.cos(i/n*Math.PI*2))*.6))}
  face(Array.from({length:n},(_,i)=>ring(outer,wheelR*.91,i)),"#181918");
  face(Array.from({length:n},(_,i)=>ring(outer+(x<0?-.003:.003),wheelR*.60,i)),"#7c7e79");
  face(Array.from({length:n},(_,i)=>ring(outer+(x<0?-.007:.007),wheelR*.45,i)),"#2c2c2a");
  for(let i=0;i<6;i++){let k=i*n/6;face([ring(outer+(x<0?-.01:.01),wheelR*.48,k),ring(outer+(x<0?-.01:.01),wheelR*.58,k+1.3),ring(outer+(x<0?-.01:.01),wheelR*.16,k+2),ring(outer+(x<0?-.01:.01),wheelR*.16,k-.3)],"#94958f")}
 }
 for(let x of [-width,width])for(let z of [-length*.63,length*.64])wheel(x,z);
 const ybase=style==="suv"?.55:.40,yhood=style==="suv"?1.02:.88;
 box(-width,width,ybase,yhood,-length,length,body);
 box(-width*.98,width*.98,ybase-.05,ybase+.12,-length-.06,-length+.02,"#252624");
 box(-width*.98,width*.98,ybase-.05,ybase+.12,length-.02,length+.06,"#252624");
 const zfront=style==="suv"?.9:.65,zrear=style==="suv"?-1.33:-.93,roofW=width*.72,roofZ1=zrear+(style==="suv"?.04:.36),roofZ2=zfront-.32;
 const A=[-width*.90,yhood,zrear],B=[width*.90,yhood,zrear],C=[width*.90,yhood,zfront],E=[-width*.90,yhood,zfront],a1=[-roofW,height,roofZ1],b1=[roofW,height,roofZ1],c1=[roofW,height,roofZ2],e1=[-roofW,height,roofZ2];
 face([A,B,b1,a1],"#263337","#666967");face([E,C,c1,e1],"#314246","#666967");
 face([A,E,e1,a1],"#263437",shade(body,1.25));face([B,C,c1,b1],"#303d3f",shade(body,1.25));
 face([a1,b1,c1,e1],shade(body,1.78));
 for(const x of [-width*.91,width*.91]){const q=x*.84;face([[x,yhood+.015,-.2],[x,yhood+.015,-.11],[q,height,-.11],[q,height,-.2]],shade(body,1.3))}
 const front=length+.012,back=-length-.012;
 for(const x of [-width*.75,width*.75]){
  face([[x-.19,yhood-.23,front],[x+.19,yhood-.23,front],[x+.19,yhood-.045,front],[x-.19,yhood-.045,front]],"#e3dfcc","#5a5b55");
  face([[x-.2,yhood-.23,back],[x+.2,yhood-.23,back],[x+.2,yhood-.035,back],[x-.2,yhood-.035,back]],"#a1292a","#4a2525")
 }
 face([[-.39,yhood-.24,front],[.39,yhood-.24,front],[.39,yhood-.09,front],[-.39,yhood-.09,front]],"#171817","#777974");
 face([[-.20,ybase+.12,back],[.20,ybase+.12,back],[.20,ybase+.22,back],[-.20,ybase+.22,back]],"#d1d0bf");
 for(const x of [-width,width]){const side=x+(x<0?-.005:.005);for(const z of [-.58,.37])face([[side,yhood-.12,z-.12],[side,yhood-.12,z+.12],[side,yhood-.085,z+.12],[side,yhood-.085,z-.12]],"#777971")}
 faces.sort((a,b)=>b.z-a.z).forEach(paint);
}
window.SavanaGallery3D={set(model,paint,heading){state.selected=model;state.paint=/^#[0-9a-f]{6}$/i.test(paint)?paint:"#000000";state.heading=heading;document.getElementById("angle").textContent=heading+"°";draw();},turn(heading){state.heading=heading;document.getElementById("angle").textContent=heading+"°";draw();}};
addEventListener("resize",resize);if(typeof ResizeObserver!=="undefined")new ResizeObserver(resize).observe(cv.parentElement);resize();
})();
