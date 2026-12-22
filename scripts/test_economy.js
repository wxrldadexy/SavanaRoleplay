"use strict";
const assert=require("node:assert/strict"),fs=require("node:fs"),vm=require("node:vm");
const nodes=new Map(),events={},sent=[],listeners={};
function element(){return {classList:{toggle(){}},hidden:true,disabled:false,value:"1",textContent:"",children:[],append(...x){this.children.push(...x)},replaceChildren(...x){this.children=x}}}
function get(id){if(!nodes.has(id))nodes.set(id,element());return nodes.get(id)}
const document={getElementById:get,createElement:element,addEventListener:(n,f)=>listeners[n]=f,activeElement:null};
vm.runInNewContext(fs.readFileSync("cef/savana/economy.js","utf8"),{document,window:{cef:{on:(n,f)=>events[n]=f,emit:(...a)=>sent.push(a)}},setInterval:()=>1,clearInterval(){},setTimeout:()=>1,clearTimeout(){}});
assert.equal(get("panel").hidden,true);assert.deepEqual(sent[0],["savana:ready",1]);
function snapshot(data){events["savana:economy"](JSON.stringify(data))}
snapshot({mode:1,rev:1,seconds:20,bank:1000,jobs:0,paydays:0});
assert.equal(get("panel").hidden,false);assert.equal(get("job-grid").children.length,6);
get("job-grid").children[3].onclick();assert.deepEqual(sent.at(-1),["savana:economyaction",1,3,1]);
let before=sent.length;get("job-grid").children[0].onclick();assert.equal(sent.length,before);
snapshot({mode:3,rev:2,name:"Kiosk",owner:0,mine:0,cash:0,fee:100,sale:15000,bank:20000});
assert.equal(get("buy-business").hidden,false);get("buy-business").onclick();assert.deepEqual(sent.at(-1),["savana:economyaction",2,0,2]);
snapshot({mode:3,rev:3,name:"Kiosk",owner:7,mine:1,cash:0,fee:100,sale:15000,bank:5000,preset:1,inside:0,locked:0});
assert.equal(get("manage").hidden,true);assert.equal(get("biz-operations").hidden,true);get("biz-lock").onclick();assert.deepEqual(sent.at(-1),["savana:economyaction",11,0,3]);
snapshot({mode:3,rev:4,name:"Kiosk",owner:7,mine:0,cash:0,fee:250,bank:1000,preset:1,inside:0,locked:1});
assert.equal(get("enter-business").disabled,true);assert.equal(get("manage").hidden,true);
snapshot({mode:3,rev:5,id:47,name:"New Market",owner:7,ownerName:"Kayra Test",mine:0,cash:12,fee:250,bank:1000,preset:1,inside:0,locked:0});
assert.equal(get("enter-business").textContent,"İçeri gir ($250)");get("enter-business").onclick();assert.deepEqual(sent.at(-1),["savana:economyaction",9,0,5]);
snapshot({mode:3,rev:6,id:47,name:"New Market",owner:7,mine:1,cash:500,fee:250,bank:1000,preset:1,inside:1,exitNear:0,locked:0});
assert.equal(get("exit-business").disabled,true);get("biz-operations").onclick();assert.equal(get("manage").hidden,false);assert.equal(get("biz-main").hidden,true);get("new-price").onfocus();assert.deepEqual(sent.at(-1),["savana:bizfocus",6]);get("new-price").value="99";get("new-price").oninput();let invalidCount=sent.length;get("set-price").onclick();assert.equal(sent.length,invalidCount);assert.match(get("notice").textContent,/100/);
get("new-price").value="500";get("new-price").oninput();snapshot({mode:3,rev:6,id:47,name:"New Market",owner:7,mine:1,cash:500,fee:250,bank:1000,preset:1,inside:1,exitNear:0,locked:0});assert.equal(get("new-price").value,"500");get("set-price").onclick();assert.deepEqual(sent.at(-1),["savana:economyaction",12,500,6]);
snapshot({mode:3,rev:7,id:47,name:"New Market",owner:7,mine:1,cash:500,fee:500,bank:1000,preset:1,inside:1,exitNear:1,locked:0});
assert.equal(get("notice").textContent,"Giriş ücreti kaydedildi.");get("biz-name").onfocus();assert.deepEqual(sent.at(-1),["savana:bizfocus",7]);get("biz-name").value="New Name";get("biz-name").oninput();snapshot({mode:3,rev:7,id:47,name:"New Market",owner:7,mine:1,cash:500,fee:500,bank:1000,preset:1,inside:1,exitNear:1,locked:0});assert.equal(get("biz-name").value,"New Name");get("biz-rename").onclick();assert.deepEqual(sent.at(-1),["savana:bizrename",7,"New Name"]);
snapshot({mode:3,rev:8,id:47,name:"New Name",owner:7,mine:1,cash:500,fee:500,bank:1000,preset:1,inside:1,exitNear:1,locked:0});assert.equal(get("notice").textContent,"İş yeri adı kaydedildi.");get("biz-back").onclick();get("exit-business").onclick();assert.deepEqual(sent.at(-1),["savana:economyaction",10,0,8]);
snapshot({mode:2,rev:9,seconds:3600,jobs:3,paydays:1,bank:1000});assert.equal(get("payday").textContent,"0 dk");assert.equal(get("completed").textContent,"3");get("close").onclick();get("close").onclick();assert.deepEqual(sent.at(-1),["savana:close",1]);
console.log("PASS: economy hidden until snapshot, all jobs, independent ownership, paid entrance, owner-only submenu, lock, fee, exit proximity, payday and one close");
