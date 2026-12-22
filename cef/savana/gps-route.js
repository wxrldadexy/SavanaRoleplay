/* Original A* routing on imported, actual road-network data. No straight-line fallback. */
(()=>{"use strict";
class Heap{
 constructor(){this.a=[]}push(id,p){let a=this.a,k=a.length;a.push([id,p]);while(k){let q=(k-1)>>1;if(a[q][1]<=p)break;a[k]=a[q];k=q}a[k]=[id,p]}pop(){let a=this.a,x=a[0],last=a.pop();if(a.length){let i=0;while(i*2+1<a.length){let c=i*2+1;if(c+1<a.length&&a[c+1][1]<a[c][1])c++;if(last[1]<=a[c][1])break;a[i]=a[c];i=c}a[i]=last}return x}get length(){return this.a.length}}
const dist=(a,b)=>Math.hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2]);
function validate(g){if(g?.version!==1||!Array.isArray(g.nodes)||g.nodes.length<2||g.nodes.length>100000)throw Error("Yol ağı yok");const n=g.nodes.length;for(const a of g.nodes){if(!Array.isArray(a)||a.length!==4||!a.slice(0,3).every(v=>Number.isFinite(v)&&Math.abs(v)<=6000)||!Array.isArray(a[3])||a[3].length>16||a[3].some(x=>!Number.isInteger(x)||x<0||x>=n))throw Error("Yol ağı geçersiz");}return g.nodes}
function nearest(nodes,p,allow){let best=-1,d=Infinity;for(let i=0;i<nodes.length;i++){if(allow&&!allow(i))continue;const n=nodes[i],v=(n[0]-p[0])**2+(n[1]-p[1])**2+(p[2]===-9999?0:(n[2]-p[2])**2*2);if(v<d){d=v;best=i}}return d<=180**2?best:-1}
function route(nodes,from,to){
 const a=nearest(nodes,from,i=>nodes[i][3].length>0),b=nearest(nodes,to);if(a<0||b<0)return [];
 const n=nodes.length,g=new Float64Array(n).fill(Infinity),prev=new Int32Array(n).fill(-1),closed=new Uint8Array(n),heap=new Heap();g[a]=0;heap.push(a,dist(nodes[a],nodes[b]));
 while(heap.length){let [u]=heap.pop();if(closed[u])continue;if(u===b){const path=[];for(let i=b;i>=0;i=prev[i]){path.push(nodes[i].slice(0,3));if(i===a)return path.reverse()}return []}closed[u]=1;for(const v of nodes[u][3]){if(closed[v])continue;const cost=g[u]+dist(nodes[u],nodes[v]);if(cost<g[v]){g[v]=cost;prev[v]=u;heap.push(v,cost+dist(nodes[v],nodes[b]))}}}return [];
}
function dots(path,from,spacing=12,max=32){
 if(path.length<2)return [];let best=Infinity,index=0,start=path[0];
 for(let i=0;i<path.length-1;i++){const a=path[i],b=path[i+1],dx=b[0]-a[0],dy=b[1]-a[1],dz=b[2]-a[2],l=dx*dx+dy*dy+dz*dz,t=l?Math.max(0,Math.min(1,((from[0]-a[0])*dx+(from[1]-a[1])*dy+(from[2]-a[2])*dz)/l)):0,p=[a[0]+dx*t,a[1]+dy*t,a[2]+dz*t],d=dist(p,from);if(d<best){best=d;index=i;start=p}}
 if(best>100)return [];let out=[],carry=spacing/2;
 for(let i=index;i<path.length-1&&out.length<max;i++){const a=i===index?start:path[i],b=path[i+1],l=dist(a,b);if(l<.01)continue;let p=carry;
  while(p<=l&&out.length<max){const t=p/l;out.push([Math.round(a[0]+(b[0]-a[0])*t),Math.round(a[1]+(b[1]-a[1])*t)]);p+=spacing}carry=p-l;
  // A bend receives a point at the actual road node, not a diagonal connector.
  if(i+2<path.length&&out.length<max&&l>2){const c=path[i+2],u=[b[0]-a[0],b[1]-a[1]],v=[c[0]-b[0],c[1]-b[1]],cos=(u[0]*v[0]+u[1]*v[1])/(Math.hypot(...u)*Math.hypot(...v)||1);if(cos<.6){const q=[Math.round(b[0]),Math.round(b[1])];if(!out.length||Math.hypot(q[0]-out.at(-1)[0],q[1]-out.at(-1)[1])>3)out.push(q);carry=spacing}}
 }return out;
}
if(typeof module==="object"&&module.exports){module.exports={validate,route,dots};return}
let graphPromise=null,latest=0;
function graph(){return graphPromise??=(fetch("gps-roads.json").then(r=>{if(!r.ok)throw Error("Yol verisi kurulmadı");return r.json()}).then(validate).catch(()=>null))}
window.SavanaRoute={async update(token,x,y,z,tx,ty,tz){const request=++latest,nodes=await graph();if(request!==latest||!nodes)return;const path=route(nodes,[x,y,z],[tx,ty,tz]),points=dots(path,[x,y,z]);if(request===latest&&window.cef)window.cef.emit("savana:gpsroute",token,points.flat().join(","));},clear(){latest++}};
})();
