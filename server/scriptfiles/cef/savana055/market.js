"use strict";
document.addEventListener("contextmenu",e=>e.preventDefault(),{capture:true});
const $=id=>document.getElementById(id);
const names=["Su","Hamburger","Bandaj"],categories=[2,1,3];
let prices=[0,0,0],stock=[0,0,0],cart=[0,0,0],category=0,payment=0,revision=0,cash=0,bank=0,bridge=null,bound=false,loaded=false,busy=true,pending=false,retry,owned=0,line=0,phonePending=false;
function el(tag,cls,txt){const e=document.createElement(tag);if(cls)e.className=cls;if(txt!==undefined)e.textContent=txt;return e}
function icon(i){const img=el("img");img.src=window.savanaIcons[i];img.alt=names[i];img.draggable=false;return img}
function total(){return cart.reduce((n,q,i)=>n+q*prices[i],0)}
function units(){return cart.reduce((a,b)=>a+b,0)}
function change(i,d){if(busy)return;if(d>0&&(cart[i]>=Math.min(stock[i],100)||units()>=100))return;cart[i]=Math.max(0,cart[i]+d);render()}
function render(){const products=$("products"),list=$("cart");products.replaceChildren();list.replaceChildren();let counter=0;
names.forEach((name,i)=>{if(category!==0&&categories[i]!==category)return;counter++;const card=el("article","product"),meta=el("div","product-meta"),b=el("button","",stock[i]>0?"Sepete ekle":"Stokta yok");meta.append(el("span","", "Stok: "+stock[i]),el("b","","$"+prices[i]));b.disabled=busy||cart[i]>=Math.min(stock[i],100)||units()>=100;b.onclick=()=>change(i,1);card.append(icon(i),el("div","product-title",name),meta,b);products.append(card)});
if(category===0||category===4){[[1,"Telefon",250,owned>0,"Sahipsin"],[2,"Telefon hattı",100,!!line||!owned,line?"Hat aktif":"Önce telefon al"]].forEach(([product,name,price,blocked,reason])=>{counter++;const card=el("article","product"),meta=el("div","product-meta"),btn=el("button","",blocked?reason:"Satın al");const image=icon(3);image.alt=name;meta.append(el("span","",product===2?"Doğrudan telefona":"Tek adet"),el("b","","$"+price));btn.disabled=busy||blocked||price>(payment?bank:cash);btn.onclick=()=>{if(busy||!bridge)return;busy=true;phonePending=true;pending=true;render();bridge.emit("savana:phonebuy",product,payment,revision)};card.append(image,el("div","product-title",name),meta,btn);products.append(card)})}
$("count").textContent=counter+" ürün";
cart.forEach((q,i)=>{if(!q)return;const row=el("div","cartrow"),label=el("div","cartname",names[i]),qty=el("div","qty"),minus=el("button","","−"),plus=el("button","","+");label.append(el("small","","$"+prices[i]*q));minus.disabled=busy;plus.disabled=busy||q>=Math.min(stock[i],100)||units()>=100;minus.onclick=()=>change(i,-1);plus.onclick=()=>change(i,1);qty.append(minus,el("span","",q),plus);row.append(icon(i),label,qty);list.append(row)});
if(!units())list.append(el("div","empty","Sepetin henüz boş."));
$("units").textContent=units()+" adet";$("total").textContent="$"+total();$("cash").textContent="$"+cash;$("bank").textContent="$"+bank;$("buy").disabled=busy||!units()||total()>(payment?bank:cash);
$("cashpay").disabled=busy;$("cardpay").disabled=busy;$("cashpay").classList.toggle("active",payment===0);$("cardpay").classList.toggle("active",payment===1)}
function snapshot(raw){try{const d=JSON.parse(raw);if(!Array.isArray(d.p)||d.p.length!==3||!Array.isArray(d.q)||d.q.length!==3||!Number.isInteger(d.revision))return;prices=d.p;stock=d.q;revision=d.revision;cash=d.cash;bank=d.bank;owned=Number(d.phone)||0;line=Number(d.line)||0;$("location").textContent=d.name;loaded=true;clearInterval(retry);if(!pending){busy=false;$("notice").textContent=""}cart=cart.map((q,i)=>Math.min(q,stock[i],100));render()}catch{$("notice").textContent="Market verisi okunamadı."}}
function notice(msg){if(pending){if(!phonePending&&msg==="Alisveris tamamlandi.")cart=[0,0,0];phonePending=false;pending=false;busy=false;}$("notice").textContent=msg==="Alisveris tamamlandi."?"Alışveriş tamamlandı.":msg;render()}
function close(){if(bridge)bridge.emit("savana:close",1)}
$("close").onclick=close;document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}});
$("categories").querySelectorAll("button").forEach(b=>b.onclick=()=>{category=Number(b.dataset.cat);$("categories").querySelectorAll("button").forEach(a=>a.classList.toggle("active",a===b));render()});
$("cashpay").onclick=()=>{payment=0;render()};$("cardpay").onclick=()=>{payment=1;render()};
$("buy").onclick=()=>{if(busy||!units()||!bridge)return;busy=true;pending=true;$("notice").textContent="İşlem yapılıyor…";render();bridge.emit("savana:marketbuy",payment,cart[0],cart[1],cart[2],revision)};
function handshake(){if(loaded)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;bridge=b;try{if(!bound){b.on("savana:market",snapshot);b.on("savana:notice",notice);b.on("cef:escape_menu",visible=>{if(visible)close()});bound=true}b.emit("savana:ready",1)}catch{$("notice").textContent="CEF bağlantısı bekleniyor."}}
render();retry=setInterval(handshake,1000);handshake();
