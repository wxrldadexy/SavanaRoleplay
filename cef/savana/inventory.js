"use strict";
const $=id=>document.getElementById(id);
let bridge=null, handshakeTimer=0, handshakeBound=false;
const names=["Su","Sandviç","Bandaj","Telefon","Kimlik"], symbols=["◈","▤","✚","▣","▱"], desc=["İçilebilir su.","Yiyecek.","Yaralı olduğunda kullan.","Telefon sistemi henüz etkin değil.","Karakter kimliği."];
let quantities=[0,0,0,0,0],layout=Array.from({length:20},(_,i)=>i<5?i:-1),selected=-1,drag=-1,busy=true,character=0, received=false;
function save(){try{localStorage.setItem("savana.inv."+character,JSON.stringify(layout));}catch{}}
function restore(){try{const a=JSON.parse(localStorage.getItem("savana.inv."+character));if(Array.isArray(a)&&a.length===20&&a.every(x=>Number.isInteger(x)&&x>=-1&&x<5)&&names.every((_,i)=>a.filter(x=>x===i).length===1))layout=a;}catch{}}
function render(){ $("slots").replaceChildren();layout.forEach((item,i)=>{const present=item>=0&&quantities[item]>0;const s=document.createElement("div");s.className="slot"+(present&&selected===item?" selected":"");s.tabIndex=0;s.draggable=present;const num=document.createElement("span");num.className="num";num.textContent=i+1;s.append(num);if(present){const icon=document.createElement("span");icon.className="symbol";icon.textContent=symbols[item];const name=document.createElement("span");name.className="name";name.textContent=names[item];const count=document.createElement("span");count.className="qty";count.textContent="×"+quantities[item];s.append(icon,name,count);}function choose(){selected=present?item:-1;render()}s.onclick=choose;s.onkeydown=e=>{if(e.key==="Enter"||e.key===" ")choose()};s.ondragstart=e=>{drag=i;e.dataTransfer.setData("text/plain",String(i));e.dataTransfer.effectAllowed="move"};s.ondragover=e=>{e.preventDefault();s.classList.add("over")};s.ondragleave=()=>s.classList.remove("over");s.ondragend=()=>{drag=-1;render()};s.ondrop=e=>{e.preventDefault();if(drag>=0){[layout[i],layout[drag]]=[layout[drag],layout[i]];drag=-1;save();render()}};$("slots").append(s)});const ok=selected>=0&&quantities[selected]>0;$("title").textContent=ok?names[selected]:"Eşya seç";$("description").textContent=ok?desc[selected]:"Bir slota tıkla veya eşyaları sürükleyerek düzenle.";$("use").disabled=busy||!ok;}
function update(raw){try{const d=JSON.parse(raw);if(!Array.isArray(d.q)||d.q.length!==5)return;if(character!==d.id){character=d.id;restore()}quantities=d.q;busy=false;received=true;if(handshakeTimer){clearInterval(handshakeTimer);handshakeTimer=0;}$("weight").textContent=(d.weight/1000).toFixed(2)+" / 10.00 kg";$("fill").style.width=Math.min(100,d.weight/100)+"%";$("cash").textContent="Nakit: $"+d.cash;render()}catch{$("notice").textContent="Envanter verisi okunamadı."}}
function close(){if(bridge)bridge.emit("savana:close",1);else document.querySelector("main").hidden=true}
$("close").onclick=close;document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}});
$("use").onclick=()=>{if(busy||selected<0)return;if(bridge){busy=true;render();bridge.emit("savana:use",selected)}else{$("notice").textContent="Önizleme modu."}};
render();
function handshake(){
    if(received)return;
    const b=window.cef;
    if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;
    bridge=b;
    try{
        if(!handshakeBound){
            bridge.on("savana:inventory",update);
            bridge.on("savana:notice",msg=>{$("notice").textContent=msg;busy=false;render()});
            handshakeBound=true;
        }
        bridge.emit("savana:ready",1);
    }catch(e){$("notice").textContent="CEF bağlantısı bekleniyor.";}
}
handshakeTimer=setInterval(handshake,1000);
handshake();
if(location.protocol==="file:"||location.hostname==="localhost"){
    clearInterval(handshakeTimer);handshakeTimer=0;
    update(JSON.stringify({id:0,q:[2,2,2,1,1],weight:1900,cash:250}));
}
