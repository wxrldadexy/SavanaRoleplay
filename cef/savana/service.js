"use strict";
const $=id=>document.getElementById(id),buttons=[...document.querySelectorAll("[data-act]")];
let bridge=null,data=null,busy=true,closed=false,retry,timer;
const money=n=>"$"+Number(n).toLocaleString("tr-TR");
function render(){
  if(!data){buttons.forEach(b=>b.disabled=true);return}
  const gun=data.kind===1;
  $("title").textContent=gun?"Silah ve ruhsat":"Sürücü kursu";$("weapon").hidden=!gun;$("exam").hidden=gun;
  $("cash").textContent=money(data.cash);
  $("permit-price").textContent=data.license?"· Alındı":money(data.permitPrice);
  for(let i=0;i<3;i++)$("buy"+i).textContent=data.weapon?"Silah mevcut":money(data.prices[i]);
  $("ammo-info").textContent=money(data.ammoPrice)+" / adet · "+data.ammo+" / 100";
  $("exam-start").textContent=data.drive?"Ehliyet mevcut":"Sınava başla · "+money(data.examPrice);
  buttons.forEach(b=>{const a=Number(b.dataset.act),qty=Number($("ammo").value);b.disabled=!!(busy||(a===1&&(data.license||data.cash<data.permitPrice))||(a===2&&(!data.license||data.weapon||data.cash<data.prices[Number(b.dataset.value)]))||(a===3&&(!data.license||!Number.isInteger(qty)||qty<1||qty>100-data.ammo||data.cash<qty*data.ammoPrice))||(a===4&&(data.drive||data.cash<data.examPrice)));});
}
function snapshot(raw){try{const d=JSON.parse(raw);if(![1,2].includes(d.kind)||!Number.isInteger(d.rev)||!Array.isArray(d.prices)||d.prices.length!==3)return;data=d;busy=false;clearInterval(retry);clearTimeout(timer);$("notice").textContent="";render()}catch{$("notice").textContent="Veri okunamadı."}}
function send(button){if(!bridge||!data||busy||button.disabled||closed)return;const action=Number(button.dataset.act),value=action===3?Number($("ammo").value):Number(button.dataset.value||0);busy=true;render();$("notice").textContent="İşlem yapılıyor…";bridge.emit("savana:serviceaction",action,value,data.rev);timer=setTimeout(()=>{if(!closed&&busy){$("notice").textContent="Yanıt bekleniyor. Yeniden açıp kontrol edin.";bridge.emit("savana:ready",1)}},8000)}
function close(){if(bridge&&!closed){closed=true;clearInterval(retry);clearTimeout(timer);bridge.emit("savana:close",1)}}
buttons.forEach(b=>b.onclick=()=>send(b));$("ammo").oninput=render;$("close").onclick=close;
document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}});
function handshake(){if(data||closed)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;if(!bridge){bridge=b;b.on("savana:service",snapshot);b.on("savana:notice",m=>{$("notice").textContent=m;busy=false;clearTimeout(timer);render()});b.on("cef:escape_menu",v=>{if(v)close()})}b.emit("savana:ready",1)}
render();retry=setInterval(handshake,1000);handshake();
