"use strict";
const $=id=>document.getElementById(id),money=n=>"$"+Number(n).toLocaleString("tr-TR");
const jobs=[["Kamyon şoförlüğü",306,"Yük taşıma"],["Çöp toplayıcılığı",252,"Toplama rotası"],["Kargo dağıtımı",216,"Teslimat rotası"],["Otobüs şoförlüğü",270,"Hat durakları"],["Balıkçılık",162,"İskele noktaları"],["Taksicilik",0,"Gerçek oyuncu çağrıları"]];
let bridge=null,data=null,bound=false,busy=true,closed=false,retry=0,timeout=0;
function text(id,v){$(id).textContent=String(v)}
function wait(value){busy=value;clearTimeout(timeout);if(value)timeout=setTimeout(()=>{busy=false;text("notice","Yanıt alınamadı. Menüyü yeniden aç.");render()},8000);}
function send(action,amount=0){if(!bridge||!data||busy||closed||!Number.isInteger(amount)||amount<0||amount>1000000)return;wait(true);render();bridge.emit("savana:economyaction",action,amount,data.rev)}
let bizPage="main",nameBiz=null,nameDirty=false,pendingName=null;
function render(){if(!data)return;
 const mode=data.mode; $("panel").classList.toggle("business-panel",mode===3);document.body?.classList.toggle("business-view",mode===3);
 $("jobs").hidden=mode!==1;$("summary").hidden=mode!==2;$("business").hidden=mode!==3;
 $("refresh").disabled=busy;text("title",mode===1?"Meslek merkezi":mode===2?"Ekonomi":data.address?data.name+" · #"+data.address:data.name);
 if(mode===1){
  $("job-grid").replaceChildren();
  jobs.forEach(([name,net,desc],i)=>{const b=document.createElement("button");b.className="job";b.disabled=busy;const title=document.createElement("strong"),detail=document.createElement("span"),pay=document.createElement("span");title.textContent=name;detail.textContent=desc;pay.textContent=i===5?"Müşteri ücreti":money(net)+" net / rota";b.append(title,detail,pay);b.onclick=()=>send(1,i);$("job-grid").append(b)});
 }
 if(mode===2){const left=Math.max(0,3600-data.seconds);text("payday",Math.ceil(left/60)+" dk");text("completed",data.jobs);text("count",data.paydays);text("balance",money(data.bank))}
 if(mode===3){
  const owned=!!data.owner,mine=!!data.mine,inside=!!data.inside;
  if(!mine||!inside)bizPage="main";
  $("biz-main").hidden=bizPage!=="main";$("manage").hidden=bizPage!=="operations";
  text("enter-business", "İçeri gir ("+money(data.fee||100)+")");
  text("biz-info",!owned?money(data.sale):(!inside&&!mine?"Ödemeden sonra 5 dakika ücretsiz giriş":""));
  $("buy-business").hidden=owned||inside;$("buy-business").disabled=busy||data.bank<data.sale;
  $("enter-business").hidden=!owned||!data.preset||inside;$("enter-business").disabled=busy||!!data.locked;
  $("exit-business").hidden=!inside;$("exit-business").disabled=busy||!data.exitNear;text("exit-business",data.exitNear?"Dışarı çık":"Kapıya yaklaş");
  $("biz-lock").hidden=!mine;$("biz-lock").disabled=busy;text("biz-lock",data.locked?"Kilidi aç":"Kilitle");
  $("biz-operations").hidden=!mine||!inside;$("biz-operations").disabled=busy;
  text("till",money(data.cash));if(document.activeElement!==$("new-price"))$("new-price").value=data.fee;
  if(nameBiz!==data.id||!mine||!inside){nameBiz=data.id;nameDirty=false;pendingName=null;}
  if(pendingName!==null&&pendingName===data.name){nameDirty=false;pendingName=null;}
  if(!nameDirty&&document.activeElement!==$("biz-name"))$("biz-name").value=data.name;
  for(const id of ["set-price","biz-door","withdraw","biz-rename"])$(id).disabled=busy;
 }
}
function update(raw){try{const next=JSON.parse(raw);if(![1,2,3].includes(next.mode)||!Number.isInteger(next.rev))return;data=next;wait(false);clearInterval(retry);render();$("panel").hidden=false}catch{text("notice","Veri okunamadı.")}}
function close(){if(bridge&&!closed){closed=true;clearInterval(retry);clearTimeout(timeout);bridge.emit("savana:close",1)}}
const input=id=>Number($(id).value);
$("biz-rename").onclick=()=>{const name=$("biz-name").value.trim();if(!bridge||!data||busy||closed||!data.inside||!data.mine||!/^[A-Za-z0-9 _-]{3,40}$/.test(name))return text("notice","Ad 3–40 harf/rakam olmalı.");nameDirty=true;pendingName=name;wait(true);render();bridge.emit("savana:bizrename",data.rev,name)};
$("biz-name").oninput=()=>{nameDirty=true;pendingName=null;};
function requestEditFocus(){if(bridge&&data&&!closed&&data.mode===3&&data.mine&&data.inside&&bizPage==="operations")bridge.emit("savana:bizfocus",data.rev)}
$("biz-name").onfocus=requestEditFocus;
$("biz-name").onpointerdown=()=>{if(document.activeElement===$("biz-name"))requestEditFocus()};
$("biz-name").onkeydown=e=>{if(e.key==="Enter"){e.preventDefault();$("biz-rename").onclick()}};
$("close").onclick=close;$("refresh").onclick=()=>send(8);$("buy-business").onclick=()=>send(2);$("set-price").onclick=()=>send(12,input("new-price"));$("withdraw").onclick=()=>send(5,input("withdraw-amount"));$("enter-business").onclick=()=>send(9);$("exit-business").onclick=()=>send(10);$("biz-lock").onclick=()=>send(11);$("biz-door").onclick=()=>send(13);$("biz-operations").onclick=()=>{bizPage="operations";render()};$("biz-back").onclick=()=>{bizPage="main";render()};
document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}});document.addEventListener("contextmenu",e=>e.preventDefault(),true);
function handshake(){if(data||closed)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;bridge=b;if(!bound){b.on("savana:economy",update);b.on("savana:notice",m=>{wait(false);text("notice",m);render()});b.on("cef:escape_menu",v=>{if(v)close()});bound=true}b.emit("savana:ready",1)}
$("panel").hidden=true;retry=setInterval(handshake,1000);handshake();

