"use strict";
const $=id=>document.getElementById(id),gallery=document.body.classList.contains("gallery");
const catalogue=[["Bravura","Sedan",900,1],["Sentinel","Sedan",4500,1],["Premier","Sedan",6500,1],["Rancher","SUV",11000,2],["Sultan","Spor",18500,3],["Elegy","Spor",22000,3]],colors=[0,1,3,7,16,44],items=["Su","Hamburger","Bandaj"],grams=[500,250,100];
let orbit=null,heading=125,pendingPaint=null,customPaint=false;
const palette=window.SavanaVehiclePalette||[];
let bridge=null,bound=false,loaded=false,busy=true,model=0,color=0,category=0,payment=1,revision=0,data={},retry;
function el(t,c,v){const n=document.createElement(t);if(c)n.className=c;if(v!==undefined)n.textContent=v;return n}
function money(n){return "$"+Number(n).toLocaleString("tr-TR")}
function emit(event,...args){if(!bridge||busy||!loaded)return;busy=true;if(orbit)orbit.cancel();$("notice").textContent="İşlem yapılıyor…";render();bridge.emit(event,...args,revision)}
function close(){if(orbit)orbit.cancel();if(bridge)bridge.emit("savana:close",1)}
function renderGallery(){
 const list=$("models");list.replaceChildren();catalogue.forEach((v,i)=>{if(category&&category!==v[3])return;const b=el("button","model"+(model===i?" active":""));b.append(el("b","",v[0]),el("small","",v[1]),el("strong","",money(v[2])));b.disabled=busy;b.onclick=()=>{const chosen=pendingPaint??color;pendingPaint=null;emit("savana:vehselect",i,chosen)};list.append(b)});
 const v=catalogue[model];$("name").textContent=v[0];$("type").textContent=v[1];$("class").textContent=v[1];$("price").textContent=money(v[2]);$("previewlabel").textContent=v[0];$("cash").textContent=money(data.cash||0);$("bank").textContent=money(data.bank||0);$("colors").replaceChildren();colors.forEach((c,i)=>{const b=el("button","swatch"+(!customPaint&&c===color?" selected":""));b.style.background=palette[c];b.setAttribute("aria-label","Renk "+(i+1));b.disabled=busy;b.onclick=()=>{pendingPaint=null;customPaint=false;emit("savana:vehselect",model,c)};$("colors").append(b)});
 $("cashpay").classList.toggle("active",payment===0);$("cardpay").classList.toggle("active",payment===1);$("buy").disabled=busy||pendingPaint!==null||v[2]>(payment?data.bank:data.cash);$("test").disabled=busy||pendingPaint!==null;renderPaint();
}
// Custom RGB requests are matched to the closest existing native color ID (0–255).
// The preview shows the matched paint, so the purchase and test drive agree.
function rgbToHsl(hex){
  let r=parseInt(hex.slice(1,3),16)/255,g=parseInt(hex.slice(3,5),16)/255,b=parseInt(hex.slice(5,7),16)/255;
  let M=Math.max(r,g,b),m=Math.min(r,g,b),d=M-m,l=(M+m)/2,h=0,s=0;
  if(d){s=d/(1-Math.abs(2*l-1));switch(M){case r:h=((g-b)/d)%6;break;case g:h=(b-r)/d+2;break;default:h=(r-g)/d+4;}h=(h*60+360)%360;}
  return [Math.round(h)%360,Math.round(s*100),Math.round(l*100)];
}
function hslToHex(h,s,l){
  s/=100;l/=100;
  const a=s*Math.min(l,1-l);
  const f=n=>{const k=(n+h/30)%12;return Math.round(255*(l-a*Math.max(-1,Math.min(k-3,9-k,1)))).toString(16).padStart(2,"0")};
  return "#"+f(0)+f(8)+f(4)
}

