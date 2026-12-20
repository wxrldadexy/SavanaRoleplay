"use strict";
const $=id=>document.getElementById(id);
let bridge=null,loaded=false,closed=false,pending=false,revision=0,data=null,timer,actionTimer,selected=0,rows=[];
const money=n=>"$"+Number(n||0).toLocaleString("tr-TR");
const hex=s=>Array.from(new TextEncoder().encode(s),b=>b.toString(16).padStart(2,"0")).join("");
const decode=s=>{try{return new TextDecoder().decode(Uint8Array.from(s.match(/../g)||[],x=>parseInt(x,16)))}catch{return ""}};
function busy(v){pending=v;clearTimeout(actionTimer);if(v)actionTimer=setTimeout(()=>{busy(false);$("notice").textContent="Yanıt alınamadı. Yenileyebilirsin.";draw()},3000)}
function send(op,id=0,body=""){if(!bridge||!loaded||closed||pending)return;busy(true);$("notice").textContent="";bridge.emit("savana:betaaction",op,id,revision,body);draw()}
function draw(){
 if(!data||closed)return;
 $("panel").hidden=false;$("workshop").hidden=data.mode!==1;$("support").hidden=data.mode!==2;$("title").textContent=data.mode===1?"Kayıt dışı atölye":"Destek merkezi";$("refresh").disabled=pending;
 if(data.mode===1){
  $("supplies").textContent=data.supplies;$("packages").textContent=data.packages;$("balance").textContent=money(data.bank);
  $("production").textContent=data.ready?"Paket hazır":data.wait>0?"Üretim sürüyor · "+data.wait+" sn":"Üretim bekleniyor";
  $("buy").textContent="Malzeme al · "+money(data.cost);$("sell").textContent="Paketi sat · "+money(data.price);
  $("buy").disabled=pending||data.supplies>=20||data.bank<data.cost;$("start").disabled=pending||!data.supplies||data.wait>0||data.ready||data.packages>=20;
  $("collect").disabled=pending||!data.ready||data.packages>=20;$("sell").disabled=pending||!data.packages;
 }else{
  const admin=!!data.admin;
  $("label").textContent=admin?"Çözüm notu":"Destek mesajı";$("submit").textContent=admin?"Seçili talebi kapat":"Talep oluştur";
  $("submit").disabled=pending||(admin?!rows.some(t=>t.id===selected&&t.status===1&&t.mine):rows.some(t=>t.status<2));
  $("tickets").replaceChildren();
  for(const t of rows){
   const card=document.createElement("article");card.className="ticket";
   const title=document.createElement("strong");title.textContent="#"+t.id+" · "+["Bekliyor","İnceleniyor","Kapalı"][t.status]+(admin?" · Karakter #"+t.owner:"");
   const message=document.createElement("p");message.textContent=t.body;
   card.append(title,message);
   if(t.resolution){const note=document.createElement("p");note.textContent="Çözüm: "+t.resolution;card.append(note)}
   if(admin&&t.status===0){const claim=document.createElement("button");claim.textContent="Üstlen";claim.disabled=pending;claim.onclick=()=>send(6,t.id);card.append(claim)}
   if(admin&&t.status===1&&t.mine){const pick=document.createElement("button");pick.textContent=selected===t.id?"Seçili":"Çözüm yaz";pick.disabled=pending;pick.onclick=()=>{selected=t.id;draw()};card.append(pick);const release=document.createElement("button");release.textContent="Sıraya bırak";release.disabled=pending;release.onclick=()=>send(8,t.id);card.append(release)}
   $("tickets").append(card);
  }
 }
}
$("buy").onclick=()=>send(1);$("start").onclick=()=>send(2);$("collect").onclick=()=>send(3);$("sell").onclick=()=>send(4);
$("submit").onclick=()=>{const value=$("body").value.trim(),encoded=hex(value);if(value.length<3||encoded.length>320){$("notice").textContent="3–160 bayt arası mesaj yaz.";return}send(data.admin?7:5,data.admin?selected:0,encoded)};
$("refresh").onclick=()=>send(0);
function close(){if(bridge&&!closed){closed=true;clearInterval(timer);clearTimeout(actionTimer);bridge.emit("savana:close",1)}}$("close").onclick=close;document.addEventListener("keydown",e=>{if(e.key==="Escape")close()});
function handshake(){
 if(loaded||closed||!window.cef)return;
 if(!bridge){bridge=window.cef;bridge.on("savana:beta",raw=>{try{const d=JSON.parse(raw);if(closed||![1,2].includes(d.mode)||!Number.isInteger(d.rev))return;data=d;revision=d.rev;rows=[];loaded=true;clearInterval(timer);if(d.mode===1){busy(false);draw()}}catch{}});bridge.on("savana:ticket",(id,owner,status,mine,body,resolution)=>{if(data?.mode===2&&rows.length<8&&Number.isInteger(id)&&[0,1,2].includes(status))rows.push({id,owner,status,mine,body:decode(body),resolution:decode(resolution)})});bridge.on("savana:betaend",rev=>{if(!closed&&rev===revision){busy(false);draw()}});bridge.on("savana:notice",message=>{if(!closed){$("notice").textContent=message;busy(false);draw()}});bridge.on("cef:escape_menu",v=>{if(v)close()})}
 bridge.emit("savana:ready",1);
}
timer=setInterval(handshake,1000);handshake();
