 "use strict";
const $=id=>document.getElementById(id);let bridge,revision=-1,busy=true,closed=false,ready=false,bound=false;
function close(){if(!closed&&bridge){closed=true;bridge.emit("savana:close",1)}}
function snapshot(raw){try{const d=JSON.parse(raw);if(d.mode!==19||!Number.isInteger(d.revision)||!Number.isInteger(d.price)||d.price<=0)return;
revision=d.revision; $("model").textContent=d.model;$("plate").textContent="SVN"+String(d.plate).padStart(5,"0");$("price").textContent="$"+d.price.toLocaleString("tr-TR");busy=false;$("sell").disabled=false;$("panel").hidden=false;ready=true;}catch{}}
$("sell").onclick=()=>{if(!bridge||busy||closed||revision<0)return;busy=true;$("sell").disabled=true;$("notice").textContent="Satış onaylanıyor…";bridge.emit("savana:vehcontrol",17,0,0,revision);};
$("cancel").onclick=$("close").onclick=close;
document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}});
function handshake(){if(ready||closed)return;bridge=window.cef;if(!bridge)return;if(!bound){bridge.on("savana:vehicle",snapshot);bridge.on("savana:notice",m=>{busy=false;$("sell").disabled=false;$("notice").textContent=m});bridge.on("cef:escape_menu",v=>{if(v)close()});bound=true}bridge.emit("savana:ready",1)}
setInterval(handshake,1000);handshake();
