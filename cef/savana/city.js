"use strict";
const $=id=>document.getElementById(id),money=n=>"$"+Number(n).toLocaleString("tr-TR");
let bridge=null,received=false,closed=false,timer;
function snapshot(raw){
 if(closed)return;
 try{const d=JSON.parse(raw);if(typeof d.name!=="string"||!Array.isArray(d.vehicles))return;
 $("name").textContent=d.name;$("account").textContent=d.account+" · Karakter "+d.slot+" · Whitelist onaylı";
 $("cash").textContent=money(d.cash);$("bank").textContent=money(d.bank);$("debt").textContent=money(d.debt);$("points").textContent=d.points+"/12";
 $("license").textContent=d.suspended>0?"Askıda · "+Math.ceil(d.suspended/60)+" dk":"Askıda değil";
 $("faction").textContent=d.faction||"Yok";$("vehicles").replaceChildren();
 for(const v of d.vehicles.slice(0,5)){const row=document.createElement("div");row.textContent="#"+v.id+" · "+v.name+(v.impound?" · Çekilmiş":"");$("vehicles").append(row)}
 if(!d.vehicles.length){const row=document.createElement("div");row.textContent="Kayıtlı araç yok";$("vehicles").append(row)}
 received=true;clearInterval(timer);$("panel").hidden=false;$("refresh").disabled=false;
 }catch{$("notice").textContent="Karakter verisi okunamadı."}
}
function close(){if(bridge&&!closed){closed=true;clearInterval(timer);bridge.emit("savana:close",1)}}
$("close").onclick=close;$("refresh").onclick=()=>{if(received&&!closed)bridge.emit("savana:refresh",1)};
document.addEventListener("keydown",e=>{if(e.key==="Escape")close()});
function handshake(){if(received||closed||!window.cef)return;if(!bridge){bridge=window.cef;bridge.on("savana:city",snapshot);bridge.on("savana:notice",m=>{$("notice").textContent=m});bridge.on("cef:escape_menu",v=>{if(v)close()})}bridge.emit("savana:ready",1)}
timer=setInterval(handshake,1000);handshake();
