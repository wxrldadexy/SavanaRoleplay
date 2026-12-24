"use strict";
const assert=require("node:assert/strict"),fs=require("node:fs"),vm=require("node:vm");
const nodes=new Map(),handlers={},events=[];
function element(){
 const node={children:[],dataset:{},classList:{toggle(){}},hidden:false,disabled:false,value:"0",textContent:"",append(...items){this.children.push(...items)},replaceChildren(...items){this.children=items}};
 Object.defineProperty(node,"lastElementChild",{get(){return this.children.at(-1)}});
 return node;
}
function get(id){if(!nodes.has(id))nodes.set(id,element());return nodes.get(id)}
const nav=["calls","patients","personnel"].map(page=>{const item=element();item.dataset.page=page;return item});
get("duty-state").children.push(element());
const bridge={on:(name,fn)=>handlers[name]=fn,emit:(...args)=>events.push(args)};
const document={getElementById:get,createElement:element,querySelectorAll:()=>nav,addEventListener(){}};
vm.runInNewContext(fs.readFileSync("cef/savana/mdt.js","utf8"),{document,window:{cef:bridge},setInterval:()=>1,clearInterval(){},setTimeout:()=>1,clearTimeout(){}});
assert.deepEqual(events[0],["savana:ready",1]);
const revision=7;
handlers["savana:faction"](JSON.stringify({id:2,rank:3,medical:1,duty:1,rev:revision,members:[{id:8,name:"Aylin Yılmaz",rank:3}],ems:{seconds:3900,cases:2}}));
handlers["savana:mdtcalls"](JSON.stringify({calls:[{id:17,kind:1,age:95,target:8,zone:"Market"}]}));
assert.equal(get("page-title").textContent,"Aktif çağrılar",get("notice").textContent);
assert.equal(get("call-count").textContent,"1");
assert.equal(get("personnel").children[0].children[1].children[0].textContent,"Aylin Yılmaz");
const accept=get("calls").children[0].children[3].children[1];
assert.equal(accept.disabled,false);
accept.onclick();
assert.deepEqual(events.at(-1),["savana:mdtaction",1,17]);
handlers["savana:notice"]("Çağrı kabul edildi.");
nav.find(item=>item.dataset.page==="patients").onclick();
get("patient-id").value="8";get("treatment-type").value="3";
get("offer-treatment").onclick();
assert.deepEqual(events.at(-1),["savana:factionaction",41,8,3,0,revision,""]);
handlers["savana:notice"]("Hasta onayı bekleniyor.");
get("patient-history").onclick();
assert.deepEqual(events.at(-1),["savana:factionaction",43,8,0,0,revision,""]);
console.log("PASS: MDT live data, dispatch acceptance, treatment and patient-history events.");
