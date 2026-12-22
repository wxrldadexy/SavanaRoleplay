const assert=require("node:assert/strict");
const fs=require("node:fs"),vm=require("node:vm"),path=require("node:path");
class Node{
 constructor(tag){this.tag=tag;this.children=[];this.dataset={};this.style={};this.hidden=false;this.className="";this.textContent="";}
 append(...nodes){for(const n of nodes){n.remove();this.children.push(n);n.parent=this;}}
 remove(){if(this.parent){this.parent.children=this.parent.children.filter(n=>n!==this);this.parent=null;}}
 querySelector(selector){const test=selector[0]==="."?n=>n.className===selector.slice(1):n=>selector==='[data-id="'+n.dataset.id+'"]';for(const n of this.children){if(test(n))return n;const found=n.querySelector(selector);if(found)return found}return null;}
}
const host=new Node("section");
const window={},context={window,document:{getElementById:()=>host,createElement:tag=>new Node(tag),createTextNode:s=>Object.assign(new Node("#text"),{textContent:s})},setInterval:()=>0,Date,JSON,Number,Map,Array,Math};
vm.runInNewContext(fs.readFileSync(path.join(__dirname,"../cef/savana/dispatch.js"),"utf8"),context);
const d=window.SavanaDispatch;
assert.equal(d.ageText(0),"Az önce");assert.equal(d.ageText(120),"2 dakika önce");assert.equal(d.ageText(3620),"1 saat önce");
d.receive(JSON.stringify([{id:7,kind:1,age:1,zone:"All Saints"},{id:6,kind:2,age:120,zone:"Idlewood"}]));
assert.equal(host.children.length,2);assert.equal(host.children[0].dataset.id,"7");assert.equal(host.children[1].querySelector(".dispatch-key").hidden,true);assert.equal(host.hidden,false);assert.equal(host.children[1].querySelector(".dispatch-age").textContent,"2 dakika önce");
d.phone(2);assert.equal(host.hidden,true);d.phone(0);assert.equal(host.hidden,false);d.modal(true);assert.equal(host.hidden,true);d.modal(false);
d.receive(JSON.stringify([{id:6,kind:2,age:121,zone:"Idlewood"}]));assert.equal(host.children.length,1);assert.equal(host.children[0].querySelector(".dispatch-key").hidden,false);d.receive("[]");assert.equal(host.hidden,true);
console.log("Dispatch UI tests passed");
