"use strict";
const $=id=>document.getElementById(id);let bridge=null,loaded=false,players=[],selected=null,level=0,pending=0,retry;
const buttons=[...document.querySelectorAll("[data-op]")];
function render(){ $("tabbilling").hidden=level!==2;$("tabfactions").hidden=level!==2;$("tabhouses").hidden=level!==2;$("tabbusinesses").hidden=level!==2;const q=$("search").value.toLocaleLowerCase("tr-TR");$("players").replaceChildren();players.filter(p=>String(p.id).includes(q)||p.name.toLocaleLowerCase("tr-TR").includes(q)).forEach(p=>{const b=document.createElement("button");b.textContent=p.id+" · "+p.name;b.classList.toggle("selected",selected?.id===p.id);b.onclick=()=>{selected=p;pending=0;$("confirm").hidden=true;render()};$("players").append(b)});$("target").textContent=selected?selected.name+" · ID "+selected.id:"Oyuncu seçin";$("role").textContent=level===2?"Yönetici":"Moderatör";buttons.forEach(b=>b.disabled=!selected||!loaded||(b.dataset.owner==="1"&&level!==2));}
function snapshot(raw){try{const d=JSON.parse(raw);if(!Array.isArray(d.players)||![1,2].includes(d.level))return;players=d.players.filter(p=>Number.isInteger(p.id)&&Number.isInteger(p.generation)&&typeof p.name==="string");level=d.level;selected=players.find(p=>p.id===selected?.id&&p.generation===selected?.generation)||null;loaded=true;clearInterval(retry);$("notice").textContent="İşlemden sonra panel kapanır. Tekrar açmak için /admin.";render()}catch{ $("notice").textContent="Veri okunamadı."}}
function send(op){if(!bridge||!selected||!loaded)return;let n=Number($("amount").value),item=Number($("item").value);if([1,2,8,9,10,11,15,16,17,18,19,20,22,23,24,25,26].includes(op))n=0;if(!Number.isInteger(n)||n<0||n>1000000||([3,4,7,14,21,27].includes(op)&&n>100)||([3,5,6,7,14,21].includes(op)&&n<1)){ $("notice").textContent="Geçersiz miktar.";return;}loaded=false;render();bridge.emit("savana:adminaction",op,selected.id,selected.generation,n,item)}
buttons.forEach(b=>b.onclick=()=>{let op=Number(b.dataset.op);if([8,19,23,25,26].includes(op)){pending=op;$("confirm").hidden=false}else send(op)});$("yes").onclick=()=>{if(pending)send(pending);pending=0;$("confirm").hidden=true};$("no").onclick=()=>{pending=0;$("confirm").hidden=true};$("search").oninput=render;
function close(){if(bridge)bridge.emit("savana:close",1)}$("close").onclick=close;$("refresh").onclick=()=>{if(bridge)bridge.emit("savana:ready",1)};document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}});document.addEventListener("contextmenu",e=>e.preventDefault(),{capture:true});
function handshake(){if(loaded)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;if(!bridge){bridge=b;b.on("savana:admin",snapshot);b.on("savana:newsstart",newsStart);b.on("savana:newsrow",newsRow);b.on("savana:newsend",newsEnd);b.on("savana:billingconfig",(...values)=>values.forEach((v,i)=>{$("bill-config-"+i).value=v}));b.on("savana:notice",msg=>{$("notice").textContent=msg;loaded=true;render()});b.on("cef:escape_menu",visible=>{if(visible)close()})}b.emit("savana:ready",1)}
render();retry=setInterval(handshake,1000);handshake();
function tab(name){for(const id of ["playersection","housesection","businesssection","billingsection","newssection"])$(id).hidden=id!==name;} $("tabplayers").onclick=()=>tab("playersection");$("tabhouses").onclick=()=>{if(level===2)tab("housesection")};$("tabbusinesses").onclick=()=>{if(level===2)tab("businesssection")};function houseSend(op){if(!bridge||level!==2||!loaded)return;const id=Number($("houseid").value),v=Number($("housevalue").value);if(!Number.isInteger(id)||id<0||id>1000000||!Number.isInteger(v)||v<0||v>1000000)return;bridge.emit("savana:adminhouse",op,id,v)}document.querySelectorAll("[data-house]").forEach(b=>b.onclick=()=>{let op=Number(b.dataset.house);if(op===8)$("houseconfirm").hidden=false;else houseSend(op)});$("houseyes").onclick=()=>houseSend(8);$("houseno").onclick=()=>$("houseconfirm").hidden=true;
let bizPending=0;
function bizSend(op){
 if(!bridge||level!==2||!loaded)return;
 const id=Number($("bizid").value),v=Number($("bizvalue").value),item=Number($("bizitem").value),preset=Number($("bizpreset").value),name=$("bizname").value.trim();
 if(!Number.isInteger(id)||id<0||id>1000000||!Number.isInteger(v)||v<0||v>1000000||![1,2,3].includes(item)||![0,1,2,3].includes(preset)||name.length>40||((op===5||name)&&!(/^[A-Za-z0-9 _-]{3,40}$/.test(name)))){$("notice").textContent="Geçersiz değer veya isim.";return;}
 if(op===10&&(v<1||v>16)){$("notice").textContent="Liste sayfası 1–16 olmalı.";return;}
 loaded=false;bridge.emit("savana:adminbusiness",op,id,v,item,preset,name);
}
document.querySelectorAll("[data-biz]").forEach(b=>b.onclick=()=>{let op=Number(b.dataset.biz);if(op===7||op===9){bizPending=op;$("bizconfirm").hidden=false}else bizSend(op)});
$("bizyes").onclick=()=>{if(bizPending)bizSend(bizPending);bizPending=0;$("bizconfirm").hidden=true};
$("bizno").onclick=()=>{bizPending=0;$("bizconfirm").hidden=true};

