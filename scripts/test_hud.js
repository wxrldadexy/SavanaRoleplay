"use strict";
const assert=require("node:assert/strict"),vm=require("node:vm"),fs=require("node:fs");
const nodes=new Map();
let textWrites=0,hiddenWrites=0;
function tracked(hidden=true){let value="",visibleState=hidden;return {get textContent(){return value},set textContent(v){textWrites++;value=String(v)},get hidden(){return visibleState},set hidden(v){hiddenWrites++;visibleState=!!v}}}
function node(id){if(!nodes.has(id)){const classes=new Set(),b=tracked(),n=tracked();n.querySelector=()=>b;n.style={setProperty(k,v){this[k]=v}};n.setAttribute=(k,v)=>n[k]=v;n.classList={toggle:(k,v)=>v?classes.add(k):classes.delete(k),contains:k=>classes.has(k)};nodes.set(id,n)}return nodes.get(id)}
const callbacks={},emitted=[],timers=new Map();let cleared=false,timerId=0;
vm.runInNewContext(fs.readFileSync("cef/savana/hud.js","utf8"),{document:{getElementById:node,addEventListener(){}},window:{cef:{on:(k,fn)=>callbacks[k]=fn,emit:(...args)=>emitted.push(args)}},TextDecoder,setInterval:()=>1,clearInterval:()=>cleared=true,setTimeout:(f,ms)=>{const id=++timerId;timers.set(id,{f,ms});return id},clearTimeout:id=>timers.delete(id)});
assert.deepEqual(emitted[0],["savana:hudready",1]);
assert.equal(node("hud").hidden,true);
callbacks["savana:hud"]("Bugra Akbas",7,4,9,105,0,18,-4);
assert.equal(node("hud").hidden,false);assert.equal(nodes.has("name"),false);assert.equal(nodes.has("player-id"),false);assert.equal(node("clock").textContent,"04:09");
const hudHtml=fs.readFileSync("cef/savana/hud.html","utf8");assert.ok(!/id="(?:name|player-id)"/.test(hudHtml));
assert.equal(node("health").querySelector("b").textContent,"100");assert.equal(node("health").style["--level"],"100%");assert.equal(node("health")["aria-valuenow"],"100");assert.equal(node("armour").style["--level"],"0%");
assert.equal(node("thirst").querySelector("b").textContent,"0");assert.equal(node("breath").style["--level"],"100%");
assert.equal(node("armour").classList.contains("critical"),false);
assert.equal(node("hunger").classList.contains("critical"),true);
assert.equal(cleared,true);
callbacks["savana:hud"]("Bugra Akbas",7,4,10,60,20,35,100);
assert.equal(node("hunger").classList.contains("critical"),false);
assert.equal(node("hunger").classList.contains("warning"),true);
assert.equal(node("thirst").classList.contains("critical"),false);assert.equal(node("health").style["--level"],"60%");assert.equal(node("armour").style["--level"],"20%");assert.equal(node("hunger").style["--level"],"35%");assert.equal(node("thirst").style["--level"],"100%");
callbacks["savana:hud"]("Bugra Akbas",7,4,10,60,20,35,100,52);
assert.equal(node("breath").style["--level"],"52%");
callbacks["savana:hud"]("Bugra Akbas",7,4,10,60,20,35,100,-8);
assert.equal(node("breath").style["--level"],"0%");assert.equal(node("breath").classList.contains("critical"),true);
callbacks["savana:hud"]("Bugra Akbas",7,4,10,60,20,35,100,140);
assert.equal(node("breath").style["--level"],"100%");assert.equal(node("breath").classList.contains("critical"),false);
console.log("PASS: HUD handshake, formatting, bounds, breath drain/recovery display and warning state.");