function nearestPaint(hex){
 const rgb=x=>[1,3,5].map(i=>parseInt(x.slice(i,i+2),16));const requested=rgb(hex);
 let id=0,best=Infinity;
 palette.forEach((p,i)=>{const v=rgb(p),d=v.reduce((sum,x,k)=>sum+(x-requested[k])**2,0);if(d<best){best=d;id=i}});
 return id;
}
function renderPaint(){
 if(!gallery)return;
 const selected=pendingPaint??color,hex=palette[selected]||"#000000";
 $("angle").textContent=heading+"°";
 const button=$("custom-paint");button.classList.toggle("active",customPaint);
 button.style.background=customPaint?hex:"";button.disabled=busy;
 $("paint-sample").style.background=hex;
 $("paint-match").textContent="Uygulanacak oyun rengi: "+hex.toUpperCase()+" · #"+selected;
 for(const id of ["paint-hue","paint-sat","paint-light","paint-hex","paint-done"])$(id).disabled=busy;
}
function openPaint(show){
 $("paint-editor").hidden=!show;$("custom-paint").setAttribute("aria-expanded",String(show));
 if(show){const hex=palette[pendingPaint??color]||"#000000";rgbToHsl(hex).forEach((v,i)=>$(["paint-hue","paint-sat","paint-light"][i]).value=v);$("paint-hex").value=hex.toUpperCase();}
}
function stagePaint(hex,fromSlider=false){
 if(busy||!loaded||!/^#[0-9a-f]{6}$/i.test(hex))return;
 pendingPaint=nearestPaint(hex);customPaint=true;
 if(!fromSlider)rgbToHsl(hex).forEach((v,i)=>$(["paint-hue","paint-sat","paint-light"][i]).value=v);
 $("paint-hex").value=hex.toUpperCase();
 const h=Number($("paint-hue").value),sat=Number($("paint-sat").value);
 $("paint-sat").style.setProperty("--track",`linear-gradient(90deg,hsl(${h},0%,50%),hsl(${h},100%,50%))`);
 $("paint-light").style.setProperty("--track",`linear-gradient(90deg,#000,hsl(${h},${sat}%,50%),#fff)`);
 renderGallery();
}
function commitPaint(){if(pendingPaint===null||busy)return;const id=pendingPaint;pendingPaint=null;emit("savana:vehselect",model,id);}
function turnPreview(delta){if(!loaded||busy)return;heading=delta===null?125:(heading+delta+360)%360;orbit.sync(heading);$("angle").textContent=heading+"°";bridge.emit("savana:vehorbit",heading,revision);}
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
 document.querySelectorAll("[data-action]").forEach(b=>b.disabled=busy||(["13","14","15"].includes(b.dataset.action)&&!data.owner)||(!outside&&data.seat>0&&(b.dataset.action!=="12"||Number(b.dataset.item)!==data.seat)));
 $("listing-toggle").disabled=busy||!data.owner||outside||data.seat>0;$("listing-price").disabled=$("listing-toggle").disabled;
 const service=$("service-info");if(service)service.textContent=data.service?(data.engine?"İşlem için motoru kapat.":"Nakit ödeme · yakıt "+money(data.fuelPrice)+" / %"):"Yakıt ve tamir için istasyona git.";
 document.querySelectorAll("[data-service]").forEach(b=>{const fuel=b.dataset.service==="fuel",units=Number(b.dataset.item||0),n=units?Math.min(units,data.missing):data.missing;b.disabled=busy||!data.service||!!data.engine||(fuel?!n:!data.damaged);b.textContent=fuel?(units?units+"% yakıt":"Depoyu doldur")+" · "+money((n||0)*(data.fuelPrice||0)):"Aracı onar · "+money(data.repairPrice||0)});

}
function render(){if(gallery)renderGallery();else renderManage()}
let viewportKey="",viewportTimer;
function reportViewport(){
 if(!gallery||!bridge||!loaded)return;
 const hole=$("native-model");if(!hole||typeof hole.getBoundingClientRect!=="function")return;
 const r=hole.getBoundingClientRect(),vw=window.innerWidth,vh=window.innerHeight;
 if(!vw||!vh)return;
 const x=Math.round(r.left*640/vw),y=Math.round(r.top*448/vh);
 const w=Math.round(r.right*640/vw)-x,h=Math.round(r.bottom*448/vh)-y;
 if(x<0||y<0||w<24||h<24||x+w>640||y+h>448)return;
 const key=[x,y,w,h].join(",");if(key===viewportKey)return;
 viewportKey=key;bridge.emit("savana:vehviewport",x,y,w,h,revision);
}
if(gallery&&typeof window.addEventListener==="function")window.addEventListener("resize",()=>{clearTimeout(viewportTimer);viewportTimer=setTimeout(reportViewport,100)});
function snapshot(raw){try{const d=JSON.parse(raw);if(d.mode!==(gallery?4:5)||!Number.isInteger(d.revision))return;if(gallery&&(!Number.isInteger(d.selected)||d.selected<0||d.selected>=catalogue.length||!Number.isInteger(d.color)||d.color<0||d.color>255||!Number.isInteger(d.heading)))return;data=d;revision=d.revision;if(gallery){model=d.selected;color=d.color;if(!customPaint||!Number.isInteger(color))customPaint=!colors.includes(color);pendingPaint=null;heading=d.heading;if(orbit)orbit.sync(heading)}loaded=true;busy=false;clearInterval(retry);$("notice").textContent="";render();if(gallery)reportViewport()}catch{$("notice").textContent="Veri okunamadı."}}
document.addEventListener("contextmenu",e=>e.preventDefault(),true);document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}});$("close").onclick=close;
if(gallery){orbit=createGalleryOrbit($("orbit"),()=>!!bridge&&loaded&&!busy,(angle)=>{heading=angle;$("angle").textContent=angle+"°";bridge.emit("savana:vehorbit",angle,revision)});document.querySelectorAll("[data-cat]").forEach(b=>b.onclick=()=>{category=Number(b.dataset.cat);document.querySelectorAll("[data-cat]").forEach(c=>c.classList.toggle("active",c===b));render()});$("cashpay").onclick=()=>{payment=0;render()};$("cardpay").onclick=()=>{payment=1;render()};$("buy").onclick=()=>emit("savana:vehbuy",payment);$("test").onclick=()=>emit("savana:vehtest")}else {const toggle=$("listing-toggle");$("listing-price").onclick=()=>{if(bridge&&loaded&&!busy&&data.owner&&!data.outside&&data.seat===0)bridge.emit("savana:editinput",4)};$("listing-price").onkeydown=e=>{if(e.key==="Enter"){e.preventDefault();document.querySelector("[data-action='14']").click()}};toggle.onclick=()=>{$("listing-entry").hidden=!$("listing-entry").hidden};document.querySelectorAll("[data-action]").forEach(b=>b.onclick=()=>{const a=Number(b.dataset.action);if(a===15){if(!b.dataset.confirmed){b.dataset.confirmed="1";b.textContent="Anahtar sıfırlamayı onayla";return}delete b.dataset.confirmed;b.textContent="Kilit / anahtarları sıfırla";}const amount=a===14?Number($("listing-price").value):1;if(a===14&&(!Number.isInteger(amount)||amount<100||amount>1000000)){$("notice").textContent="$100–$1.000.000 arası fiyat gir.";return}emit("savana:vehcontrol",a,Number(b.dataset.item||0),amount)});document.querySelectorAll("[data-view]").forEach(b=>b.onclick=()=>{if(!busy)showManagePage(b.dataset.view)});document.addEventListener("keydown",e=>{if(busy||!loaded||!["ArrowUp","ArrowDown"].includes(e.key)||e.target.tagName==="INPUT")return;const buttons=Array.from(document.querySelectorAll("[data-page='"+managePage+"'] button:not(:disabled):not([hidden])"));if(!buttons.length)return;e.preventDefault();const i=buttons.indexOf(document.activeElement);buttons[(i<0?(e.key==="ArrowDown"?0:buttons.length-1):(i+(e.key==="ArrowDown"?1:-1)+buttons.length)%buttons.length)].focus()})}
if(gallery){
 $("custom-paint").onclick=()=>{if(!$("paint-editor").hidden)commitPaint();openPaint($("paint-editor").hidden)};
 $("paint-close").onclick=$("paint-done").onclick=()=>{commitPaint();openPaint(false)};
 const fields=["paint-hue","paint-sat","paint-light"].map(id=>$(id));
 fields.forEach(field=>{field.addEventListener("input",()=>stagePaint(hslToHex(...fields.map(x=>Number(x.value))),true));field.addEventListener("change",commitPaint)});
 $("paint-hex").addEventListener("change",()=>{let hex=$("paint-hex").value.trim();if(!hex.startsWith("#"))hex="#"+hex;if(!/^#[0-9a-f]{6}$/i.test(hex)){$("paint-hex").classList.add("invalid");return;}$("paint-hex").classList.remove("invalid");stagePaint(hex);commitPaint();});
 $("rotate-left").onclick=()=>turnPreview(-15);$("rotate-right").onclick=()=>turnPreview(15);$("rotate-reset").onclick=()=>turnPreview(null);
}
function handshake(){if(loaded)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;bridge=b;try{if(!bound){b.on("savana:vehicle",snapshot);b.on("savana:inputdraft",(field,value)=>{if(!gallery&&field===4)$("listing-price").value=value});b.on("savana:notice",msg=>{$("notice").textContent=msg;busy=false;render()});b.on("cef:escape_menu",visible=>{if(visible)close()});bound=true}b.emit("savana:ready",1)}catch{}}
render();retry=setInterval(handshake,1000);handshake();


