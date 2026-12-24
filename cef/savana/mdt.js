"use strict";
const $=id=>document.getElementById(id);
const ranks=["","Trainee","EMT","Paramedic","Senior Paramedic","Lieutenant","Captain","Battalion Chief","Deputy Chief","Chief"];
const callTypes={1:"112 ACİL",2:"ATEŞLİ SİLAH",3:"YARALI GÖREVLİ",4:"DESTEK"};
let bridge=null,data=null,calls=[],acceptButtons=[],bound=false,closed=false,pending=false;
function showNotice(message){$("notice").textContent=message||""}
function emit(name,...args){if(bridge&&!closed)bridge.emit(name,...args)}
function setPending(value){
 pending=value;
 $("refresh").disabled=value;
 $("duty-toggle").disabled=value||!data;
 $("offer-treatment").disabled=value||!data||!data.duty||Number(data.rank)<2;
 $("patient-history").disabled=value||!data||!data.duty||Number(data.rank)<3;
 for(const button of acceptButtons)button.disabled=value||!data||!data.duty;
}
function sendFaction(op,target=0,value=0,extra=0,name=""){
 if(!data||pending||closed)return;
 setPending(true);showNotice("");
 emit("savana:factionaction",op,target,value,extra,data.rev,name);
}
function patientId(){
 const value=Number($("patient-id").value);
 if(!Number.isInteger(value)||value<0||value>=1000){showNotice("Geçerli bir çevrimiçi oyuncu ID'si gir.");return -1}
 return value
}
function page(name){
 const titles={calls:"Aktif çağrılar",patients:"Hasta kayıtları",personnel:"Personel"};
 for(const button of document.querySelectorAll(".nav-item"))button.classList.toggle("active",button.dataset.page===name);
 for(const key of Object.keys(titles))$(`${key}-page`).hidden=key!==name;
 $("page-title").textContent=titles[name];
}
function timeLabel(seconds){
 const value=Math.max(0,Number(seconds)||0);
 return `${Math.floor(value/3600)} sa ${Math.floor(value%3600/60)} dk`;
}
function drawCalls(){
 const host=$("calls");host.replaceChildren();
 acceptButtons=[];
 $("call-count").textContent=String(calls.length);
 $("stat-calls").textContent=String(calls.length);
 $("empty-calls").hidden=calls.length>0;
 for(const call of calls){
  const card=document.createElement("article");card.className="call-card";
  const top=document.createElement("div");top.className="call-top";
  const type=document.createElement("span");type.className="call-type";type.textContent=`${call.test?"TEST · ":""}${callTypes[call.kind]||"EMS ÇAĞRISI"}`;
  const id=document.createElement("span");id.className="call-id";id.textContent=`ÇAĞRI #${call.id}`;
  top.append(type,id);
  const title=document.createElement("h3");title.textContent=call.test?"Yönetici test çağrısı":call.kind===1?"Yaralı hasta yardım bekliyor":"Acil destek çağrısı";
  const meta=document.createElement("div");meta.className="call-meta";
  const patient=document.createElement("span");patient.textContent=`${call.test?"Test oyuncu":"Hasta"} ID: ${call.target}`;
  const zone=document.createElement("strong");zone.textContent=call.zone||"Konum belirtilmedi";
  meta.append(patient,zone);
  const actions=document.createElement("div");actions.className="call-actions";
  const age=document.createElement("span");age.className="call-age";age.textContent=`${Math.floor((Number(call.age)||0)/60)} dk önce`;
  const button=document.createElement("button");button.className="button primary";button.textContent="Çağrıyı kabul et";
  button.disabled=pending||!data||!data.duty;
  button.onclick=()=>{if(!data.duty){showNotice("Çağrı kabul etmek için EMS mesaisinde olmalısın.");return}setPending(true);emit("savana:mdtaction",1,Number(call.id))};
  acceptButtons.push(button);
  actions.append(age,button);card.append(top,title,meta,actions);host.append(card);
 }
}
function drawPersonnel(){
 const host=$("personnel");host.replaceChildren();
 const members=data&&Array.isArray(data.members)?data.members:[];
 $("empty-personnel").hidden=members.length>0;
 for(const member of members){
  const row=document.createElement("article");row.className="person-row";
  const avatar=document.createElement("span");avatar.className="person-avatar";avatar.textContent=(member.name||"EMS").trim().slice(0,1).toUpperCase();
  const info=document.createElement("div");info.className="person-info";
  const name=document.createElement("strong");name.textContent=member.name||"EMS personeli";
  const rank=document.createElement("small");rank.textContent=`${ranks[Number(member.rank)]||"EMS"} · Oyuncu ID ${Number(member.id)}`;
  const status=document.createElement("span");status.className="person-status";
  const dot=document.createElement("i");dot.className="live-dot";
  const state=document.createElement("span");state.textContent="Çevrimiçi";
  status.append(dot,state);info.append(name,rank);row.append(avatar,info,status);host.append(row);
 }
}
function draw(){
 if(!data||closed)return;
 $("app").hidden=false;
 $("duty-state").classList.toggle("off",!data.duty);
 $("duty-state").lastElementChild.textContent=data.duty?"Mesai açık":"Mesai dışında";
 $("duty-toggle").textContent=data.duty?"Mesaiyi bitir":"Mesaiye başla";
 const ems=data.ems||{};
 $("stat-time").textContent=timeLabel(ems.seconds);
 $("stat-cases").textContent=String(Number(ems.cases)||0);
 $("stat-rank").textContent=ranks[Number(data.rank)]||"EMS personeli";
 drawCalls();drawPersonnel();
}
for(const button of document.querySelectorAll(".nav-item"))button.onclick=()=>page(button.dataset.page);
page("calls");
$("duty-toggle").onclick=()=>sendFaction(22);
$("refresh").onclick=()=>{setPending(true);emit("savana:mdtaction",0,0)};
$("offer-treatment").onclick=()=>{const id=patientId();if(id>=0)sendFaction(41,id,Number($("treatment-type").value))};
$("patient-history").onclick=()=>{const id=patientId();if(id>=0)sendFaction(43,id)};
function close(){if(!closed){closed=true;setPending(false);emit("savana:close",1)}}
$("close").onclick=close;
document.addEventListener("keydown",event=>{if(event.key==="Escape")close()});
function handshake(){
 if(closed)return;
 const candidate=window.cef;
 if(!candidate||typeof candidate.on!=="function"||typeof candidate.emit!=="function")return;
 bridge=candidate;
 if(!bound){
  bridge.on("savana:faction",raw=>{try{const next=JSON.parse(raw);if(!Number.isInteger(next.rev)||!Array.isArray(next.members))throw new Error("Invalid EMS snapshot");data=next;setPending(false);showNotice("");draw()}catch{showNotice("EMS verisi okunamadı.");setPending(false)}});
  bridge.on("savana:mdtcalls",raw=>{try{const next=JSON.parse(raw);if(!Array.isArray(next.calls))throw new Error("Invalid dispatch snapshot");calls=next.calls;setPending(false);drawCalls()}catch{showNotice("Çağrı listesi okunamadı.");setPending(false)}});
  bridge.on("savana:notice",message=>{showNotice(message);setPending(false)});
  bridge.on("cef:escape_menu",value=>{if(value)close()});
  bound=true;
 }
 bridge.emit("savana:ready",1);
}
let handshakeTimer=setInterval(()=>{if(bound){clearInterval(handshakeTimer);return}handshake()},700);
handshake();
