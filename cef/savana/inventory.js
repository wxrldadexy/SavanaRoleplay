"use strict";
// Prevent Chromium native context menus; leave Savana item handlers active.
document.addEventListener("contextmenu",e=>e.preventDefault(),{capture:true});
const $=id=>document.getElementById(id), names=["Su","Hamburger","Bandaj","Telefon","Kimlik","Silah ruhsatı","Ehliyet","Silah","Mühimmat","Maymuncuk"], desc=["Susuzluğu 30 puana kadar giderir. Birer adet kullanılır.","Açlığı 25 puana kadar giderir. Birer adet kullanılır.","Yaralı olduğunda kullan. Her işlemde bir adet.","Savana Mobil. Kullan veya /t ile aç.","Karakter kimliği. Yalnızca yakındaki oyuncuya gösterilebilir.","Kayıtlı silah ruhsatı. Yakındaki oyuncuya gösterilebilir.","Tek tip sürücü belgesi. Yakındaki oyuncuya gösterilebilir.","Kayıtlı silah. Kullan ile kuşan veya kaldır.","Kuşanılan kayıtlı silah için mühimmat.","Yakındaki kilitli ev veya araç için kullan."];
const documentItem=item=>[4,5,6,10].includes(item);let equipped=0,badge=0;
const docSlots=[4,6,5,10,-1],docName=item=>item===10?(badge===10?"Polis rozeti":"Sağlık rozeti"):names[item];
const keyName=k=>k.house?"Konut #"+k.house+" anahtarı":(k.plate?"SVN"+String(k.plate).padStart(5,"0"):"Araç #"+k.vehicle)+" anahtarı";
let bridge=null, received=false,bound=false,retry=0,busy=true,quantities=Array(names.length).fill(0),layout=Array.from({length:20},(_,i)=>i<names.length?i:-1),selected=null,drag=null,character=0,near=[],targetId=null,nearNames=new Map(),nearTimer=0,actionTimer=0,closed=false,storage={kind:0,id:0,q:[0,0,0]},keys=[];
const canTransfer=item=>[0,1,2].includes(item);
function save(){try{localStorage.setItem("savana.inv."+character,JSON.stringify(layout))}catch{}}
function restore(){layout=Array.from({length:20},(_,i)=>i<names.length?i:-1);try{const a=JSON.parse(localStorage.getItem("savana.inv."+character));if(Array.isArray(a)&&a.length===20&&a.every(x=>Number.isInteger(x)&&x>=-1&&x<names.length)&&a.filter(x=>x>=0).every((x,_,all)=>all.filter(y=>y===x).length===1)){layout=a;names.forEach((_,i)=>{if(!documentItem(i)&&!layout.includes(i))layout[layout.indexOf(-1)]=i})}}catch{}layout=layout.map(i=>documentItem(i)||i===7||i===8?-1:i)}
const el=(tag,cls,text)=>{const a=document.createElement(tag);if(cls)a.className=cls;if(text!==undefined)a.textContent=text;return a};
function icon(item){if(item>=5){const n=el("span","item-icon new-icon",["▣","▤","◈","▥","⚿"][item-5]);return n}const img=el("img","item-icon");img.src=window.savanaIcons[item];img.alt=names[item];img.draggable=false;return img}
// Select in place so keyboard focus and the active right-click target survive.
function selectedNode(){
  if(!selected)return null;
  if(selected.type==="inv")return documentItem(selected.id)?$("document-list").children[docSlots.indexOf(selected.id)]:$("slots").children[layout.indexOf(selected.id)];
  if(selected.type==="storage")return $("storage-slots").children[selected.id];
  return $("key-list").children[keys.findIndex(k=>k.id===selected.id)];
}
function select(s){
  const previous=selectedNode();
  selected=s;
  const current=selectedNode();
  if(previous!==current){
    previous?.classList.remove("selected");
    current?.classList.add("selected");
  }
  $("amount").value=1;
  renderDetails();
}
function selectedData(){if(!selected)return null;if(selected.type==="inv"&&selected.id===10&&badge)return {item:10,qty:1};if(selected.type==="inv"&&quantities[selected.id]>0)return {item:selected.id,qty:quantities[selected.id]};if(selected.type==="storage"&&storage.kind&&storage.q[selected.id]>0)return {item:selected.id,qty:storage.q[selected.id]};return null}
function currentAmount(){return Number($("amount").value)}
function waitAction(){busy=true;clearTimeout(actionTimer);actionTimer=setTimeout(()=>{if(!closed&&busy){busy=false;$("notice").textContent="Yanıt alınamadı. Yenile ile kontrol et.";renderDetails()}},8000)}
function operation(action){if(selected?.type==="key"){const target=targetId;if(action!==3||busy||!bridge||targetId===null||!near.includes(target)||!keys.some(k=>k.id===selected.id&&k.vehicle>0))return;waitAction();renderDetails();bridge.emit("savana:keygive",selected.id,target);return}const d=selectedData(),amt=action===1||documentItem(d?.item)||d?.item===7?1:currentAmount(),target=targetId;if(busy||!d||!bridge)return;if(!Number.isInteger(amt)||amt<1||amt>d.qty){$("notice").textContent="Geçerli miktar gir.";return;}if(action===3&&(targetId===null||!near.includes(target))){$("notice").textContent="Yakındaki oyuncuyu seç.";return;}if((action!==1&&action!==3)||selected.type!=="inv")return;if(documentItem(d.item)){if(action!==3)return;waitAction();hideContext();renderDetails();if(d.item===4)bridge.emit("savana:docshow",target);else bridge.emit("savana:licenseshow",target,d.item===10?badge:d.item+1);return}if(d.item===8&&action===1)return;if(action===3&&!canTransfer(d.item))return;waitAction();hideContext();renderDetails();bridge.emit("savana:action",action,selected.id,amt,action===3?target:-1)}
function transferStorage(){const d=selectedData(),amt=currentAmount();if(!bridge||busy||!storage.kind||storage.kind===3||!d||!canTransfer(d.item)||!Number.isInteger(amt)||amt<1||amt>d.qty)return;waitAction();hideContext();renderDetails();bridge.emit("savana:storage",storage.kind,storage.id,d.item,amt,selected.type==="inv"?1:2)}
function hideContext(){$("context").hidden=true}
function menu(e,s){e.preventDefault();e.stopPropagation();hideContext();if(busy)return;select(s);const box=$("context");box.replaceChildren();const d=selectedData();if(!d)return;const add=(label,action)=>{const b=el("button","",label);b.onclick=()=>{hideContext();if(action===3){$("target").children[0]?.focus();return}operation(action)};box.append(b)};if(s.type==="inv"){if(documentItem(d.item))add("Göster",3);else{if(d.item!==8)add(d.item===7?(equipped?"Kaldır":"Kuşan"):"Kullan",1);if(canTransfer(d.item))add("Oyuncuya ver…",3)}}if(storage.kind&&storage.kind!==3&&canTransfer(d.item)){const b=el("button","",s.type==="inv"?"Depoya koy…":"Envantere al…");b.onclick=()=>{hideContext();$("amount").focus()};box.append(b)}box.hidden=false;box.style.left=Math.max(5,Math.min(e.clientX,window.innerWidth-box.offsetWidth-5))+"px";box.style.top=Math.max(5,Math.min(e.clientY,window.innerHeight-box.offsetHeight-5))+"px"}
function renderDetails(){$("give").textContent="Ver";if(selected?.type==="key"){const k=keys.find(k=>k.id===selected.id);if(k){$("title").textContent=keyName(k);$("description").textContent=k.house?"Kira süresince geçerli, devredilemez.":"Bu anahtarı yakınındaki bir oyuncuya verebilirsin.";$("amount").value=1;$("amount").disabled=true;$("use").disabled=true;$("give").disabled=busy||targetId===null||!k.vehicle;$("storage-transfer").hidden=true;$("refresh").disabled=busy;return}selected=null}const d=selectedData();if(!d)selected=null;$("title").textContent=d?docName(d.item):"Eşya seç";$("description").textContent=d?(selected?.type==="storage"&&d.item===7?"Seri no: SV-W"+String(storage.serial||0).padStart(6,"0"):(d.item===10?"Departman üyeliğine bağlı rozet.":desc[d.item])):"Bir eşyaya sağ tıklayarak işlem menüsünü aç.";$("amount").max=d?d.qty:1;if(!d||currentAmount()>d.qty)$("amount").value=1;const disabled=busy||!d;const isDocument=documentItem(d?.item);$("amount").disabled=disabled||isDocument;const fromStorage=selected?.type==="storage";$("use").textContent=d?.item===7?(equipped?"Kaldır":"Kuşan"):"Kullan";$("use").disabled=disabled||fromStorage||isDocument||d?.item===8;$("give").textContent=isDocument?"Göster":"Ver";$("give").disabled=disabled||fromStorage||(!isDocument&&!canTransfer(d?.item))||targetId===null;$("storage-transfer").hidden=!storage.kind||storage.kind===3;$("storage-transfer").disabled=disabled||!canTransfer(d?.item);$("storage-transfer").textContent=fromStorage?"Envantere al":(storage.kind===2?"Bagaja koy":"Depoya koy");$("refresh").disabled=busy}

