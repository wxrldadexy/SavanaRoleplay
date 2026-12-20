"use strict";
// ATM never exposes the Chromium right-click menu.
document.addEventListener("contextmenu",e=>e.preventDefault(),{capture:true});
const $=id=>document.getElementById(id);let bridge=null,bound=false,received=false,busy=true,retry=0,cash=0,balance=0;
const recipient=()=>/^[1-9]\d{6}$/.test(String($("recipient-number").value).trim())?Number($("recipient-number").value):0;
function controls(){const n=Number($("amount").value),valid=Number.isInteger(n)&&n>=1&&n<=1000000;$("deposit").disabled=busy||!valid||n>cash||balance+n>1000000;$("withdraw").disabled=busy||!valid||n>balance||cash+n>1000000;$("transfer").disabled=busy||!valid||n>balance||!recipient()}
function wallet(c,b){cash=Number(c);balance=Number(b);if(!Number.isFinite(cash)||!Number.isFinite(balance))return;const first=!received;received=true;clearInterval(retry);busy=false;$("cash").textContent="$"+cash.toLocaleString("en-US");$("balance").textContent="$"+balance.toLocaleString("en-US");if(!$("notice").textContent||$("notice").textContent==="İşlem onaylanıyor…"||first)$("notice").textContent="İşlem yapabilirsiniz.";controls()}
function send(type){if(busy||!bridge)return;const amount=Number($("amount").value);if(!Number.isInteger(amount)||amount<1||amount>1000000)return;busy=true;$("notice").textContent="İşlem onaylanıyor…";controls();bridge.emit("savana:bank",type,amount)}
function close(){if(bridge)bridge.emit("savana:close",1)}
function transfer(){if(busy||!bridge||$("transfer").disabled)return;const amount=Number($("amount").value),number=recipient();if(!number||!Number.isInteger(amount)||amount<1||amount>balance)return;busy=true;$("notice").textContent="İşlem onaylanıyor…";controls();bridge.emit("savana:banktransfer",number,amount)}
$("recipient-number").oninput=controls;$("transfer").onclick=transfer;
$("deposit").onclick=()=>send(1);$("withdraw").onclick=()=>send(2);$("amount").oninput=controls;$("close").onclick=close;document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}});
function handshake(){if(received)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;bridge=b;try{if(!bound){b.on("savana:wallet",wallet);b.on("savana:notice",msg=>{$("notice").textContent=msg;busy=false;controls()});b.on("cef:escape_menu",visible=>{if(visible)close()});bound=true}b.emit("savana:ready",1)}catch{$("notice").textContent="CEF bağlantısı bekleniyor."}}
retry=setInterval(handshake,1000);handshake();
