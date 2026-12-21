"use strict";
const fs=require("fs"),vm=require("vm"),assert=require("assert");
const timers=new Map(),listeners={},sent=[];let seq=0,captured=null,enabled=true;
const classes=new Set();
const surface={
 addEventListener:(name,fn)=>listeners[name]=fn,
 classList:{add:x=>classes.add(x),remove:x=>classes.delete(x)},
 setPointerCapture:id=>captured=id,
 hasPointerCapture:id=>captured===id,
 releasePointerCapture:id=>{captured=null;listeners.lostpointercapture({pointerId:id})}
};
const context=vm.createContext({setTimeout:fn=>{timers.set(++seq,fn);return seq},clearTimeout:id=>timers.delete(id)});
vm.runInContext(fs.readFileSync("cef/savana/gallery-orbit.js","utf8"),context);
const orbit=context.createGalleryOrbit(surface,()=>enabled,a=>sent.push(a));
const event=(name,x,extra={})=>listeners[name]({pointerId:1,isPrimary:true,button:0,buttons:1,clientX:x,preventDefault(){},...extra});
function flush(){for(const [id,fn] of [...timers]){timers.delete(id);fn()}}
orbit.sync(125);
event("pointerdown",100,{button:2});event("pointermove",300);flush();assert.equal(sent.length,0);
event("pointerdown",100);assert(classes.has("dragging"));
event("pointermove",200);event("pointermove",300);event("pointermove",700);assert.equal(timers.size,1);
event("pointerup",700);assert(!classes.has("dragging"));flush();assert.deepEqual(sent,[290]);
event("pointerdown",700);event("pointermove",0);flush();assert.deepEqual(sent,[290,158]);event("pointerup",0);
event("pointerdown",0);event("pointermove",300);orbit.cancel();flush();assert.equal(sent.length,2);
enabled=false;event("pointerdown",0);event("pointermove",300);flush();assert.equal(sent.length,2);
enabled=true;orbit.sync(359);event("pointerdown",100);event("pointermove",90);event("pointerup",90);flush();assert.equal(sent[2],2);
console.log("PASS: gallery pointer capture, both directions, 360-degree wrap, throttling, disabled/secondary input and cancel");