$("tabfactions").onclick=()=>{if(bridge&&loaded&&level===2)bridge.emit("savana:factionadmin",1)};

$("tabsupport").onclick=()=>{if(bridge&&loaded&&level)bridge.emit("savana:betaadmin",1)};


$("tabbilling").onclick=()=>{if(level===2){tab("billingsection");if(bridge)bridge.emit("savana:adminaction",29,0,0,0,0)}};
document.querySelectorAll("[data-bill-config]").forEach(b=>b.onclick=()=>{if(!bridge||level!==2)return;const field=Number(b.dataset.billConfig),value=Number($("bill-config-"+field).value);if(!Number.isInteger(value)||value<0)return;bridge.emit("savana:adminaction",28,0,0,value,field)});

var newsRows=[];
function newsStart(){newsRows=[]}
function newsRow(id,cat,status,fee,name,hex,reason){newsRows.push({id,cat,status,fee,name,hex,reason})}
function newsEnd(){const w=$("newsreview");if(!w)return;w.replaceChildren();for(const r of newsRows){const box=document.createElement("div"),txt=document.createElement("p"),reason=document.createElement("input"),yes=document.createElement("button"),no=document.createElement("button");txt.textContent="#"+r.id+" · "+r.name+" · $"+r.fee+" · "+new TextDecoder().decode(Uint8Array.from(r.hex.match(/../g)||[],v=>parseInt(v,16)));reason.placeholder="Ret gerekçesi";yes.textContent="Onayla ve yayınla";no.textContent="Reddet";const send=(op,hex)=>{yes.disabled=no.disabled=true;bridge.emit("savana:newsaction",op,r.id,hex)};yes.onclick=()=>send(2,"");no.onclick=()=>{const hex=Array.from(new TextEncoder().encode(reason.value.trim()),n=>n.toString(16).padStart(2,"0")).join("");if(hex.length>=6&&hex.length<=220)send(3,hex);else $("notice").textContent="Geçerli gerekçe yaz."};box.append(txt,reason,yes,no);w.append(box)}if(!newsRows.length)w.textContent="Bekleyen reklam yok."}
if($("tabnews"))$("tabnews").onclick=()=>{if(level&&bridge&&loaded){tab("newssection");bridge.emit("savana:newsaction",0,0,"")}};
if($("newsrefresh"))$("newsrefresh").onclick=()=>{if(level&&bridge)bridge.emit("savana:newsaction",0,0,"")};
