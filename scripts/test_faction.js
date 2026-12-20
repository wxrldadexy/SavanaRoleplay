"use strict";
const assert=require("node:assert/strict"),vm=require("node:vm"),fs=require("node:fs");
const nodes=new Map(),handlers={},events=[],keys={},timeouts=new Map();let sequence=0;
function element(){return {textContent:"",hidden:true,disabled:false,value:"0",firstChild:{textContent:""},children:[],replaceChildren(){this.children=[]},append(n){this.children.push(n)}}}
function get(id){if(!nodes.has(id))nodes.set(id,element());return nodes.get(id)}
const cef={on:(n,f)=>handlers[n]=f,emit:(...args)=>events.push(args)};
vm.runInNewContext(fs.readFileSync("cef/savana/faction.js","utf8"),{document:{getElementById:get,createElement:element,addEventListener:(n,f)=>keys[n]=f},window:{cef},setInterval:()=>1,clearInterval(){},setTimeout:(fn,ms)=>{timeouts.set(++sequence,{fn,ms});return sequence},clearTimeout:n=>timeouts.delete(n)});
assert.deepEqual(events[0],["savana:ready",1]);
const snapshot=rev=>handlers["savana:faction"](JSON.stringify({rev,id:1,rank:3,name:"Test",kind:2,duty:1,admin:0,invite:0,members:[]}));
snapshot(1);assert.equal(get("panel").hidden,false);
get("refresh").onclick();const n=events.length;get("refresh").onclick();assert.equal(events.length,n);assert.equal(get("refresh").disabled,true);
snapshot(2);assert.equal(get("refresh").disabled,false);
get("actions").children.find(b=>b.textContent==="Kelepçe aç").onclick();
get("target").value="4";get("apply").onclick();assert.deepEqual(events.at(-1),["savana:factionaction",12,4,0,0,2,""]);const count=events.length;
get("apply").onclick();assert.equal(events.length,count);
handlers["savana:notice"]("Bekleyin");assert.equal(get("apply").disabled,false);
get("refresh").onclick();const timeout=[...timeouts.values()][0];assert.equal(timeout.ms,2000);timeout.fn();assert.equal(get("refresh").disabled,false);
get("refresh").onclick();keys.keydown({key:"Escape"});assert.deepEqual(events.at(-1),["savana:close",1]);const end=events.length;get("close").onclick();snapshot(3);assert.equal(events.length,end);
console.log("PASS: faction request lock, revision recovery, notice, timeout and ESC.");
