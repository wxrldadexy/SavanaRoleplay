"use strict";
const $=id=>document.getElementById(id);
let bound=false,received=false,retry=0;
const number=value=>Math.max(0,Math.min(100,Number.isFinite(Number(value))?Math.round(Number(value)):0));
function stat(id,value){
  const n=number(value),node=$(id);node.querySelector("b").textContent=n;
  // No armour is normal rather than a critical survival warning.
  node.classList.toggle("critical",id!=="armour"&&n<=20);
  node.classList.toggle("warning",id!=="armour"&&n>20&&n<=40);
}
function update(name,id,hour,minute,health,armour,hunger,thirst){
  $("name").textContent=String(name);$("player-id").textContent="ID "+String(id);
  $("clock").textContent=String(hour).padStart(2,"0")+":"+String(minute).padStart(2,"0");
  stat("health",health);stat("armour",armour);stat("hunger",hunger);stat("thirst",thirst);
  $("hud").hidden=false;received=true;clearInterval(retry);
}
document.addEventListener("contextmenu",e=>e.preventDefault(),{capture:true});
function handshake(){
  if(received)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;
  try{if(!bound){b.on("savana:hud",update);bound=true}b.emit("savana:hudready",1)}catch{}
}
retry=setInterval(handshake,1000);handshake();
