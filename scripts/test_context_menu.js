"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const vm = require("node:vm");
function run(page) {
  const elements = new Map(), listeners = [], handlers = new Map(), sent=[];
  function element() {
    const node={ children:[], style:{}, value:"", hidden:true, offsetWidth:150, offsetHeight:90, className:"", attributes:{},
      append(...items){this.children.push(...items);}, replaceChildren(...items){this.children=items;},
      contains(target){return target===this||this.children.includes(target);},
      focus(){}, setAttribute(name,value){this.attributes[name]=value} };
    node.classList={
      contains(name){return node.className.split(" ").includes(name)},
      add(name){if(!this.contains(name))node.className=(node.className+" "+name).trim()},
      remove(name){node.className=node.className.split(" ").filter(c=>c!==name).join(" ")},
      toggle(name,on){if(on)this.add(name);else this.remove(name)}
    };
    return node;
  }
  const get = id => { if(!elements.has(id)) elements.set(id,element()); return elements.get(id); };
  const document = {getElementById:get, createElement:element, addEventListener(type,fn,opts){listeners.push({type,fn,capture:!!opts?.capture});}};
  const window = {innerWidth:1920,innerHeight:1080,savanaIcons:["0","1","2","3","4"],cef:{on(name,fn){handlers.set(name,fn)},emit(...args){sent.push(args)}}};
  const context = {document,window,Option:function(label,value){return {label,value}},setInterval(){return 1},clearInterval(){},setTimeout(){return 1},clearTimeout(){},localStorage:{getItem(){return null},setItem(){}}};
  vm.runInNewContext(fs.readFileSync("cef/savana/"+page,"utf8"),context);
  function right(target) {
    let prevented=false, stopped=false;
    const e={target,clientX:1900,clientY:1060,preventDefault(){prevented=true},stopPropagation(){stopped=true}};
    for(const l of listeners.filter(l=>l.type==="contextmenu"&&l.capture))l.fn(e);
    target.oncontextmenu?.(e);
    if(!stopped)for(const l of listeners.filter(l=>l.type==="contextmenu"&&!l.capture))l.fn(e);
    assert.equal(prevented,true,"native menu must be prevented");
  }
  return {get,handlers,right,element,sent};
}
const inv=run("inventory.js");
assert.equal(inv.get("inventory").hidden,true,"inventory must not flash before snapshot");
inv.right(inv.get("slots").children[0]); // before data
assert.equal(inv.get("context").hidden,true);
inv.handlers.get("savana:inventory")(JSON.stringify({id:1,q:[2,0,0,1,1],weight:1000,cash:250,ground:[[9,0,1]],near:[9]}));
assert.equal(inv.get("inventory").hidden,false);
inv.right(inv.get("slots").children[0]);
assert.equal(inv.get("context").hidden,false);
assert.deepEqual(inv.get("context").children.map(x=>x.textContent),["Kullan","Oyuncuya ver…"]);
inv.right(inv.get("slots").children[1]);
assert.equal(inv.get("context").hidden,true);
inv.right(inv.get("slots").children[3]);
assert.deepEqual(inv.get("context").children.map(x=>x.textContent),["Kullan"]);
assert.equal(inv.get("give").disabled,true);
inv.right(inv.get("document-list").children[0]);
assert.deepEqual(inv.get("context").children.map(x=>x.textContent),["Göster"]);
assert.equal(inv.get("use").disabled,true);
inv.get("target").children[0].onclick();
assert.equal(inv.get("give").textContent,"Göster");assert.equal(inv.get("give").disabled,false);
inv.get("give").onclick();assert.deepEqual(inv.sent.at(-1),["savana:docshow",9]);
assert.equal(inv.get('ground').children.length,0);
inv.handlers.get("savana:inventory")(JSON.stringify({id:1,q:[2,0,0,1,1],weight:1000,cash:250,near:[{id:0,name:"Kayra"}]}));
inv.get("slots").children[0].onclick();assert.equal(inv.get("give").disabled,false);
inv.get("give").onclick();assert.deepEqual(inv.sent.at(-1),["savana:action",3,0,1,0]);
inv.handlers.get("savana:inventory")(JSON.stringify({id:1,q:[1,0,0,1,1],weight:500,cash:250,near:[{id:0,name:"Kayra"},{id:2,name:"Bugra"}]}));
inv.get("target").children[1].onclick();inv.get("give").onclick();assert.deepEqual(inv.sent.at(-1),["savana:action",3,0,1,2]);
inv.handlers.get("savana:nearby")("[]");assert.equal(inv.get("give").disabled,true);
inv.right(inv.element());
assert.equal(inv.get("context").hidden,true);

