"use strict";
const assert=require("node:assert/strict"),fs=require("node:fs"),vm=require("node:vm");
const nodes=new Map(),handlers={},events=[];
function element(){return {textContent:"",hidden:true,disabled:false,value:"0",firstChild:{textContent:""},children:[],setAttribute(){},replaceChildren(){this.children=[]},append(n){this.children.push(n)}}}
function get(id){if(!nodes.has(id))nodes.set(id,element());return nodes.get(id)}
const bridge={on:(n,f)=>handlers[n]=f,emit:(...args)=>events.push(args)};
vm.runInNewContext(fs.readFileSync("cef/savana/faction.js","utf8"),{document:{getElementById:get,createElement:element,addEventListener(){}},window:{cef:bridge},setTimeout:()=>1,clearTimeout(){},setInterval:()=>1,clearInterval(){}});
let rev=0;
function snapshot(rank,duty=1){handlers["savana:faction"](JSON.stringify({id:2,rank,kind:1,medical:1,duty,rev:++rev,members:[],ems:{state:1,seconds:80,rate:400,cases:1,warnings:0}}))}
function tab(name){const b=get("ems-tabs").children.find(x=>x.textContent===name);assert.ok(b,name);b.onclick()}
function action(name){return get("actions").children.find(x=>x.textContent===name)}
snapshot(1);assert.match(get("ems-summary").textContent,/Uzmanlık: Genel/);assert.doesNotMatch(get("ems-summary").textContent,/Ekipman/);assert.equal(get("ems-tabs").children.some(x=>x.textContent==="Hastane"),false);
tab("Müdahale");assert.ok(action("Sedye ile taşı"));assert.equal(action("Ambulansa al"),undefined);
snapshot(3);tab("Hastane");assert.ok(action("Hastanede tedavi"));action("Hastanede tedavi").onclick();get("target").value="8";get("value").value="3";get("apply").onclick();assert.deepEqual(events.at(-1),["savana:factionaction",41,8,3,0,rev,""]);
snapshot(5);tab("Personel");assert.ok(action("Görev ata"));assert.equal(action("Saatlik maaş düzenle"),undefined);
snapshot(8);tab("Personel");assert.ok(action("Saatlik maaş düzenle"));action("Saatlik maaş düzenle").onclick();get("target").value="3";get("value").value="600";get("apply").onclick();assert.deepEqual(events.at(-1),["savana:factionaction",47,3,600,0,rev,""]);
snapshot(2);tab("Filo");assert.ok(action("EMS araç filosu"));assert.equal(action("Ekipman al"),undefined);assert.equal(action("Ambulans stoklarını doldur"),undefined);
snapshot(8,0);assert.equal(get("ems-tabs").children.some(x=>x.textContent==="Hastane"),false);
snapshot(3);assert.equal(get("title").textContent,"Birlik");assert.equal(get("info").hidden,false);assert.equal(get("members").hidden,false);assert.ok(action("Sağlık görevi aç / kapat"));
console.log("PASS: EMS faction tabs, rank-gated actions, kit removal, consent request and salary event.");