function fireTimer(ms){const first=[...timers].find(([,t])=>t.ms===ms);assert.ok(first,"missing "+ms+"ms timer");timers.delete(first[0]);first[1].f()}
callbacks["savana:call"](2,5632411,30);assert.equal(node("call-banner").hidden,true);assert.equal(node("phone-peek").hidden,false);assert.ok(node("phone-peek").classList.contains("peek-shown"));assert.equal(node("peek-sender").textContent,"5632411");assert.equal(node("peek-duration").textContent,"30 sn");assert.equal(node("peek-actions").hidden,false);
callbacks["savana:call"](2,5632411,29);assert.equal(node("peek-duration").textContent,"29 sn");callbacks["savana:phonepeek"](1,"5551111","74657374");assert.equal(node("peek-type").textContent,"Gelen arama");
callbacks["savana:hudmodal"](1,1);assert.equal(node("phone-peek").hidden,true);callbacks["savana:call"](2,5632411,28,"",1);assert.equal(node("phone-peek").hidden,true);
callbacks["savana:hudmodal"](0,0);callbacks["savana:call"](2,5632411,27,"",0);assert.equal(node("phone-peek").hidden,false);
callbacks["savana:call"](3,5632411,65,Buffer.from("Çağrı Şahin","utf8").toString("hex"));assert.equal(node("call-number").textContent,"Çağrı Şahin");assert.equal(node("call-duration").textContent,"01:05");assert.equal(node("call-detail").textContent,"N Kapat");assert.equal(node("call-banner").classList.contains("connected"),true);assert.ok(node("phone-peek").classList.contains("peek-leaving"));fireTimer(470);assert.equal(node("phone-peek").hidden,true);
callbacks["savana:call"](0,0,0);assert.equal(node("call-banner").hidden,true);
callbacks["savana:phonepeek"](1,"5551111",Buffer.from("Merhaba Çağrı","utf8").toString("hex"));assert.equal(node("phone-peek").hidden,false);assert.equal(node("peek-body").textContent,"Merhaba Çağrı");assert.equal(node("peek-actions").hidden,true);fireTimer(5000);assert.ok(node("phone-peek").classList.contains("peek-leaving"));fireTimer(470);assert.equal(node("phone-peek").hidden,true);
callbacks["savana:phonepeek"](2,"Deniz Kaya",Buffer.from("@BugraAkbas merhaba").toString("hex"));assert.equal(node("peek-type").textContent,"Twitter · Etiketlendin");assert.equal(node("peek-sender").textContent,"Deniz Kaya");callbacks["savana:hudmodal"](1,1);assert.equal(node("phone-peek").hidden,true);callbacks["savana:phonepeek"](1,"5551111","74657374");assert.equal(node("phone-peek").hidden,true);callbacks["savana:hudmodal"](0,0);
console.log("PASS: passive phone peek, incoming ring priority, UTF-8 SMS, mention, animation timers, and suppression while handset open.");

callbacks["savana:hudmodal"](0);
callbacks["savana:hud"]("Bugra Akbas",7,4,10,60,20,35,100);
let t=textWrites,h=hiddenWrites;
callbacks["savana:hud"]("Bugra Akbas",7,4,10,60,20,35,100);
assert.equal(textWrites,t);assert.equal(hiddenWrites,h);
callbacks["savana:hud"]("Bugra Akbas",7,4,10,59,20,35,100);
assert.equal(textWrites,t+1);assert.equal(node("health").querySelector("b").textContent,"59");
callbacks["savana:vehhud"](1,42,70,95);
assert.equal(node("vehicle-hud").hidden,false);
assert.equal(node("speed").textContent,"42");
assert.equal(node("vehicle-fuel").textContent,"70%");
t=textWrites;h=hiddenWrites;callbacks["savana:vehhud"](1,42,70,95);
assert.equal(textWrites,t);assert.equal(hiddenWrites,h);
callbacks["savana:hudmodal"](1);assert.equal(node("vehicle-hud").hidden,true);
callbacks["savana:hudmodal"](0);assert.equal(node("vehicle-hud").hidden,false);
callbacks["savana:vehhud"](2,40,80,0);assert.equal(node("exam-hud").hidden,false);assert.equal(node("vehicle-stats").hidden,true);
callbacks["savana:vehhud"](0,0,0,0);assert.equal(node("vehicle-hud").hidden,true);
console.log("PASS: identical HUD events avoid DOM writes; vehicle and exam visibility preserved.");

callbacks["savana:taximeter"](1,0);assert.equal(node("taximeter").hidden,false);
callbacks["savana:taximeter"](2,0);assert.equal(node("taxi-meter-value").textContent,"Müşteri alınıyor");
callbacks["savana:taximeter"](3,42);assert.equal(node("taxi-meter-value").textContent,"$42");
t=textWrites;h=hiddenWrites;callbacks["savana:taximeter"](3,42);
assert.equal(textWrites,t);assert.equal(hiddenWrites,h);
callbacks["savana:hudmodal"](1);assert.equal(node("taximeter").hidden,true);
callbacks["savana:hudmodal"](0);assert.equal(node("taximeter").hidden,false);
callbacks["savana:taximeter"](0,0);assert.equal(node("taximeter").hidden,true);
console.log("PASS: taxi meter cache, modal transitions and cleanup.");
