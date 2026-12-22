"use strict";
const $=id=>document.getElementById(id),ranks=["","Üye","Yetkili","Lider"],emsRanks=["","Trainee","EMT","Paramedic","Senior Paramedic","Lieutenant","Captain","Battalion Chief","Deputy Chief","Chief"];let bridge=null,data=null,bound=false,closed=false,timer,op=0,pending=false,pendingTimer=0;
const defs={1:["Oyuncu davet et","Oyuncu ID"],2:["Daveti kabul et"],3:["Daveti reddet"],4:["Rütbe değiştir","Oyuncu ID","Rütbe 1–2"],5:["Üyelikten çıkar","Oyuncu ID"],6:["Birlikten ayrıl"],7:["Birlik oluştur","","Tür: 1 sivil / 2 polis","","Birlik adı"],8:["Üye ata","Oyuncu ID","Birlik ID","Rütbe 1–3"],9:["Birlik listesi"],10:["Görev aç / kapat"],11:["Kelepçe tak","Oyuncu ID"],12:["Kelepçe aç","Oyuncu ID"],13:["Suç kaydı ekle","Oyuncu ID","Puan 1–6","","Suç nedeni"],14:["Sicil sorgula","Oyuncu ID"],15:["Tutukla","Oyuncu ID","Dakika (1–30)"],16:["Tüm üyeleri listele"],17:["Tahliye et","Oyuncu ID"],18:["Karakola git"],19:["Üst ara","Oyuncu ID"],20:["İdari ceza kes","Oyuncu ID","Tutar (1–3000)"],21:["Ruhsatsız silaha el koy","Oyuncu ID"],22:["Sağlık görevi aç / kapat"],23:["Ambulans al"],24:["Sağlık çağrısı kabul et","Oyuncu ID"],25:["İlk yardım uygula","Oyuncu ID"],26:["Çağrıyı bırak"],27:["Birlik kasası"],28:["Kasaya yatır","","Tutar (1–10000)"],29:["Kasadan çek","","Tutar (1–10000)"],30:["Birlik profili","Birlik ID","Tür 1 legal / 2 illegal / 3 kamu","","Açıklama"],31:["Trafik cezası","Oyuncu ID","İhlal 1–3"],32:["Aracı çek","Araç oyun ID"],33:["Belediye bütçe tahsisi","Birlik ID","Tutar (1–50000)"]};
function setPending(value){
 pending=value;clearTimeout(pendingTimer);pendingTimer=0;
 $("apply").disabled=value;$("refresh").disabled=value;
 if(value)pendingTimer=setTimeout(()=>{setPending(false);$("notice").textContent="Yanıt alınamadı. Yenileyip tekrar deneyebilirsin.";},2000)
}
function send(n,t=0,v=0,e=0,name=""){
 if(!bridge||!data||closed||pending)return;
 setPending(true);$("notice").textContent="";
 bridge.emit("savana:factionaction",n,t,v,e,data.rev,name)
}
function choose(n){
 if(pending||closed)return;
 op=n;const d=defs[n].slice();if(n===4&&data.medical)d[2]="Rütbe 1–"+(data.rank-1);if(n===8)d[3]="Rütbe (EMS 1–9, diğer 1–3)";$("fields").hidden=false;$("actions").hidden=true;
 ["target","value","extra","name"].forEach((id,i)=>{const parent=$(id+"-label");parent.hidden=!d[i+1];if(d[i+1])parent.firstChild.textContent=d[i+1]});
 $("apply").textContent=d[0]
}
function draw(){
 if(!data||closed)return;
 $("panel").hidden=false;$("title").textContent=data.name||"Birlik";
 $("info").textContent=data.id?(data.medical?emsRanks:ranks)[data.rank]+(data.kind===2||data.medical?(data.duty?" · Görevde":" · Görev dışında"):""):"Herhangi bir birliğe üye değilsin.";
 const ids=[];if(data.invite)ids.push(2,3);if(data.id)ids.push(16,27,28);if(data.rank>=(data.medical?6:2))ids.push(1);if(data.rank>=(data.medical?8:3))ids.push(4,5);if(data.rank===(data.medical?9:3))ids.push(29);if(data.rank>0&&data.rank<(data.medical?9:3))ids.push(6);if(data.kind===2&&data.rank){ids.push(10);if(data.duty)ids.push(11,12,13,14,15,19,20,21,31,32)}if(data.medical){ids.push(22);if(data.duty&&data.rank>=2)ids.push(23,24,25,26)}if(data.admin)ids.push(7,8,9,17,18,30,33);
 $("members").replaceChildren();
 for(const m of data.members){const row=document.createElement("div");row.textContent=m.name+" · ID "+m.id+" · "+(data.medical?emsRanks:ranks)[m.rank];$("members").append(row)}
 $("actions").replaceChildren();
 for(const n of ids){const b=document.createElement("button");b.textContent=defs[n][0];b.onclick=()=>choose(n);$("actions").append(b)}
 $("fields").hidden=true;$("actions").hidden=false
}
$("apply").onclick=()=>{
 const d=defs[op];if(!d||pending)return;
 const values=["target","value","extra"].map((id,i)=>d[i+1]?Number($(id).value):0);
 if(values.some(n=>!Number.isInteger(n)||n<0||n>1000000)){$("notice").textContent="Geçersiz değer.";return}
 send(op,...values,d[4]?$("name").value.trim():"")
};
$("cancel").onclick=()=>{if(!pending)draw()};
$("refresh").onclick=()=>send(0);
function close(){if(bridge&&!closed){closed=true;setPending(false);clearInterval(timer);bridge.emit("savana:close",1)}}
$("close").onclick=close;
document.addEventListener("keydown",e=>{if(e.key==="Escape")close()});
function handshake(){
 if(data||closed)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;bridge=b;
 if(!bound){
  b.on("savana:faction",raw=>{try{const d=JSON.parse(raw);if(closed||!Number.isInteger(d.rev)||!Array.isArray(d.members))return;data=d;clearInterval(timer);setPending(false);draw()}catch{}});
  b.on("savana:notice",m=>{if(!closed){$("notice").textContent=m;setPending(false)}});
  b.on("cef:escape_menu",v=>{if(v)close()});bound=true
 }
 b.emit("savana:ready",1)
}
timer=setInterval(handshake,1000);handshake();
