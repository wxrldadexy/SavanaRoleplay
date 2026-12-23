"use strict";
(() => {
 const $=id=>document.getElementById(id), buttons=[ $("start"), $("stop"), $("depot") ];
 let bridge=null,ready=false,busy=false,closed=false,retry,timer;
 function snapshot(value){
  const state=Number(value);if(state!==0&&state!==1)return;
  ready=true;busy=false;clearInterval(retry);clearTimeout(timer);
  buttons[0].hidden=state!==0;buttons[1].hidden=state!==1;buttons[2].hidden=state!==1;
  buttons.forEach(b=>b.disabled=false);$("notice").hidden=true;
 }
 function close(){if(!bridge||closed)return;closed=true;clearInterval(retry);clearTimeout(timer);bridge.emit("savana:close",1)}
 function send(b){
  if(!bridge||!ready||busy||closed||b.hidden||b.disabled)return;
  const action=Number(b.dataset.action);if(![1,2,3].includes(action))return;
  busy=true;buttons.forEach(n=>n.disabled=true);$("notice").textContent="İşlem yapılıyor…";$("notice").hidden=false;
  bridge.emit("savana:hospitalaction",action);
  timer=setTimeout(()=>{if(!closed&&busy){$("notice").textContent="Yanıt bekleniyor…";bridge.emit("savana:ready",1)}},6000);
 }
 function handshake(){
  if(ready||closed)return;
  const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;
  if(!bridge){bridge=b;b.on("savana:hospital",snapshot);b.on("cef:escape_menu",v=>{if(v)close()})}
  bridge.emit("savana:ready",1);
 }
 buttons.forEach(b=>b.addEventListener("click",()=>send(b)));
 $("close").addEventListener("click",close);
 document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}});
 retry=setInterval(handshake,1000);handshake();
})();
