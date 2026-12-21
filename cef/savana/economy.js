"use strict";
const $=id=>document.getElementById(id),money=n=>"$"+Number(n).toLocaleString("tr-TR");
const jobs=[["Kamyon şoförlüğü",306,"Yük taşıma"],["Çöp toplayıcılığı",252,"Toplama rotası"],["Kargo dağıtımı",216,"Teslimat rotası"],["Otobüs şoförlüğü",270,"Hat durakları"],["Balıkçılık",162,"İskele noktaları"],["Taksicilik",0,"Gerçek oyuncu çağrıları"]];
const items=["Su","Hamburger","Bandaj"];let bridge=null,data=null,bound=false,busy=true,closed=false,retry=0,timeout=0;
function text(id,v){$(id).textContent=String(v)}
function wait(value){busy=value;clearTimeout(timeout);if(value)timeout=setTimeout(()=>{busy=false;text("notice","Yanıt alınamadı. Menüyü yeniden aç.");render()},8000);}
function send(action,amount=0){if(!bridge||!data||busy||closed||!Number.isInteger(amount)||amount<0||amount>1000000)return;wait(true);render();bridge.emit("savana:economyaction",action,amount,data.rev)}
function render(){if(!data)return;
 const mode=data.mode;
 $("jobs").hidden=mode!==1;$("summary").hidden=mode!==2;$("business").hidden=mode!==3;
 $("refresh").disabled=busy;text("title",mode===1?"Meslek merkezi":mode===2?"Ekonomi":data.address?data.name+" · #"+data.address:data.name);
 if(mode===1){
  $("job-grid").replaceChildren();
  jobs.forEach(([name,net,desc],i)=>{const b=document.createElement("button");b.className="job";b.disabled=busy;const title=document.createElement("strong"),detail=document.createElement("span"),pay=document.createElement("span");title.textContent=name;detail.textContent=desc;pay.textContent=i===5?"Müşteri ücreti":money(net)+" net / rota";b.append(title,detail,pay);b.onclick=()=>send(1,i);$("job-grid").append(b)});
 }
 if(mode===2){const left=Math.max(0,3600-data.seconds);text("payday",Math.ceil(left/60)+" dk");text("completed",data.jobs);text("count",data.paydays);text("balance",money(data.bank))}
 if(mode===3){
  const owned=data.owner>0,mine=!!data.mine;
  text("ownership",mine?"Senin":owned?(data.ownerName||"Sahipli"):"Satılık");text("stock",data.stock);text("price",money(data.price));text("biz-bank",money(data.bank));
  text("biz-info",mine?items[data.item]+" satışı · %5 satış vergisi":owned?items[data.item]+" · ödeme banka bakiyesinden":money(data.sale)+" · satın alınabilir özel iş yeri");
  $("purchase").hidden=owned;$("customer").hidden=!owned||mine;$("manage").hidden=!mine;text("buy-business","Satın al · "+money(data.sale));
  $("purchase").hidden=owned||!!data.inside; $("enter-business").hidden=!owned||!data.preset||!!data.inside; $("exit-business").hidden=!data.inside;
  $("enter-business").disabled=busy; $("exit-business").disabled=busy;
  text("till",money(data.cash));text("cost",money(data.cost));$("new-price").min=data.cost;$("new-price").max=data.cost*5;
  if(document.activeElement!==$("new-price"))$("new-price").value=data.price;
  text("sell","Devlete sat · "+money(Math.floor(data.sale*.6)));
  for(const id of ["buy","buy-business","restock","set-price","withdraw","sell"])$(id).disabled=busy;
  $("buy").disabled=busy||!data.stock;$("buy-business").disabled=busy||data.bank<data.sale;$("sell").disabled=busy||data.cash!==0||!!data.inside;
 }
}
function update(raw){try{const next=JSON.parse(raw);if(![1,2,3].includes(next.mode)||!Number.isInteger(next.rev))return;data=next;wait(false);clearInterval(retry);render();$("panel").hidden=false}catch{text("notice","Veri okunamadı.")}}
function close(){if(bridge&&!closed){closed=true;clearInterval(retry);clearTimeout(timeout);bridge.emit("savana:close",1)}}
const input=id=>Number($(id).value);
$("close").onclick=close;$("refresh").onclick=()=>send(8);$("buy-business").onclick=()=>send(2);$("restock").onclick=()=>send(3,input("restock-count"));$("set-price").onclick=()=>send(4,input("new-price"));$("withdraw").onclick=()=>send(5,input("withdraw-amount"));$("sell").onclick=()=>send(6);$("buy").onclick=()=>send(7,input("quantity"));$("enter-business").onclick=()=>send(9);$("exit-business").onclick=()=>send(10);
document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}});document.addEventListener("contextmenu",e=>e.preventDefault(),true);
function handshake(){if(data||closed)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;bridge=b;if(!bound){b.on("savana:economy",update);b.on("savana:notice",m=>{text("notice",m)});b.on("cef:escape_menu",v=>{if(v)close()});bound=true}b.emit("savana:ready",1)}
$("panel").hidden=true;retry=setInterval(handshake,1000);handshake();

