const vm=require('vm'),fs=require('fs'),assert=require('assert');
const noop=()=>{};const gradient={addColorStop:noop};const ctx=new Proxy({}, {get:(o,k)=>k==='createLinearGradient'||k==='createRadialGradient'?()=>gradient:k in o?o[k]:noop});
class Node{
 constructor(id){this.id=id;this.textContent='';this.hidden=false;this.children=[];this.style={setProperty(k,v){this[k]=v}};this.dataset={};this.handlers={};this._classes=new Set();this.classList={contains:x=>this._classes.has(x),add:x=>this._classes.add(x),remove:x=>this._classes.delete(x),toggle:(x,on)=>on?this._classes.add(x):this._classes.delete(x)}}
 addEventListener(event,fn){this.handlers[event]=fn} append(...n){this.children.push(...n)}replaceChildren(){this.children=[]}setAttribute(){}hasPointerCapture(){return true}setPointerCapture(){}releasePointerCapture(){}
}
const html=fs.readFileSync('cef/savana/gallery.html','utf8');
const ids=[...html.matchAll(/\bid="([^"]+)"/g)].map(x=>x[1]);assert.equal(ids.length,new Set(ids).size);
const nodes=Object.fromEntries(ids.map(id=>[id,new Node(id)]));nodes['paint-editor'].hidden=true;const body=new Node();body.classList.add('gallery');
const showroom=new Node(),cats=[0,1,2,3].map(n=>{let v=new Node();v.dataset.cat=String(n);return v});
const modelEvents=[];const viewer={set:(...a)=>modelEvents.push(["set",...a]),turn:(...a)=>modelEvents.push(["turn",...a]),zoom:(...a)=>modelEvents.push(["zoom",...a])};
const doc={body,getElementById:n=>nodes[n],querySelector:()=>showroom,querySelectorAll:q=>q==='[data-cat]'?cats:[],createElement:()=>new Node(),addEventListener:noop};

const sent=[],events={};let state={mode:4,selected:0,color:0,heading:125,revision:1,cash:100000,bank:100000};
const cef={on:(event,fn)=>events[event]=fn,emit:(...args)=>sent.push(args)};
const c=vm.createContext({window:{cef,SavanaGalleryModel:viewer,innerWidth:1920,innerHeight:1080},document:doc,devicePixelRatio:1,addEventListener:noop,console,setInterval:()=>1,clearInterval:noop,setTimeout:()=>1,clearTimeout:noop});
for(const file of ['gallery-palette','gallery-orbit','vehicle'])vm.runInContext(fs.readFileSync('cef/savana/'+file+'.js','utf8'),c);
function snap(patch={}){Object.assign(state,patch);events['savana:vehicle'](JSON.stringify(state))}
assert.deepEqual(sent[0],['savana:ready',1]);snap();
assert.deepEqual(modelEvents.at(-1),['set',0,paletteColor(0),125]);
function paletteColor(i){return c.window.SavanaVehiclePalette[i]}
nodes['zoom-in'].onclick();assert.deepEqual(modelEvents.at(-1),['zoom',.1]);
assert.equal(nodes.models.children.length,6);assert.equal(nodes.colors.children.length,6);
nodes.models.children[3].onclick();assert.deepEqual(sent.at(-1),['savana:vehselect',3,0,1]);snap({selected:3,revision:2});
assert.equal(nodes.name.textContent,'Rancher');nodes.colors.children[2].onclick();assert.deepEqual(sent.at(-1),['savana:vehselect',3,3,2]);snap({color:3,revision:3});
nodes['custom-paint'].onclick();assert.equal(nodes['paint-editor'].hidden,false);
nodes['paint-hex'].value='#FF0000';nodes['paint-hex'].handlers.change();
const selected=sent.at(-1)[2],palette=c.window.SavanaVehiclePalette;
assert.equal(palette.length,256);assert.ok(selected>=0&&selected<=255);
assert.equal(sent.at(-1)[0],'savana:vehselect');assert.equal(nodes.buy.disabled,true);snap({color:selected,revision:4});
assert.equal(nodes['paint-sample'].style.background,palette[selected]);nodes['paint-done'].onclick();assert.equal(nodes['paint-editor'].hidden,true);
nodes['rotate-left'].onclick();assert.equal(nodes.angle.textContent,'110°');assert.deepEqual(sent.at(-1),['savana:vehorbit',110,4]);
nodes.cashpay.onclick();nodes.buy.onclick();assert.deepEqual(sent.at(-1),['savana:vehbuy',0,4]);
snap({revision:5,heading:110});nodes.test.onclick();assert.deepEqual(sent.at(-1),['savana:vehtest',5]);
nodes.close.onclick();assert.deepEqual(sent.at(-1),['savana:close',1]);
console.log('PASS: actual gallery bridge, native color palette, GLB preview interface and 360 rotation, revision-aware selection, buy/test/close.');
