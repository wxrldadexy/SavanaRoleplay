"use strict";
const $=id=>document.getElementById(id),cats=["İşletme","İş ilanı","Etkinlik","Hizmet","Kişisel"],states=["Onay bekliyor","Yayınlandı","Reddedildi"];
let bridge,ready=false,busy=false,retry,rows=[];
const decoder=new TextDecoder(),encoder=new TextEncoder();
const decode=hex=>decoder.decode(Uint8Array.from(hex.match(/../g)||[],v=>parseInt(v,16)));
const encode=s=>Array.from(encoder.encode(s),v=>v.toString(16).padStart(2,"0")).join("");
function line(s){const p=document.createElement("p");p.textContent=s;return p}
function close(){bridge?.emit("savana:close",1)}
function render(){const w=$("news-list");w.replaceChildren();for(const r of rows){const div=document.createElement("div");div.append(line(cats[r.cat]+" · "+states[r.state]+" · $"+r.fee),line(decode(r.hex)));if(r.reason)div.append(line("Gerekçe: "+decode(r.reason)));w.append(div)}if(!rows.length)w.append(line("Henüz reklamın yok."));$("panel").hidden=false;ready=true;busy=false;clearInterval(retry)}
document.querySelectorAll("[data-category]").forEach(button=>button.onclick=()=>{if(busy)return;$("category").value=button.dataset.category;document.querySelectorAll("[data-category]").forEach(b=>b.setAttribute("aria-pressed",String(b===button)))});
$("news-form").onsubmit=e=>{e.preventDefault();if(!ready||busy)return;const raw=$("body").value.trim(),hex=encode(raw);if(hex.length<6||hex.length>220){$("notice").textContent="3–110 bayt arasında metin yaz.";return}busy=true;bridge.emit("savana:newsaction",1,Number($("category").value),hex)};
$("close").onclick=close;document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}});document.addEventListener("contextmenu",e=>e.preventDefault(),true);
function handshake(){if(ready)return;const b=window.cef;if(!b)return;if(!bridge){bridge=b;b.on("savana:newsstart",(admin,fee)=>{rows=[];$("price").textContent="Onaylanırsa bankadan $"+fee+" alınır."});b.on("savana:newsrow",(id,cat,state,fee,name,hex,reason)=>rows.push({id,cat,state,fee,hex,reason}));b.on("savana:newsend",render);b.on("savana:notice",msg=>{busy=false;$("notice").textContent=msg});b.on("cef:escape_menu",v=>{if(v)close()})}b.emit("savana:ready",1)}retry=setInterval(handshake,1000);handshake();
