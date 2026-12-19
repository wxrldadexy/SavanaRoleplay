"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const vm = require("node:vm");
function run(page) {
  const elements = new Map(), listeners = [], handlers = new Map();
  function element() {
    return { children:[], style:{}, value:"", hidden:true, offsetWidth:150, offsetHeight:90,
      append(...items){this.children.push(...items);}, replaceChildren(...items){this.children=items;},
      contains(target){return target===this||this.children.includes(target);},
      classList:{add(){},remove(){}}, focus(){} };
  }
  const get = id => { if(!elements.has(id)) elements.set(id,element()); return elements.get(id); };
  const document = {getElementById:get, createElement:element, addEventListener(type,fn,opts){listeners.push({type,fn,capture:!!opts?.capture});}};
  const window = {innerWidth:1920,innerHeight:1080,savanaIcons:["0","1","2","3","4"],cef:{on(name,fn){handlers.set(name,fn)},emit(){}}};
  const context = {document,window,Option:function(label,value){return {label,value}},setInterval(){return 1},clearInterval(){},localStorage:{getItem(){return null},setItem(){}}};
  vm.runInNewContext(fs.readFileSync("cef/savana/"+page,"utf8"),context);
  function right(target) {
    let prevented=false, stopped=false;
    const e={target,clientX:1900,clientY:1060,preventDefault(){prevented=true},stopPropagation(){stopped=true}};
    for(const l of listeners.filter(l=>l.type==="contextmenu"&&l.capture))l.fn(e);
    target.oncontextmenu?.(e);
    if(!stopped)for(const l of listeners.filter(l=>l.type==="contextmenu"&&!l.capture))l.fn(e);
    assert.equal(prevented,true,"native menu must be prevented");
  }
  return {get,handlers,right,element};
}
const inv=run("inventory.js");
inv.right(inv.get("slots").children[0]); // before data
assert.equal(inv.get("context").hidden,true);
inv.handlers.get("savana:inventory")(JSON.stringify({id:1,q:[2,0,0,1,1],weight:1000,cash:250,ground:[[9,0,1]],near:[]}));
inv.right(inv.get("slots").children[0]);
assert.equal(inv.get("context").hidden,false);
assert.deepEqual(inv.get("context").children.map(x=>x.textContent),["Kullan","Yere bırak","Oyuncuya ver…"]);
inv.right(inv.get("slots").children[1]);
assert.equal(inv.get("context").hidden,true);
inv.right(inv.get("slots").children[3]);
assert.deepEqual(inv.get("context").children.map(x=>x.textContent),["Kullan"]);
assert.equal(inv.get("drop").disabled,true);
assert.equal(inv.get("give").disabled,true);
inv.right(inv.get("slots").children[4]);
assert.deepEqual(inv.get("context").children.map(x=>x.textContent),["Kullan"]);
assert.equal(inv.get("drop").disabled,true);
inv.right(inv.get("ground").children[0]);
assert.equal(inv.get("context").hidden,false);
assert.deepEqual(inv.get("context").children.map(x=>x.textContent),["Yerden al"]);
inv.right(inv.element());
assert.equal(inv.get("context").hidden,true);
const atm=run("bank.js");
atm.right(atm.get("amount")); atm.right(atm.element());
console.log("PASS: native context menu suppressed; Savana item and ground actions preserved.");
