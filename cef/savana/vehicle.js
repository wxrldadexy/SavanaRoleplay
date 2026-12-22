"use strict";
const $=id=>document.getElementById(id),gallery=document.body.classList.contains("gallery");
const catalogue=[["Bravura","Sedan",900,1],["Sentinel","Sedan",4500,1],["Premier","Sedan",6500,1],["Rancher","SUV",11000,2],["Sultan","Spor",18500,3],["Elegy","Spor",22000,3]],colors=["#20211f","#dedbd2","#9c2426","#21335d","#42604b","#6a5f4d"],items=["Su","Hamburger","Bandaj"],grams=[500,250,100];
let orbit=null;
let bridge=null,bound=false,loaded=false,busy=true,model=0,color=0,category=0,payment=1,revision=0,data={},retry;
function el(t,c,v){const n=document.createElement(t);if(c)n.className=c;if(v!==undefined)n.textContent=v;return n}
function money(n){return "$"+Number(n).toLocaleString("tr-TR")}
function emit(event,...args){if(!bridge||busy||!loaded)return;busy=true;if(orbit)orbit.cancel();$("notice").textContent="İşlem yapılıyor…";render();bridge.emit(event,...args,revision)}
function close(){if(orbit)orbit.cancel();if(bridge)bridge.emit("savana:close",1)}
function renderGallery(){
 const list=$("models");list.replaceChildren();catalogue.forEach((v,i)=>{if(category&&category!==v[3])return;const b=el("button","model"+(model===i?" active":""));b.append(el("b","",v[0]),el("small","",v[1]),el("strong","",money(v[2])));b.disabled=busy;b.onclick=()=>emit("savana:vehselect",i,color);list.append(b)});
 const v=catalogue[model];$("name").textContent=v[0];$("type").textContent=v[1];$("class").textContent=v[1];$("price").textContent=money(v[2]);$("previewlabel").textContent=v[0];$("cash").textContent=money(data.cash||0);$("bank").textContent=money(data.bank||0);$("colors").replaceChildren();colors.forEach((c,i)=>{const b=el("button","swatch"+(i===color?" selected":""));b.style.background=c;b.setAttribute("aria-label","Renk "+(i+1));b.disabled=busy;b.onclick=()=>emit("savana:vehselect",model,i);$("colors").append(b)});
 $("cashpay").classList.toggle("active",payment===0);$("cardpay").classList.toggle("active",payment===1);$("buy").disabled=busy||v[2]>(payment?data.bank:data.cash);$("test").disabled=busy;
}
let managePage="main";
function showManagePage(page){managePage=page;document.querySelectorAll("[data-page]").forEach(p=>p.hidden=p.dataset.page!==page);document.activeElement?.blur()}
function renderManage(){
 document.querySelectorAll("[data-action],[data-view]").forEach(b=>b.disabled=busy||!loaded);if(!loaded)return;const outside=!!data.outside;
 if(outside&&managePage!=="main")showManagePage("main");
 document.querySelectorAll("[data-page='main'] button").forEach(b=>{
   const exterior=["2","4","10"].includes(b.dataset.action);
   b.hidden=outside?!exterior:["4","10"].includes(b.dataset.action);
 });
 $("name").textContent=data.name;$("plate").textContent="SVN"+String(data.plate).padStart(5,"0");$("fuel").textContent=data.fuel+"%";$("health").textContent=data.health+"%";$("fuelbar").style.width=data.fuel+"%";$("hpbar").style.width=data.health+"%";$("km").textContent=Number(data.km).toFixed(2)+" km";$("engine").textContent=data.engine?"Motoru durdur":"Motoru çalıştır";$("lock").textContent=data.lock?"Kilidi aç":"Aracı kilitle";$("lights").textContent=data.lights?"Farları kapat":"Farları aç";$("boot").textContent=data.boot?"Bagajı kapat":"Bagajı aç";$("hood").textContent=data.hood?"Kaputu kapat":"Kaputu aç";
 document.querySelectorAll("[data-rear]").forEach(b=>b.hidden=!data.rear);document.querySelectorAll("[data-part]").forEach(s=>{const b=s.parentElement,n=Number(s.dataset.part),door=Number(b.dataset.action)===11,mask=door?data.doors:data.windows,all=data.rear?15:3,open=n===4?(mask&all)===all:!!(mask&(1<<n)),name=n===4?(door?"Tüm kapıları":"Tüm camları"):["Sol ön","Sağ ön","Sol arka","Sağ arka"][n]+(door?" kapıyı":" camı");s.textContent=name+(open?" kapat":" aç")});
 document.querySelectorAll("[data-action]").forEach(b=>b.disabled=busy||(["13","14","15","16"].includes(b.dataset.action)&&!data.owner)||(!outside&&data.seat>0&&(b.dataset.action!=="12"||Number(b.dataset.item)!==data.seat)));
 const service=$("service-info");if(service)service.textContent=data.service?(data.engine?"İşlem için motoru kapat.":"Nakit ödeme · yakıt "+money(data.fuelPrice)+" / %"):"Yakıt ve tamir için istasyona git.";
 document.querySelectorAll("[data-service]").forEach(b=>{const fuel=b.dataset.service==="fuel",units=Number(b.dataset.item||0),n=units?Math.min(units,data.missing):data.missing;b.disabled=busy||!data.service||!!data.engine||(fuel?!n:!data.damaged);b.textContent=fuel?(units?units+"% yakıt":"Depoyu doldur")+" · "+money((n||0)*(data.fuelPrice||0)):"Aracı onar · "+money(data.repairPrice||0)});

}
function render(){if(gallery)renderGallery();else renderManage()}
function snapshot(raw){try{const d=JSON.parse(raw);if(d.mode!==(gallery?4:5)||!Number.isInteger(d.revision))return;data=d;revision=d.revision;if(gallery){model=d.selected;color=d.color;if(orbit)orbit.sync(d.heading)}loaded=true;busy=false;clearInterval(retry);$("notice").textContent="";render()}catch{$("notice").textContent="Veri okunamadı."}}
document.addEventListener("contextmenu",e=>e.preventDefault(),true);document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}});$("close").onclick=close;
if(gallery){orbit=createGalleryOrbit($("orbit"),()=>!!bridge&&loaded&&!busy,(heading)=>bridge.emit("savana:vehorbit",heading,revision));document.querySelectorAll("[data-cat]").forEach(b=>b.onclick=()=>{category=Number(b.dataset.cat);document.querySelectorAll("[data-cat]").forEach(c=>c.classList.toggle("active",c===b));render()});$("cashpay").onclick=()=>{payment=0;render()};$("cardpay").onclick=()=>{payment=1;render()};$("buy").onclick=()=>emit("savana:vehbuy",payment);$("test").onclick=()=>emit("savana:vehtest")}else {const toggle=$("listing-toggle");toggle.onclick=()=>{$("listing-entry").hidden=!$("listing-entry").hidden};document.querySelectorAll("[data-action]").forEach(b=>b.onclick=()=>{const a=Number(b.dataset.action);if(a===15||a===16){if(!b.dataset.confirmed){b.dataset.confirmed="1";b.textContent=a===15?"Anahtar sıfırlamayı onayla":"%50 satışını onayla";return}delete b.dataset.confirmed;b.textContent=a===15?"Kilit / anahtarları sıfırla":"Sisteme sat · %50 (Galeri)";}const amount=a===14?Number($("listing-price").value):1;if(a===14&&(!Number.isInteger(amount)||amount<100||amount>1000000)){$("notice").textContent="$100–$1.000.000 arası fiyat gir.";return}emit("savana:vehcontrol",a,Number(b.dataset.item||0),amount)});document.querySelectorAll("[data-view]").forEach(b=>b.onclick=()=>{if(!busy)showManagePage(b.dataset.view)});document.addEventListener("keydown",e=>{if(busy||!loaded||!["ArrowUp","ArrowDown"].includes(e.key)||e.target.tagName==="INPUT")return;const buttons=Array.from(document.querySelectorAll("[data-page='"+managePage+"'] button:not(:disabled):not([hidden])"));if(!buttons.length)return;e.preventDefault();const i=buttons.indexOf(document.activeElement);buttons[(i<0?(e.key==="ArrowDown"?0:buttons.length-1):(i+(e.key==="ArrowDown"?1:-1)+buttons.length)%buttons.length)].focus()})}
function handshake(){if(loaded)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;bridge=b;try{if(!bound){b.on("savana:vehicle",snapshot);b.on("savana:notice",msg=>{$("notice").textContent=msg;busy=false;render()});b.on("cef:escape_menu",visible=>{if(visible)close()});bound=true}b.emit("savana:ready",1)}catch{}}
render();retry=setInterval(handshake,1000);handshake();


