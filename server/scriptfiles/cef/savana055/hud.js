"use strict";
const $=id=>document.getElementById(id);
let bound=false,received=false,retry=0,modal=false,lastAliasHex="",lastAlias="",vehicleMode=0,taxiMode=0;
let phoneOpen=false,peekKind=0,peekHideTimer=0,peekExpireTimer=0,incomingCall=false;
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
  const clockText=String(hour).padStart(2,"0")+":"+String(minute).padStart(2,"0");setText("clock",clockText);setText("peek-time",clockText);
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
// These notification surfaces never receive focus. Only normal in-game Y/N keys control a call.
function hidePeek(immediate=false){
 clearTimeout(peekExpireTimer);peekExpireTimer=0;
 const panel=$("phone-peek");
 if(immediate){clearTimeout(peekHideTimer);peekHideTimer=0;peekKind=0;panel.classList.toggle("peek-shown",false);panel.classList.toggle("peek-leaving",false);setHidden("phone-peek",true);return;}
 if(!peekKind)return;
 peekKind=0;panel.classList.toggle("peek-shown",false);panel.classList.toggle("peek-leaving",true);
 clearTimeout(peekHideTimer);peekHideTimer=setTimeout(()=>{panel.classList.toggle("peek-leaving",false);setHidden("phone-peek",true);peekHideTimer=0},470);
}
function showPeek(kind,sender,body,duration=""){
 if(phoneOpen)return;
 const panel=$("phone-peek"),newlyVisible=!peekKind;
 clearTimeout(peekHideTimer);peekHideTimer=0;
 if(newlyVisible){panel.classList.toggle("peek-shown",false);panel.classList.toggle("peek-leaving",false);setHidden("phone-peek",false);}
 peekKind=kind;panel.classList.toggle("incoming",kind===3);panel.classList.toggle("twitter",kind===2);
 setText("peek-type",kind===3?"Gelen arama":kind===2?"Twitter · Etiketlendin":kind===4?"Savana Bank":"Mesajlar · Yeni SMS");
 setText("peek-icon",kind===3?"☎":kind===2?"@":kind===4?"$":"✉");setText("peek-sender",sender);
 setText("peek-body",body);setText("peek-duration",duration);setHidden("peek-actions",kind!==3);
 panel.classList.toggle("peek-shown",true);
 clearTimeout(peekExpireTimer);peekExpireTimer=0;
 if(kind!==3)peekExpireTimer=setTimeout(()=>hidePeek(),5000);
}
function phonePeek(kind,sender,hex,attachment=0,aliasHex=""){
 if(phoneOpen||modal||incomingCall||![1,2,4].includes(kind))return;
 if(kind===4){showPeek(4,String(sender).slice(0,24),"Hesabınıza para girişi yapıldı.");return;}
 let body=typeof hex==="string"&&hex.length<=2240?callAliasLong(hex):"";
 if(body)body=Array.from(body.replace(/\s+/g," ").trim()).slice(0,160).join("");
 if(!body)body=kind===2?"Senden bahsetti.":attachment===1?"Bir fotoğraf gönderdi.":attachment===2?"Bir konum gönderdi.":"Yeni SMS aldın.";
 const alias=callAliasLong(aliasHex);
 showPeek(kind,String(alias||sender||"").slice(0,48)||"Bilinmeyen",body);
}
function callAliasLong(hex){try{if(!/^(?:[0-9a-f]{2})+$/i.test(hex))return "";return new TextDecoder("utf-8",{fatal:true}).decode(Uint8Array.from(hex.match(/../g),x=>parseInt(x,16)))}catch{return ""}}
function call(mode,n,seconds,hex,phoneVisible=0){
 window.SavanaDispatch?.phone(mode);
 const active=mode===3,elapsed=Math.max(0,Math.floor(Number(seconds)||0));phoneOpen=!!phoneVisible;incomingCall=mode===2;
 if(hex!==lastAliasHex){lastAliasHex=hex;lastAlias=callAlias(hex)}
 const banner=$("call-banner");setHidden("call-banner",!mode||!!phoneVisible||incomingCall);banner.classList.toggle("connected",active);
 if(incomingCall&&!phoneOpen){showPeek(3,lastAlias||String(n),lastAlias?String(n):"Y Yanıtla · N Reddet",elapsed+" sn");}
 else if(phoneOpen)hidePeek(true);else if(peekKind===3)hidePeek();
 if(!mode||incomingCall)return;
 setText("call-label",active?"GÖRÜŞMEDE":"ARANIYOR");
 setText("call-number",lastAlias||String(n));
 setText("call-duration",active?String(Math.floor(elapsed/60)).padStart(2,"0")+":"+String(elapsed%60).padStart(2,"0"):elapsed+" sn");
 setText("call-detail",active?"N Kapat":"N İptal");
}
function vehicle(mode,speed,fuel,health,heading=0,zone=""){setText("vehicle-compass",["K","KB","B","GB","G","GD","D","KD"][Math.round(((Number(heading)||0)%360+360)%360/45)%8]);setText("vehicle-zone",String(zone||""));vehicleMode=Number(mode)||0;setHidden("vehicle-hud",modal||!vehicleMode);setText("speed",String(Math.max(0,Number(speed)||0)));setHidden("vehicle-stats",vehicleMode!==1);setHidden("exam-hud",vehicleMode!==2);setText("vehicle-fuel",number(fuel)+"%");setText("vehicle-health",number(health)+"%")}
function taxiMeter(mode,fare){taxiMode=Number(mode)||0;setHidden("taximeter",modal||!taxiMode);setText("taxi-meter-value",mode===3?"$"+Math.max(0,Number(fare)||0):mode===2?"Müşteri alınıyor":"Çağrı bekleniyor")}
function modalState(hidden,handset=0){window.SavanaDispatch?.modal(hidden);phoneOpen=!!handset;if(phoneOpen)hidePeek(true);else if(hidden&&peekKind!==3)hidePeek();setHidden("taximeter",!!hidden||!taxiMode);modal=!!hidden;setHidden("hud",modal||!received);setHidden("rpchat",modal);setHidden("vehicle-hud",modal||!vehicleMode)}
// Short original, bounded handset sounds. Only the server-authorized nearby
// event can play a tone; the distance gain is already calculated server-side.
let phoneAudio=null,phoneTone=null;
function stopPhoneRing(source){if(phoneTone&&phoneTone.kind===1&&phoneTone.source===source){try{phoneTone.gain.disconnect()}catch{}phoneTone=null}}
function phoneSound(source,kind,volume){
 if(!Number.isInteger(source)||![1,2,4].includes(kind)||!Number.isFinite(volume)||volume<=0)return;
 try{
  const Context=window.AudioContext||window.webkitAudioContext;if(!Context)return;
  if(!phoneAudio)phoneAudio=new Context();const ctx=phoneAudio;if(ctx.state==="suspended")ctx.resume().catch(()=>{});
  if(phoneTone&&ctx.currentTime<phoneTone.until)return;
  const gain=ctx.createGain();gain.gain.value=Math.min(1,volume/100)*.15;gain.connect(ctx.destination);
  const notes=kind===1?[[880,0,.15],[1174,.19,.15],[880,.40,.15],[1174,.59,.16]]:[[784,0,.12],[1047,.13,.18]];
  const start=ctx.currentTime;
  for(const [frequency,delay,length] of notes){const osc=ctx.createOscillator(),env=ctx.createGain();osc.type="sine";osc.frequency.value=frequency;env.gain.setValueAtTime(0,start+delay);env.gain.linearRampToValueAtTime(.85,start+delay+.012);env.gain.exponentialRampToValueAtTime(.001,start+delay+length);osc.connect(env);env.connect(gain);osc.start(start+delay);osc.stop(start+delay+length)}
  const tone={source,kind,gain,until:start+(kind===1?.8:.34)};phoneTone=tone;
  setTimeout(()=>{try{gain.disconnect()}catch{}if(phoneTone===tone)phoneTone=null},kind===1?850:400);
 }catch{}
}
function handshake(){
  if(received)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;
  try{if(!bound){b.on("savana:dispatch",raw=>window.SavanaDispatch?.receive(raw));b.on("savana:hud",update);b.on("savana:gpsstate",(...args)=>window.SavanaRoute?.update(...args));b.on("savana:gpsclear",()=>window.SavanaRoute?.clear());b.on("savana:phonesound",phoneSound);b.on("savana:phoneringstop",stopPhoneRing);b.on("savana:taximeter",taxiMeter);b.on("savana:call",call);b.on("savana:phonepeek",phonePeek);b.on("savana:vehhud",vehicle);b.on("savana:hudmodal",modalState);b.on("savana:rpchat",rpchat);bound=true}b.emit("savana:hudready",1)}catch{}
}
retry=setInterval(handshake,1000);handshake();