// Local selection must not replace unrelated nodes, erase focus or reset a chosen recipient.
const bag=run("inventory.js");
const near=[{id:0,name:"Kayra"},{id:2,name:"Bugra"}];
const snapshot={id:1,q:[3,0,0,1,1],weight:1500,cash:250,near,keys:[{id:8,house:0,vehicle:2,plate:12345}],storage:{kind:1,id:2,q:[0,2,0]}};
const update=data=>bag.handlers.get("savana:inventory")(JSON.stringify(data));
update(snapshot);
const water=bag.get("slots").children[0], food=bag.get("storage-slots").children[1];
const key=bag.get("key-list").children[0], recipient=bag.get("target").children[0];
function assertStable(){
  assert.strictEqual(bag.get("slots").children[0],water);
  assert.strictEqual(bag.get("storage-slots").children[1],food);
  assert.strictEqual(bag.get("key-list").children[0],key);
  assert.strictEqual(bag.get("target").children[0],recipient);
}
water.onclick();assertStable();
assert.equal(water.classList.contains("selected"),true);
recipient.onclick();assertStable();
assert.equal(recipient.attributes["aria-pressed"],"true");
bag.get("target").children[1].onclick();assertStable();
assert.equal(recipient.attributes["aria-pressed"],"false");
assert.equal(bag.get("target").children[1].attributes["aria-pressed"],"true");
bag.right(food);assertStable();
assert.equal(water.classList.contains("selected"),false);
assert.equal(food.classList.contains("selected"),true);
assert.deepEqual(bag.get("context").children.map(x=>x.textContent),["Envantere al…"]);
key.onclick();assertStable();
assert.equal(food.classList.contains("selected"),false);
assert.equal(key.classList.contains("selected"),true);
bag.right(water);assertStable();
assert.equal(key.classList.contains("selected"),false);
assert.equal(water.classList.contains("selected"),true);
bag.get("slots").children[1].onclick();assertStable();
assert.equal(water.classList.contains("selected"),false);
assert.equal(bag.get("give").disabled,true);
water.onkeydown({key:"Enter"});assertStable();
assert.equal(water.classList.contains("selected"),true);
bag.handlers.get("savana:nearby")(JSON.stringify(near));assertStable();
water.ondragstart({dataTransfer:{setData(){}}});
bag.get("slots").children[6].ondrop({preventDefault(){},stopPropagation(){}});
water.ondragend();
assert.equal(bag.get("slots").children[6].classList.contains("selected"),true);
assert.strictEqual(bag.get("storage-slots").children[1],food);
assert.strictEqual(bag.get("key-list").children[0],key);
assert.strictEqual(bag.get("target").children[0],recipient);
food.onclick();
assert.equal(bag.get("slots").children[6].classList.contains("selected"),false);
bag.get("amount").value="2";bag.get("storage-transfer").onclick();
assert.deepEqual(bag.sent.at(-1),["savana:storage",1,2,1,2,2]);
update({...snapshot,storage:{kind:1,id:2,q:[0,0,0]},q:[3,2,0,1,1]});
assert.equal(bag.get("storage-slots").children[1].children.length,1);
assert.equal(bag.get("storage-transfer").disabled,true);
assert.strictEqual(bag.get("target").children[0],recipient);
bag.get("key-list").children[0].onclick();bag.get("give").onclick();
assert.deepEqual(bag.sent.at(-1),["savana:keygive",8,2]);
update({...snapshot,keys:[],near:[{id:2,name:"Ali"},near[0]]});
assert.equal(bag.get("key-panel").hidden,false);
assert.equal(bag.get("key-list").children.length,5);
assert.equal(bag.get("target").children[0].textContent,"Ali (#2)");
assert.equal(bag.get("target").children[0].attributes["aria-pressed"],"true");
bag.handlers.get("savana:nearby")(JSON.stringify([{id:2,name:"Aylin"},near[0]]));
assert.equal(bag.get("target").children[0].textContent,"Aylin (#2)");
bag.handlers.get("savana:nearby")(JSON.stringify([near[0],{id:2,name:"Aylin"}]));
assert.equal(bag.get("target").children[0].textContent,"Kayra (#0)");
assert.equal(bag.get("target").children[1].attributes["aria-pressed"],"true");
console.log("PASS: in-place inventory and recipient selection, drag layout, key and storage actions, updated snapshots.");

