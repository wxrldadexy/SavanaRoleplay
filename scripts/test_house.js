"use strict";
const assert=require("node:assert/strict"),fs=require("node:fs"),vm=require("node:vm");
const html=fs.readFileSync("cef/savana/house.html","utf8"),js=fs.readFileSync("cef/savana/house.js","utf8");
const nodes=new Map(),events={},sent=[];
function node(id=""){
  return {id,hidden:false,disabled:false,dataset:{},children:[],classList:{toggle(){}},setAttribute(){},replaceChildren(){this.children=[]},appendChild(b){this.children.push(b)},prepend(b){this.children.unshift(b);nodes.set(b.id,b)},remove(){nodes.delete(this.id);const a=nodes.get("actions");a.children=a.children.filter(b=>b!==this)}};
}
for(const match of html.matchAll(/id="([^"]+)"([^>]*)>/g)){const n=node(match[1]);n.hidden=/\bhidden\b/.test(match[2]);nodes.set(n.id,n);}
const buttons=[...html.matchAll(/data-action="(\d+)"/g)].map(match=>{const n=node();n.dataset.action=match[1];return n;});
const context=vm.createContext({document:{getElementById:k=>nodes.get(k)||null,querySelectorAll:()=>buttons,createElement:()=>node(),addEventListener(){}},window:{cef:{on:(k,v)=>events[k]=v,emit:(...a)=>sent.push(a)}},setInterval:()=>1,clearInterval:()=>{}});
vm.runInContext(js,context);
const snap=owned=>events["savana:house"](JSON.stringify({id:1,price:5000,rent:0,owned,owner:owned,access:owned,locked:1,inside:0,rented:0,garage:0}));
assert.equal(nodes.get("house-panel").hidden,true);
events["savana:house"]('{"id":1}');
assert.equal(nodes.get("house-panel").hidden,true);
snap(1);
assert.equal(nodes.get("house-panel").hidden,false);
assert.equal(nodes.has("buy"),false);
vm.runInContext("send(1,true)",context);
assert.equal(sent.filter(a=>a[0]==="savana:houseaction").length,0);
snap(0);
assert.equal(nodes.has("buy"),true);
nodes.get("buy").onclick();
assert.equal(nodes.get("confirm").hidden,false);
snap(1);
assert.equal(nodes.has("buy"),false);
assert.equal(nodes.get("confirm").hidden,true);
nodes.get("yes").onclick();
assert.equal(sent.filter(a=>a[0]==="savana:houseaction").length,0);
snap(0);
nodes.get("buy").onclick();nodes.get("yes").onclick();
assert.deepEqual(sent.filter(a=>a[0]==="savana:houseaction"),[["savana:houseaction",1,0]]);
console.log("PASS: hidden until valid snapshot; purchase only for unsold houses; stale confirmation cancelled.");
const wardrobe=buttons.find(b=>b.dataset.action==="15");
for (const [inside,access] of [[0,1],[1,0],[1,1]]) {
  events["savana:house"](JSON.stringify({id:1,price:5000,owned:1,owner:0,inside,access}));
  assert.equal(wardrobe.hidden,!(inside&&access));
  let before=sent.length;
  wardrobe.onclick();
  assert.equal(sent.length-before,inside&&access);
}
assert.deepEqual(sent.at(-1),["savana:houseaction",15,0]);
console.log("PASS: wardrobe only inside a house with access.");


events["savana:house"](JSON.stringify({id:1,price:5000,owned:1,owner:1,inside:1,access:1,exitNear:0,rent:900}));
assert.equal(nodes.get("owner").hidden,false);
assert.equal(nodes.get("house-exterior-operations").hidden,true);
const door=buttons.find(b=>b.dataset.action==="16");assert.equal(door.hidden,false);door.onclick();nodes.get("yes").onclick();assert.deepEqual(sent.at(-1),["savana:houseaction",16,0]);
assert.equal(buttons.find(b=>b.dataset.action==="3").disabled,true);
events["savana:house"](JSON.stringify({id:1,price:5000,owned:1,owner:1,inside:1,access:1,exitNear:1,rent:900}));
assert.equal(buttons.find(b=>b.dataset.action==="3").disabled,false);
assert.equal(nodes.get("house-interior-rent").hidden,false);nodes.get("rent").value="900";buttons.find(b=>b.dataset.action==="5").onclick();assert.deepEqual(sent.at(-1),["savana:houseaction",5,900]);console.log("PASS: rental price inside only; exit requires doorway proximity.");

const reset=buttons.find(b=>b.dataset.action==="18");
snap(1);assert.equal(reset.hidden,true);let beforeReset=sent.length;reset.onclick();assert.equal(sent.length,beforeReset);
events["savana:house"](JSON.stringify({id:1,price:5000,owned:1,owner:1,inside:1,access:1,rent:900}));assert.equal(reset.hidden,false);reset.onclick();nodes.get("yes").onclick();assert.deepEqual(sent.at(-1),["savana:houseaction",18,0]);
console.log("PASS: key reset only inside owned house.");

assert.equal(buttons.some(b=>b.dataset.action==="17"),false);const previous=sent.length;vm.runInContext("send(17,true)",context);assert.equal(sent.length,previous);console.log("PASS: default door reset removed and legacy action blocked.");
