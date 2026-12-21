"use strict";
const $=id=>document.getElementById(id);let bridge=null,ready=false,closing=false,retry;
function tab(details){if(!ready)return;$("identity").hidden=details;$("details").hidden=!details;$("identity-tab").setAttribute("aria-pressed",String(!details));$("details-tab").setAttribute("aria-pressed",String(details))}
function received(id,name,birth,place,nation,gender,age,height,mass,item=5){
 if(ready||closing||!Number.isInteger(id)||id<1||typeof name!=="string"||typeof birth!=="string"||typeof place!=="string"||typeof nation!=="string")return;
 const put=(key,value)=>{$(key).textContent=String(value)};
 put("name",name);put("profile-name",name);put("initials",name.trim().split(/\s+/).slice(0,2).map(x=>x[0]||"").join("").toUpperCase());
 const kind=({5:"KİMLİK",6:"SİLAH RUHSATI",7:"SÜRÜCÜ BELGESİ",10:"LSPD ROZETİ",11:"SAĞLIK DEPARTMANI ROZETİ"})[item];if(!kind)return;
 put("document-kind","LOS SANTOS · "+kind);put("document-symbol",kind);put("identity-tab",({5:"Kimlik",6:"Silah ruhsatı",7:"Ehliyet",10:"Polis rozeti",11:"Sağlık rozeti"})[item]);
 put("number",(item===5?"SV-":item===6?"SV-R-":item===7?"SV-E-":item===10?"LSPD-":"MED-")+String(id).padStart(5,"0"));put("birth",/^\d{4}-\d{2}-\d{2}$/.test(birth)?birth.split("-").reverse().join("."):birth);
 put("place",place);put("nation",nation);put("gender",gender===0?"Erkek":"Kadın");put("age",age);put("height",height+" cm");put("mass",mass+" kg");
 ready=true;clearInterval(retry);$("loading").hidden=true;$("tabs").hidden=false;$("return").disabled=false;tab(false);
}
function close(){if(bridge&&!closing){closing=true;bridge.emit("savana:close",1)}}
$("close").onclick=close;$("return").onclick=close;$("identity-tab").onclick=()=>tab(false);$("details-tab").onclick=()=>tab(true);
document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}});
function handshake(){if(ready||closing)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;if(!bridge){bridge=b;b.on("savana:document",received);b.on("cef:escape_menu",visible=>{if(visible)close()})}b.emit("savana:ready",1)}
retry=setInterval(handshake,1000);handshake();
