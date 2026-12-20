"use strict";
const assert=require("node:assert/strict"),fs=require("node:fs"),vm=require("node:vm");
const nodes=new Map(),events={},sent=[],listeners={};
function element(){return {hidden:true,disabled:false,value:"1",textContent:"",children:[],append(...x){this.children.push(...x)},replaceChildren(...x){this.children=x}}}
function get(id){if(!nodes.has(id))nodes.set(id,element());return nodes.get(id)}
const document={getElementById:get,createElement:element,addEventListener:(n,f)=>listeners[n]=f,activeElement:null};
vm.runInNewContext(fs.readFileSync("cef/savana/economy.js","utf8"),{document,window:{cef:{on:(n,f)=>events[n]=f,emit:(...a)=>sent.push(a)}},setInterval:()=>1,clearInterval(){},setTimeout:()=>1,clearTimeout(){}});
assert.equal(get("panel").hidden,true);assert.deepEqual(sent[0],["savana:ready",1]);
function snapshot(data){events["savana:economy"](JSON.stringify(data))}
snapshot({mode:1,rev:1,seconds:20,bank:1000,jobs:0,paydays:0});
assert.equal(get("panel").hidden,false);assert.equal(get("job-grid").children.length,6);
get("job-grid").children[3].onclick();assert.deepEqual(sent.at(-1),["savana:economyaction",1,3,1]);
let before=sent.length;get("job-grid").children[0].onclick();assert.equal(sent.length,before);
snapshot({mode:3,rev:2,name:"Kiosk",item:0,owner:0,mine:0,cash:0,stock:0,price:15,sale:15000,cost:6,bank:20000});
assert.equal(get("purchase").hidden,false);assert.equal(get("customer").hidden,true);get("buy-business").onclick();assert.deepEqual(sent.at(-1),["savana:economyaction",2,0,2]);
snapshot({mode:3,rev:3,name:"Kiosk",item:0,owner:7,mine:1,cash:0,stock:0,price:15,sale:15000,cost:6,bank:5000});
assert.equal(get("manage").hidden,false);get("restock-count").value="10";get("restock").onclick();assert.deepEqual(sent.at(-1),["savana:economyaction",3,10,3]);
snapshot({mode:3,rev:4,name:"Kiosk",item:0,owner:7,mine:0,cash:0,stock:10,price:15,sale:15000,cost:6,bank:1000});
assert.equal(get("manage").hidden,true);assert.equal(get("customer").hidden,false);get("quantity").value="2";get("buy").onclick();assert.deepEqual(sent.at(-1),["savana:economyaction",7,2,4]);
snapshot({mode:3,rev:5,id:47,name:"New Market",item:1,owner:7,ownerName:"Kayra Test",mine:0,cash:12,stock:10,price:20,sale:25000,cost:10,bank:1000,preset:1,inside:0});
assert.equal(get("ownership").textContent,"Kayra Test");assert.equal(get("enter-business").hidden,false);get("enter-business").onclick();assert.deepEqual(sent.at(-1),["savana:economyaction",9,0,5]);
snapshot({mode:3,rev:6,id:47,name:"New Market",item:1,owner:7,mine:1,cash:0,stock:10,price:20,sale:25000,cost:10,bank:1000,preset:1,inside:1});
assert.equal(get("enter-business").hidden,true);assert.equal(get("exit-business").hidden,false);assert.equal(get("sell").disabled,true);get("exit-business").onclick();assert.deepEqual(sent.at(-1),["savana:economyaction",10,0,6]);
snapshot({mode:2,rev:7,seconds:3600,jobs:3,paydays:1,bank:1000});assert.equal(get("payday").textContent,"0 dk");assert.equal(get("completed").textContent,"3");get("close").onclick();get("close").onclick();assert.deepEqual(sent.at(-1),["savana:close",1]);
console.log("PASS: economy hidden until snapshot, all jobs, independent ownership, restock, shopping, payday and one close");