const atm=run("bank.js");
atm.right(atm.get("amount")); atm.right(atm.element());
atm.handlers.get("savana:wallet")(50,500);
atm.get("amount").value="100";atm.get("amount").oninput();
assert.equal(atm.get("deposit").disabled,true);assert.equal(atm.get("withdraw").disabled,false);
atm.get("withdraw").onclick();assert.deepEqual(atm.sent.at(-1),["savana:bank",2,100]);
atm.handlers.get("savana:notice")("Para cekildi.");atm.handlers.get("savana:wallet")(150,400);
assert.equal(atm.get("notice").textContent,"Para cekildi.");
atm.get("amount").value="401";atm.get("amount").oninput();assert.equal(atm.get("withdraw").disabled,true);
assert.equal(atm.get("transfer").onclick,undefined);
assert.equal(atm.sent.some(a=>a[0]==="savana:banktransfer"),false);
console.log("PASS: native context menu suppressed; Savana item actions preserved; ground actions absent.");
const expanded=run("inventory.js");
expanded.handlers.get("savana:inventory")(JSON.stringify({id:4,q:[1,0,0,0,1,1,1,1,20],weaponModel:22,serial:123,equipped:0,near:[{id:0,name:"Kayra"}],weight:2340,cash:300}));
expanded.right(expanded.get("document-list").children[2]);
assert.deepEqual(expanded.get("context").children.map(x=>x.textContent),["Göster"]);
expanded.get("target").children[0].onclick();
expanded.get("give").onclick();assert.deepEqual(expanded.sent.at(-1),["savana:licenseshow",0,6]);
expanded.handlers.get("savana:inventory")(JSON.stringify({id:4,q:[1,0,0,0,1,1,1,1,20],weaponModel:22,serial:123,equipped:0,near:[{id:0,name:"Kayra"}],weight:2340,cash:300}));
expanded.get("document-list").children[1].onclick();expanded.get("give").onclick();assert.deepEqual(expanded.sent.at(-1),["savana:licenseshow",0,7]);
expanded.handlers.get("savana:inventory")(JSON.stringify({id:4,q:[1,0,0,0,1,1,1,1,20],weaponModel:22,serial:123,equipped:0,near:[0],weight:2340,cash:300}));
expanded.right(expanded.get("slots").children[7]);assert.deepEqual(expanded.get("context").children.map(x=>x.textContent),["Kuşan","Oyuncuya ver…"]);
expanded.get("target").children[0].onclick();assert.equal(expanded.get("give").disabled,false);expanded.get("use").onclick();
assert.deepEqual(expanded.sent.at(-1),["savana:action",1,7,1,-1]);
console.log("PASS: expanded inventory, recipient-only licenses, serial item and licensed weapon transfer UI.");


const badge=run("inventory.js");
badge.handlers.get("savana:inventory")(JSON.stringify({id:3,q:[0,0,0,0,1,0,0,0,0],badge:10,weight:20,cash:0,near:[2],keys:[{id:-4,house:9,vehicle:0}]}));
badge.right(badge.get("document-list").children[3]);assert.deepEqual(badge.get("context").children.map(x=>x.textContent),["Göster"]);
badge.get("give").onclick();assert.deepEqual(badge.sent.at(-1),["savana:licenseshow",2,10]);
badge.handlers.get("savana:inventory")(JSON.stringify({id:3,q:[0,0,0,0,1,0,0,0,0],badge:10,weight:20,cash:0,near:[2],keys:[{id:-4,house:9,vehicle:0}]}));
badge.get("key-list").children[0].onclick();assert.equal(badge.get("give").disabled,true);
console.log("PASS: department badge display and non-transferable rental key.");
