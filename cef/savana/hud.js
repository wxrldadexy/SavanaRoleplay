"use strict";
const $=id=>document.getElementById(id);
let bound=false,received=false,retry=0,modal=false,lastAliasHex="",lastAlias="",vehicleMode=0,taxiMode=0;
const setText=(id,value)=>{const n=$(id),text=String(value);if(n.textContent!==text)n.textContent=text};
const setHidden=(id,value)=>{const n=$(id);if(n.hidden!==value)n.hidden=value};
const number=value=>Math.max(0,Math.min(100,Number.isFinite(Number(value))?Math.round(Number(value)):0));
function stat(id,value){
  const n=number(value),node=$(id),label=node.querySelector("b"),text=String(n);
  if(label.textContent===text)return;
  label.textContent=text;
  node.style.setProperty("--level",text+"%");
  node.setAttribute("aria-valuenow",text);
  // No armour is normal rather than a critical survival warning.
  node.classList.toggle("critical",id!=="armour"&&n<=20);
  node.classList.toggle("warning",id!=="armour"&&n>20&&n<=40);
}
function update(name,id,hour,minute,health,armour,hunger,thirst,breath=100){
  setText("clock",String(hour).padStart(2,"0")+":"+String(minute).padStart(2,"0"));
  stat("health",health);stat("armour",armour);stat("hunger",hunger);stat("thirst",thirst);stat("breath",breath);
  setHidden("hud",modal);if(!received){received=true;clearInterval(retry);}
}
document.addEventListener("contextmenu",e=>e.preventDefault(),{capture:true});
function rpchat(raw,isDo){
  if(typeof raw!=="string")return;
  const codes=raw.split(",").map(Number);if(codes.length>145||codes.some(c=>!Number.isInteger(c)||c<32||c>65535))return;
  const row=document.createElement("div");row.className=Number(isDo)?"rp-do":"rp-me";row.textContent=String.fromCharCode(...codes);
  $("rpchat").append(row);while($("rpchat").children.length>5)$("rpchat").firstElementChild.remove();
  setTimeout(()=>row.remove(),18000);
}
function callAlias(hex){
 try{if(typeof hex!=="string"||hex.length>256||!(/^(?:[0-9a-f]{2})+$/).test(hex))return "";return new TextDecoder("utf-8",{fatal:true}).decode(Uint8Array.from(hex.match(/../g),x=>parseInt(x,16)))}catch{return ""}
}
function call(mode,n,seconds,hex,phoneVisible=0){
 const active=mode===3,elapsed=Math.max(0,Math.floor(Number(seconds)||0));
 const banner=$("call-banner");setHidden("call-banner",!mode||!!phoneVisible);banner.classList.toggle("connected",active);
 if(!mode)return;
 if(hex!==lastAliasHex){lastAliasHex=hex;lastAlias=callAlias(hex)}
 setText("call-label",mode===2?"GELEN ARAMA":active?"GÖRÜŞMEDE":"ARANIYOR");
 setText("call-number",lastAlias||String(n));
 setText("call-duration",active?String(Math.floor(elapsed/60)).padStart(2,"0")+":"+String(elapsed%60).padStart(2,"0"):elapsed+" sn");
 setText("call-detail",mode===2?"Y Yanıtla · N Reddet":active?"N Kapat":"N İptal");
}
function vehicle(mode,speed,fuel,health,heading=0,zone=""){setText("vehicle-compass",["N","NW","W","SW","S","SE","E","NE"][Math.round(((Number(heading)||0)%360+360)%360/45)%8]);setText("vehicle-zone",String(zone||""));vehicleMode=Number(mode)||0;setHidden("vehicle-hud",modal||!vehicleMode);setText("speed",String(Math.max(0,Number(speed)||0)));setHidden("vehicle-stats",vehicleMode!==1);setHidden("exam-hud",vehicleMode!==2);setText("vehicle-fuel",number(fuel)+"%");setText("vehicle-health",number(health)+"%")}
function taxiMeter(mode,fare){taxiMode=Number(mode)||0;setHidden("taximeter",modal||!taxiMode);setText("taxi-meter-value",mode===3?"$"+Math.max(0,Number(fare)||0):mode===2?"Müşteri alınıyor":"Çağrı bekleniyor")}
function modalState(hidden){setHidden("taximeter",!!hidden||!taxiMode);modal=!!hidden;setHidden("hud",modal||!received);setHidden("rpchat",modal);setHidden("vehicle-hud",modal||!vehicleMode)}
function handshake(){
  if(received)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;
  try{if(!bound){b.on("savana:hud",update);b.on("savana:taximeter",taxiMeter);b.on("savana:call",call);b.on("savana:vehhud",vehicle);b.on("savana:hudmodal",modalState);b.on("savana:rpchat",rpchat);bound=true}b.emit("savana:hudready",1)}catch{}
}
retry=setInterval(handshake,1000);handshake();
