"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const vm = require("node:vm");
function run(page) {
  const elements = new Map(), listeners = [], handlers = new Map(), sent=[];
  function element() {
    return { children:[], style:{}, value:"", hidden:true, offsetWidth:150, offsetHeight:90,
      append(...items){this.children.push(...items);}, replaceChildren(...items){this.children=items;},
      contains(target){return target===this||this.children.includes(target);},
      classList:{add(){},remove(){},toggle(){}}, focus(){}, setAttribute(){} };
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
inv.right(inv.get("slots").children[0]); // before data
assert.equal(inv.get("context").hidden,true);
inv.handlers.get("savana:inventory")(JSON.stringify({id:1,q:[2,0,0,1,1],weight:1000,cash:250,ground:[[9,0,1]],near:[9]}));
inv.right(inv.get("slots").children[0]);
assert.equal(inv.get("context").hidden,false);
assert.deepEqual(inv.get("context").children.map(x=>x.textContent),["Kullan","Oyuncuya ver…"]);
inv.right(inv.get("slots").children[1]);
assert.equal(inv.get("context").hidden,true);
inv.right(inv.get("slots").children[3]);
assert.deepEqual(inv.get("context").children.map(x=>x.textContent),["Kullan"]);
assert.equal(inv.get("give").disabled,true);
inv.right(inv.get("slots").children[4]);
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
