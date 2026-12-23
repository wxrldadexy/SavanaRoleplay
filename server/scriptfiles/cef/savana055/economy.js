"use strict";
const $=id=>document.getElementById(id),money=n=>"$"+Number(n).toLocaleString("tr-TR");
const jobs=[["Kamyon şoförlüğü",306,"Yük taşıma"],["Çöp toplayıcılığı",252,"Toplama rotası"],["Kargo dağıtımı",216,"Teslimat rotası"],["Otobüs şoförlüğü",270,"Hat durakları"],["Balıkçılık",162,"İskele noktaları"],["Taksicilik",0,"Gerçek oyuncu çağrıları"]];
let bridge=null,data=null,bound=false,busy=true,closed=false,retry=0,timeout=0;
function text(id,v){$(id).textContent=String(v)}
function wait(value){busy=value;clearTimeout(timeout);if(value)timeout=setTimeout(()=>{busy=false;pendingEdit=null;text("notice","Yanıt alınamadı. Tekrar onayla veya menüyü yenile.");render()},8000);}
function send(action,amount=0){if(!bridge||!data||busy||closed||!Number.isInteger(amount)||amount<0||amount>1000000)return;wait(true);render();bridge.emit("savana:economyaction",action,amount,data.rev)}
let bizPage="main",nameBiz=null,nameDirty=false,priceDirty=false,pendingEdit=null;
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
  text("till",money(data.cash));
  if(nameBiz!==data.id||!mine||!inside){nameBiz=data.id;nameDirty=false;priceDirty=false;pendingEdit=null;}
  if(!priceDirty&&document.activeElement!==$("new-price"))$("new-price").value=String(data.fee);
  if(!nameDirty&&document.activeElement!==$("biz-name"))$("biz-name").value=data.name;
  for(const id of ["set-price","biz-door","withdraw","biz-rename"])$(id).disabled=busy||!mine||!inside;
 }
}
function update(raw){try{
 const next=JSON.parse(raw);if(![1,2,3].includes(next.mode)||!Number.isInteger(next.rev))return;
 if(data&&next.rev<data.rev)return;
 if(pendingEdit&&next.mode===3&&next.id===pendingEdit.id&&next.rev>pendingEdit.rev){
  const edit=pendingEdit,confirmed=edit.kind==="name"?next.name===edit.value:next.fee===edit.value;
  pendingEdit=null;
  if(confirmed){if(edit.kind==="name")nameDirty=false;else priceDirty=false;text("notice",edit.kind==="name"?"İş yeri adı kaydedildi.":"Giriş ücreti kaydedildi.");}
  else text("notice","Değer henüz kaydedilmedi. Tekrar onayla.");
 }
 if(next.mode!==3){nameBiz=null;nameDirty=priceDirty=false;pendingEdit=null;bizPage="main";}
 data=next;wait(false);clearInterval(retry);render();$("panel").hidden=false;
 }catch{text("notice","Veri okunamadı.")}}
function close(){if(bridge&&!closed){closed=true;clearInterval(retry);clearTimeout(timeout);bridge.emit("savana:close",1)}}
const input=id=>Number($(id).value);
function canEdit(){return bridge&&data&&!busy&&!closed&&data.mode===3&&data.mine&&data.inside&&bizPage==="operations"}
function requestEditFocus(){if(bridge&&data&&!closed&&data.mode===3&&data.mine&&data.inside&&bizPage==="operations")bridge.emit("savana:bizfocus",data.rev)}
$("biz-rename").onclick=()=>{
 if(!canEdit())return;
 const name=$("biz-name").value.trim();
 if(!/^[A-Za-z0-9 _-]{3,40}$/.test(name)){text("notice","Ad 3–40 karakter olmalı; harf, rakam, boşluk, - ve _ kullan.");return;}
 nameDirty=true;$("biz-name").value=name;pendingEdit={kind:"name",value:name,id:data.id,rev:data.rev};text("notice","Kaydediliyor…");wait(true);render();bridge.emit("savana:bizrename",data.rev,name);
};
$("set-price").onclick=()=>{
 if(!canEdit())return;
 const raw=$("new-price").value.trim(),price=Number(raw);
 if(!/^\d{3}$/.test(raw)||price<100||price>500){text("notice","Giriş ücreti $100–$500 arasında olmalı.");return;}
 priceDirty=true;pendingEdit={kind:"price",value:price,id:data.id,rev:data.rev};text("notice","Kaydediliyor…");send(12,price);
};
$("biz-name").oninput=()=>{nameDirty=true};
$("new-price").oninput=()=>{priceDirty=true};
for(const [field,button] of [["biz-name","biz-rename"],["new-price","set-price"],["withdraw-amount","withdraw"]]){
 const node=$(field);node.onfocus=requestEditFocus;
 node.ondblclick=()=>{if(canEdit()&&field!=="withdraw-amount")bridge.emit("savana:editinput",field==="biz-name"?1:2)};
 node.onkeydown=e=>{if(e.key==="Enter"){e.preventDefault();$(button).onclick()}};
}
$("close").onclick=close;$("refresh").onclick=()=>send(8);$("buy-business").onclick=()=>send(2);$("withdraw").onclick=()=>send(5,input("withdraw-amount"));$("enter-business").onclick=()=>send(9);$("exit-business").onclick=()=>send(10);$("biz-lock").onclick=()=>send(11);$("biz-door").onclick=()=>send(13);$("biz-operations").onclick=()=>{bizPage="operations";render();requestEditFocus()};$("biz-back").onclick=()=>{bizPage="main";render()};
document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}});document.addEventListener("contextmenu",e=>e.preventDefault(),true);
function handshake(){if(data||closed)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;bridge=b;if(!bound){b.on("savana:economy",update);b.on("savana:inputdraft",(field,value)=>{if(field===1){$("biz-name").value=value;nameDirty=true}else if(field===2){$("new-price").value=value;priceDirty=true}});b.on("savana:notice",m=>{pendingEdit=null;wait(false);text("notice",m);render()});b.on("cef:escape_menu",v=>{if(v)close()});bound=true}b.emit("savana:ready",1)}
$("panel").hidden=true;retry=setInterval(handshake,1000);handshake();

