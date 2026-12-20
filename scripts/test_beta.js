"use strict";
const assert=require("node:assert/strict"),vm=require("node:vm"),fs=require("node:fs");
const nodes=new Map(),handlers={},events=[],keys={};
function node(){return {hidden:true,disabled:false,children:[],textContent:"",value:"",replaceChildren(){this.children=[]},append(...x){this.children.push(...x)}}}
function get(id){if(!nodes.has(id))nodes.set(id,node());return nodes.get(id)}
const cef={on:(n,f)=>handlers[n]=f,emit:(...args)=>events.push(args)};
vm.runInNewContext(fs.readFileSync("cef/savana/beta.js","utf8"),{document:{getElementById:get,createElement:node,addEventListener:(n,f)=>keys[n]=f},window:{cef},TextEncoder,TextDecoder,Uint8Array,setInterval:()=>1,clearInterval(){},setTimeout:()=>2,clearTimeout(){}});
assert.deepEqual(events[0],["savana:ready",1]);assert.equal(get("panel").hidden,true);
const snap=(d)=>handlers["savana:beta"](JSON.stringify(d));
snap({mode:1,rev:1,supplies:0,packages:0,wait:0,ready:0,bank:200,cost:120,price:180});
assert.equal(get("start").disabled,true);get("buy").onclick();get("buy").onclick();assert.deepEqual(events.at(-1),["savana:betaaction",1,0,1,""]);assert.equal(events.length,2);
snap({mode:1,rev:2,supplies:1,packages:0,wait:0,ready:0,bank:80,cost:120,price:180});assert.equal(get("buy").disabled,true);get("start").onclick();assert.equal(events.at(-1)[1],2);
snap({mode:1,rev:3,supplies:0,packages:0,wait:0,ready:1,bank:80,cost:120,price:180});get("collect").onclick();assert.equal(events.at(-1)[1],3);
snap({mode:2,rev:4,admin:0});handlers["savana:betaend"](4);get("body").value="Türkçe destek";get("submit").onclick();assert.deepEqual(events.at(-1),["savana:betaaction",5,0,4,Buffer.from("Türkçe destek").toString("hex")]);
snap({mode:2,rev:5,admin:1});handlers["savana:ticket"](7,3,0,0,"74657374","");handlers["savana:betaend"](5);get("tickets").children[0].children[2].onclick();assert.deepEqual(events.at(-1),["savana:betaaction",6,7,5,""]);
snap({mode:2,rev:6,admin:1});handlers["savana:ticket"](7,3,1,1,"74657374","");handlers["savana:betaend"](6);get("tickets").children[0].children[2].onclick();get("body").value="Çözüldü";get("submit").onclick();assert.deepEqual(events.at(-1),["savana:betaaction",7,7,6,Buffer.from("Çözüldü").toString("hex")]);
keys.keydown({key:"Escape"});get("close").onclick();assert.deepEqual(events.at(-1),["savana:close",1]);console.log("PASS: workshop state, request deduplication, UTF-8 support, claim, resolve and ESC.");