function renderTargets(){
  if(!near.includes(targetId))targetId=near.length===1?near[0]:null;
  const box=$("target");
  box.replaceChildren();
  if(!near.length){box.append(el("p","","3 metre içinde uygun oyuncu yok."));return}
  for(const id of near){
    const b=el("button","", (nearNames.get(id)||"Oyuncu")+" (#"+id+")");
    b.type="button";
    b.setAttribute("aria-pressed",String(id===targetId));
    b.onclick=()=>{
      if(busy||id===targetId)return;
      const previous=box.children[near.indexOf(targetId)];
      previous?.setAttribute("aria-pressed","false");
      targetId=id;
      b.setAttribute("aria-pressed","true");
      renderDetails();
    };
    box.append(b);
  }
}
function readNearby(rows){
  const next=new Map();
  if(Array.isArray(rows))for(const row of rows){
    const id=typeof row==="number"?row:row?.id;
    if(Number.isInteger(id)&&id>=0)next.set(id,typeof row?.name==="string"?row.name:"Oyuncu");
  }
  // Preserve order as well as names, including the valid player ID zero.
  const ids=[...next.keys()];
  if(ids.length===near.length&&ids.every((id,i)=>near[i]===id&&nearNames.get(id)===next.get(id)))return false;
  nearNames=next;
  near=ids;
  return true;
}
function nearbyUpdate(raw){try{if(readNearby(JSON.parse(raw))){renderTargets();renderDetails()}}catch{}}
function renderSlots(){
  const slots=$("slots");
  slots.replaceChildren();
  layout.forEach((item,i)=>{
    const present=item>=0&&!documentItem(item)&&quantities[item]>0;
    const s=el("div","slot"+(present&&selected?.type==="inv"&&selected.id===item?" selected":""));
    s.tabIndex=0;
    s.draggable=present&&!busy;
    s.append(el("span","num",i+1));
    if(present)s.append(icon(item),el("span","name",names[item]),el("span","qty","×"+quantities[item]));
    s.onclick=()=>select(present?{type:"inv",id:item}:null);
    s.onkeydown=e=>{if(e.key==="Enter")s.onclick()};
    s.oncontextmenu=e=>{if(present)menu(e,{type:"inv",id:item});else hideContext()};
    s.ondragstart=e=>{drag={type:"inv",id:item,index:i};e.dataTransfer.setData("text/plain","item")};
    s.ondragover=e=>{e.preventDefault();s.classList.add("over")};
    s.ondragleave=()=>s.classList.remove("over");
    s.ondragend=()=>{
      if(!drag)return;
      drag=null;
      for(const slot of slots.children)slot.classList.remove("over");
    };
    s.ondrop=e=>{
      e.preventDefault();
      e.stopPropagation();
      s.classList.remove("over");
      if(drag?.type==="inv"&&drag.index!==i){
        [layout[i],layout[drag.index]]=[layout[drag.index],layout[i]];
        save();
        renderSlots();
      }
      drag=null;
    };
    slots.append(s);
  });
}
const emsNames=["Bandaj","Tıbbi çanta","Turnike","Atel","Oksijen","Defibrilatör","Sedye"];
function emsTransfer(item,direction,amount=1){if(busy||!bridge||storage.kind!==3||item<0||item>=7||amount<1)return;waitAction();renderDetails();bridge.emit("savana:storage",3,storage.id,item,amount,direction)}
function emsDrop(e,direction){e.preventDefault();try{const d=JSON.parse(e.dataTransfer.getData("application/savana-ems"));if(d.direction===direction)emsTransfer(d.item,direction,1)}catch{}}
function emsSlot(item,qty,direction){const s=el("div","slot ems-slot");s.append(el("span","num",item+1),el("span","name",emsNames[item]),el("span","qty",direction===2?"∞":("×"+qty)));s.draggable=direction===2||qty>0;s.ondragstart=e=>{e.dataTransfer.setData("application/savana-ems",JSON.stringify({item,direction}));e.dataTransfer.effectAllowed="move"};const b=el("button","",direction===2?"Al":"İade et");b.disabled=busy||(direction===1&&!qty);b.onclick=()=>emsTransfer(item,direction);s.append(b);return s}
function renderEMS(){const panel=$("storage-panel"),slots=$("storage-slots");$("storage-title").textContent="Hastane deposu";$("storage-weight").textContent="Sınırsız stok";slots.replaceChildren();slots.ondragover=e=>e.preventDefault();slots.ondrop=e=>emsDrop(e,1);for(let i=0;i<7;i++)slots.append(emsSlot(i,storage.q[i],2));
let kit=$("ems-kit");if(!kit){kit=el("section","ems-kit");kit.id="ems-kit";$("slots").after(kit)}kit.hidden=false;kit.replaceChildren(el("h3","","EMS ekipman çantası"));const grid=el("div","ems-grid");for(let i=0;i<7;i++)grid.append(emsSlot(i,storage.kit[i],1));kit.append(grid);kit.ondragover=e=>e.preventDefault();kit.ondrop=e=>emsDrop(e,2);panel.hidden=false}
function render(){
renderSlots();
const oldkit=$("ems-kit");if(oldkit)oldkit.hidden=storage.kind!==3;
$("document-list").replaceChildren();docSlots.forEach(item=>{const present=item===10?!!badge:item>=0&&quantities[item]>0;const button=el("button","key-item"+(present&&selected?.type==="inv"&&selected.id===item?" selected":""));button.append(el("span","key-symbol","▣"),el("span","key-info",item===-1?"Boş":item===10&&!badge?"Rozet":docName(item)));button.disabled=busy||!present;button.onclick=()=>select({type:"inv",id:item});button.oncontextmenu=e=>{if(present)menu(e,{type:"inv",id:item})};$("document-list").append(button)});
$("key-panel").hidden=false;$("key-count").textContent=keys.length+" / 5";$("key-list").replaceChildren();keys.forEach(k=>{const button=el("button","key-item"+(selected?.type==="key"&&selected.id===k.id?" selected":""));button.append(el("span","key-symbol","⚿"),el("span","key-info",keyName(k)));button.disabled=busy;button.onclick=()=>select({type:"key",id:k.id});$("key-list").append(button)});for(let i=keys.length;i<5;i++){$("key-list").append(el("span","key-item empty","Boş"))}
const panel=$("storage-panel");panel.hidden=!storage.kind;$("inventory").classList.toggle("has-storage",!!storage.kind);
$("storage-title").textContent=storage.kind===2?"Araç bagajı":"Ev deposu";
$("storage-weight").textContent=(storage.q.reduce((sum,q,i)=>sum+q*([500,250,100,180,20,20,20,1500,15][i]||0),0)/1000).toFixed(2)+" kg"+(storage.kind===2?" / 50 kg":"");
$("storage-slots").replaceChildren();$("storage-slots").ondragover=null;$("storage-slots").ondrop=null;if(storage.kind&&storage.kind!==3)storage.q.forEach((qty,item)=>{const s=el("div","slot"+(qty>0&&selected?.type==="storage"&&selected.id===item?" selected":""));s.tabIndex=0;s.hidden=![0,1,2,7,8].includes(item);s.append(el("span","num",item+1));if(qty>0)s.append(icon(item),el("span","name",item===7?({22:"Tabanca",25:"Pompalı",28:"Hafif silah"})[storage.model]||"Silah":names[item]),el("span","qty","×"+qty));s.onclick=()=>select(qty>0?{type:"storage",id:item}:null);s.onkeydown=e=>{if(e.key==="Enter")s.onclick()};s.oncontextmenu=e=>{if(qty>0)menu(e,{type:"storage",id:item});else hideContext()};$("storage-slots").append(s)});
if(storage.kind===3)renderEMS();renderDetails();if(storage.kind===3)$("storage-transfer").hidden=true}
function update(raw){try{const d=JSON.parse(raw);if(!Array.isArray(d.q)||![5,9,names.length].includes(d.q.length))return;if(character!==d.id){character=d.id;restore()}quantities=Array.from({length:names.length},(_,i)=>d.q[i]||0);equipped=d.equipped||0;badge=[10,11].includes(d.badge)?d.badge:0;names[7]=({22:"Tabanca",25:"Pompalı",28:"Hafif silah"})[d.weaponModel]||"Silah";desc[7]=d.serial>0?"Seri no: SV-W"+String(d.serial).padStart(6,"0")+". Kullan ile kuşan veya kaldır.":"Kayıtlı silah.";if(readNearby(d.near))renderTargets();keys=Array.isArray(d.keys)?d.keys.filter(k=>Number.isInteger(k.id)&&k.id!==0&&((k.id<0&&k.house>0)||(k.id>0&&k.vehicle>0))):[];const next=d.storage&&[1,2,3].includes(d.storage.kind)&&Array.isArray(d.storage.q)&&[3,7,9].includes(d.storage.q.length)&& (d.storage.kind!==3||Array.isArray(d.storage.kit)&&d.storage.kit.length===7)?d.storage:{kind:0,id:0,q:[0,0,0]};if(next.kind!==storage.kind||next.id!==storage.id){if(selected?.type==="storage")selected=null;hideContext()}storage=next;busy=false;clearTimeout(actionTimer);received=true;clearInterval(retry);$("weight").textContent=(d.weight/1000).toFixed(2)+" / 10.00 kg";$("fill").style.width=Math.min(100,d.weight/100)+"%";$("cash").textContent="Nakit: $"+d.cash;render();$("inventory").hidden=false}catch{$("notice").textContent="Envanter verisi okunamadı."}}
function close(){if(bridge&&!closed){closed=true;clearInterval(nearTimer);clearInterval(retry);clearTimeout(actionTimer);bridge.emit("savana:close",1)}}
$("close").onclick=close;document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}});document.addEventListener("click",e=>{if(!$("context").contains(e.target))hideContext()});document.addEventListener("contextmenu",e=>{if(!$("context").contains(e.target))hideContext()});
$("storage-transfer").onclick=transferStorage;$("use").onclick=()=>operation(1);$("give").onclick=()=>operation(3);$("refresh").onclick=()=>{if(bridge&&!busy){waitAction();renderDetails();bridge.emit("savana:refresh",1)}};
function handshake(){if(received)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;bridge=b;try{if(!bound){b.on("savana:inventory",update);b.on("savana:nearby",nearbyUpdate);b.on("savana:notice",msg=>{$("notice").textContent=msg;busy=false;clearTimeout(actionTimer);renderDetails()});b.on("cef:escape_menu",visible=>{if(visible)close()});bound=true}b.emit("savana:ready",1)}catch{$("notice").textContent="CEF bağlantısı bekleniyor."}}
$("inventory").hidden=true;renderTargets();render();retry=setInterval(handshake,1000);nearTimer=setInterval(()=>{if(bridge&&received&&!closed&&!busy&&!document.hidden)bridge.emit("savana:nearby",1)},2000);handshake();


