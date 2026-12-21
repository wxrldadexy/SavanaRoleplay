"use strict";
const $=id=>document.getElementById(id),pages=["calls","contacts","messages","thread","bank","settings","taxi","gps","bills","vehicles","sales"],titles={calls:"Telefon",contacts:"Rehber",messages:"Mesajlar",thread:"Mesaj",bank:"Savana Bank",settings:"Ayarlar",taxi:"Taksi",gps:"GPS",bills:"Faturalar",vehicles:"Araçlarım",sales:"Auto Market"};
let bridge=null,loaded=false,busy=true,closed=false,revision=0,number=0,powered=1,silent=0,theme=0,wallpaper=0,unread=0,balance=0,view="home",peer=0,contacts=new Map(),messages=[],threads=[],bankRows=[],listKind=0,listRows=0,nextBefore=0,retry,busyTimeout,callMode=0,callNumber=0,callSeconds=0,callAlias="",callAliasHex="",clockMinute=-1,clockTimer,liveTimer=0,livePending=false,bankPending=false,keepHistory=false;
const el=(tag,cls,text)=>{const n=document.createElement(tag);if(cls)n.className=cls;if(text!==undefined)n.textContent=text;return n};
const encoder=new TextEncoder(),decoder=new TextDecoder();
const currencyFormat=new Intl.NumberFormat("tr-TR");
const stampFormat=new Intl.DateTimeFormat("tr-TR",{day:"2-digit",month:"2-digit",hour:"2-digit",minute:"2-digit"});
const timeFormat=new Intl.DateTimeFormat("tr-TR",{hour:"2-digit",minute:"2-digit"});
const dateFormat=new Intl.DateTimeFormat("tr-TR",{day:"numeric",month:"long",weekday:"long"});
const encode=s=>Array.from(encoder.encode(s),x=>x.toString(16).padStart(2,"0")).join("");
function decode(hex){try{if(typeof hex!=="string"||!(/^(?:[0-9a-f]{2})+$/).test(hex))return "";return decoder.decode(Uint8Array.from(hex.match(/../g),x=>parseInt(x,16)))}catch{return ""}}
function num(value){return /^[1-9]\d{6}$/.test(String(value).trim())?Number(String(value).trim()):0}
const money=n=>"$"+currencyFormat.format(n);
const label=n=>contacts.get(n)||String(n);
const stamp=n=>stampFormat.format(n*1000);
function notice(text){$("notice").textContent=text||""}
function setBusy(value){busy=value;clearTimeout(busyTimeout);if(value)busyTimeout=setTimeout(()=>{busy=false;notice("Yanıt alınamadı. Yenileyip tekrar deneyin.");render()},10000)}
function send(action,a=0,b=0,hex="",live=false){if(!bridge||!loaded||busy||closed)return false;keepHistory=live||action===6;setBusy(true);notice("");bridge.emit("savana:phoneaction",action,a,b,revision,hex);render();return true}
function setText(id,value){const node=$(id),text=String(value);if(node.textContent!==text)node.textContent=text}
function setHidden(id,value){const node=$(id);if(node.hidden!==value)node.hidden=value}
function clock(){if(closed||!powered)return;const d=new Date(),minute=Math.floor(d.getTime()/60000);if(minute===clockMinute)return;clockMinute=minute;setText("clock",timeFormat.format(d));setText("date",dateFormat.format(d))}
const duration=s=>String(Math.floor(s/60)).padStart(2,"0")+":"+String(s%60).padStart(2,"0");
function renderCall(){setHidden("call-status",!callMode||!powered);if(!callMode||!powered)return;setText("call-peer",callAlias||String(callNumber));setText("call-state",callMode===3?duration(callSeconds)+" · N Kapat":callMode===2?"Y Yanıtla · N Reddet":"Aranıyor · N İptal")}
function callUpdate(mode,n,seconds,hex){callMode=mode;callNumber=n;callSeconds=seconds;if(hex!==callAliasHex){callAliasHex=hex;callAlias=decode(hex)}renderCall()}
function dial(n){if(callMode)return notice("Önce mevcut aramayı bitir.");if(!n||n===number)return notice("Geçerli bir numara gir.");if(send(12,n)){view="calls";$("dial-number").value=n;document.activeElement?.blur?.();render()}}
function callHistory(end){if(!end){$("call-history").replaceChildren();return}setBusy(false);if(!$("call-history").children.length)$("call-history").append(el("p","","Arama geçmişi boş."));render()}
function callRow(n,out,status,at,secs){const names=["Çalıyor","Görüşme","Cevapsız","Reddedildi","İptal edildi","Ulaşılamıyor","Meşgul"];const r=row(label(n),(out?"Giden":"Gelen")+" · "+(names[status]||"Bilinmiyor")+" · "+stamp(at)+(secs?" · "+duration(secs):""));r.append(btn("Ara",()=>dial(n)));$("call-history").append(r)}
function render(){
 $("phone").classList.toggle("app-open",!!powered&&view!=="home");$("phone").classList.toggle("phone-off",!powered);
 $("phone").classList.toggle("light",theme===1);for(let i=0;i<3;i++)$("phone").classList.toggle("wall"+i,wallpaper===i);
 setHidden("home",!powered||view!=="home");setHidden("app",!powered||view==="home");setHidden("off",!!powered);
 setText("title",titles[view]||"");pages.forEach(p=>setHidden(p,view!==p));
 setText("carrier",number?"Savana Mobil":"Hat yok");setText("line-state",number?"Hat aktif":"Hat bulunmuyor");setText("home-hint",number?"":"Devlet marketinden hat satın alabilirsin.");
 setHidden("badge",!unread);setText("badge",unread>99?"99+":String(unread));
 setHidden("home-line",!number);setText("home-number",number?String(number):"");setText("number",number||"Hat yok");setText("active-line",number?"Aktif":"Pasif");setText("silent",silent?"Açık":"Kapalı");$("silent").classList.toggle("on",!!silent);
 setText("theme",theme?"Açık":"Koyu");setText("wall",["Gece","Okyanus","Gün batımı"][wallpaper]||"Gece");setText("balance",money(balance));
 renderCall();clock();
 setText("peer-title",label(peer));setHidden("older",!nextBefore);
 for(const b of document.querySelectorAll("form button,#refresh,#silent,#theme,#wall,#power-off,#power-on,#older,.row button"))if(b.disabled!==busy)b.disabled=busy;
}
const normalizeName=value=>String(value).trim().toLocaleLowerCase("tr-TR");
function messageMatches(value){const q=normalizeName(value);if(!q)return [];return Array.from(contacts).filter(([n,name])=>String(n).includes(q)||normalizeName(name).includes(q))}
function updateMessageMatches(){const wrap=$("message-matches");wrap.replaceChildren();const q=$("message-number").value.trim(),matches=messageMatches(q);wrap.hidden=!q||!matches.length;for(const [n,name] of matches){const b=btn(name,()=>{$("message-number").value=String(n);wrap.hidden=true;openThread(n)});b.className="contact-match";b.append(el("small","",String(n)));wrap.append(b)}}
function openPage(page){if(busy||!powered)return;if(!["settings","gps","bills","vehicles","sales"].includes(page)&&!number){notice("Önce devlet marketinden hat satın al.");return}view=page;notice("");render();refresh()}
function refresh(){if(view==="calls")send(11);else if(view==="contacts")send(1);else if(view==="messages")send(2);else if(view==="thread")send(3,peer,0);else if(view==="bank")send(7);else if(view==="taxi")send(15);else if(view==="gps")send(24);else if(view==="bills")send(25);else if(view==="vehicles")send(27);else if(view==="sales")send(33);else send(10)}
function home(){if(!powered)return;view="home";notice("");render()}
function back(){if(view==="thread"){view="messages";render();if(!busy)send(2)}else home()}
// The ID index belongs to a single conversation. Manual reload replaces its contents.
const messageIds=new Set(),pendingMessages=[];
function resetMessages(){messages=[];messageIds.clear();pendingMessages.length=0;nextBefore=0}
function openThread(n){
 if(!n||n===number){notice("Geçerli bir telefon numarası gir.");return}
 if(busy)return;
 peer=n;resetMessages();view="thread";$("message-list").replaceChildren();render();send(3,n,0)
}
function state(n,s,p,t,w,bank,count,rev){if(!Number.isInteger(rev))return;number=n;silent=s;powered=p;theme=t;wallpaper=w;balance=bank;unread=count;revision=rev;loaded=true;setBusy(false);clearInterval(retry);if(!powered)view="home";render()}
function startList(kind,a,b,rows){
 if(kind===3&&a!==peer){listKind=0;return}
 listKind=kind;listRows=rows;
 if(kind===1)contacts=new Map();
 else if(kind===2)threads=[];
 else if(kind===3){
  if(!b&&!keepHistory)resetMessages();
  else if(pendingMessages.length){
   // An interrupted batch never reached the DOM. Its IDs can be retried.
   for(const m of pendingMessages)messageIds.delete(m.id);
   pendingMessages.length=0
  }
 }else if(kind===7)bankRows=[]
}
function row(title,subtitle){const r=el("div","row"),content=el("div","",title);if(subtitle)content.append(el("small","",subtitle));r.append(content);return r}
function btn(text,fn){const b=el("button","",text);b.type="button";b.onclick=fn;return b}
function contact(n,hex){if(listKind===1)contacts.set(n,decode(hex))}
function message(kind,id,n,mine,at,read,hex){
 if(kind!==listKind)return;
 if(kind===2){threads.push({n,at,body:decode(hex)});return}
 if(kind!==3||n!==peer||messageIds.has(id))return;
 messageIds.add(id);
 const bubble=el("div","bubble"+(mine?" mine":""),decode(hex));
 bubble.append(el("small","",stamp(at)));
 pendingMessages.push({id,bubble})
}
function finishMessages(){
 const hadMessages=messages.length>0;
 if(!hadMessages||pendingMessages.length){
  const wrap=$("message-list"),oldHeight=wrap.scrollHeight,oldTop=wrap.scrollTop;
  pendingMessages.sort((a,b)=>a.id-b.id);
  const bubbles=pendingMessages.map(m=>m.bubble);
  const older=hadMessages&&pendingMessages[pendingMessages.length-1].id<messages[0].id;
  if(!hadMessages){
   messages=pendingMessages.slice();
   wrap.replaceChildren(...bubbles);
   if(!messages.length)wrap.append(el("p","","Konuşma başlat."))
  }else if(older){
   messages.unshift(...pendingMessages);
   wrap.prepend(...bubbles)
  }else if(pendingMessages[0].id>messages[messages.length-1].id){
   messages.push(...pendingMessages);
   wrap.append(...bubbles)
  }else{
   // A late ID can fill a gap. Preserve the existing bubbles even when reordering.
   messages.push(...pendingMessages);
   messages.sort((a,b)=>a.id-b.id);
   wrap.replaceChildren();
   for(const m of messages)wrap.append(m.bubble)
  }
  if(older)wrap.scrollTop=oldTop+wrap.scrollHeight-oldHeight;
  else wrap.scrollTop=wrap.scrollHeight;
 }
 if(!keepHistory||!hadMessages)nextBefore=listRows===50&&messages.length?messages[0].id:0;
 pendingMessages.length=0;keepHistory=false
}
function bankRow(delta,after,at){if(listKind===7)bankRows.push({delta,after,at})}
function endList(kind,count){if(kind!==listKind)return;unread=count;setBusy(false);
 if(kind===1){const wrap=$("contact-list");wrap.replaceChildren();for(const [n,name] of contacts){const r=row(name,String(n));r.append(btn("Ara",()=>dial(n)),btn("Mesaj",()=>openThread(n)),btn("Düzenle",()=>{$("contact-number").value=n;$("contact-name").value=name}),btn("Sil",()=>send(5,n)));wrap.append(r)}if(!contacts.size)wrap.append(el("p","","Rehberin boş."));updateMessageMatches()}
 if(kind===2){const wrap=$("thread-list");wrap.replaceChildren();for(const m of threads){const r=row(label(m.n),m.body.slice(0,45)+" · "+stamp(m.at));r.append(btn("Aç",()=>openThread(m.n)));wrap.append(r)}if(!threads.length)wrap.append(el("p","","Henüz mesaj yok."))}
 if(kind===3)finishMessages();
 if(kind===7){const wrap=$("bank-list");wrap.replaceChildren();for(const m of bankRows)wrap.append(row((m.delta>0?"+":"")+money(m.delta),stamp(m.at)+" · Bakiye "+money(m.after)));if(!bankRows.length)wrap.append(el("p","","Henüz hareket yok."))}
 render()
}
function scheduleLive(){if(liveTimer||closed||(!livePending&&!bankPending))return;liveTimer=setTimeout(()=>{liveTimer=0;if(closed||!powered){livePending=false;bankPending=false;return}if(busy){scheduleLive();return}if(view==="bank"&&bankPending){bankPending=false;livePending=false;if(!send(7)){bankPending=true;scheduleLive()}return}bankPending=false;if(view!=="thread"&&view!=="messages"){livePending=false;return}if(!livePending)return;livePending=false;if(view==="thread")send(3,peer,0,"",true);else send(2)},450)}
function alert(count,isMoney,bank,muted,senderNumber){unread=count;balance=bank;if(!muted)notice(isMoney?"Banka transferi geldi.":"Yeni mesaj aldın.");if(isMoney&&view==="bank"){bankPending=true;scheduleLive()}if(!isMoney&&(view==="messages"||(view==="thread"&&(!senderNumber||senderNumber===peer)))){livePending=true;scheduleLive()}render()}
function close(){if(bridge&&!closed){closed=true;clearInterval(retry);clearInterval(clockTimer);clearTimeout(liveTimer);bridge.emit("savana:close",1)}}
$("dial-form").onsubmit=e=>{e.preventDefault();dial(num($("dial-number").value))};
document.querySelectorAll("[data-digit]").forEach(b=>b.onclick=()=>{const field=$("dial-number");if(field.value.length<7)field.value+=b.dataset.digit});
$("dial-delete").onclick=()=>{$("dial-number").value=$("dial-number").value.slice(0,-1)};
$("contact-form").onsubmit=e=>{
 e.preventDefault();
 const n=num($("contact-number").value),name=$("contact-name").value.trim();
 if(!n||!name||n===number)return notice("Numara ve isim gerekli.");
 const hex=encode(name);
 if(hex.length>256)return notice("İsim çok uzun.");
 send(4,n,0,hex)
};
$("message-number").oninput=updateMessageMatches;
$("new-thread").onsubmit=e=>{e.preventDefault();const value=$("message-number").value.trim(),n=num(value);if(n)return openThread(n);const exact=messageMatches(value).filter(([unused,name])=>normalizeName(name)===normalizeName(value));if(exact.length===1)return openThread(exact[0][0]);notice(exact.length>1?"Aynı isimli kişilerden birini seç.":"Numara gir veya rehberden bir kişi seç.");updateMessageMatches()};
$("message-form").onsubmit=e=>{
 e.preventDefault();
 const hex=encode($("message-body").value.trim());
 if(!hex||hex.length>1280)return notice("Mesaj boş veya çok uzun.");
 if(send(6,peer,0,hex))$("message-body").value=""
};
$("transfer-form").onsubmit=e=>{e.preventDefault();const n=num($("transfer-number").value),amount=Number($("amount").value);if(!n||n===number||!Number.isInteger(amount)||amount<1||amount>balance)return notice("Numara veya tutar geçersiz.");if(send(8,n,amount))$("amount").value=""};
$("older").onclick=()=>{if(nextBefore)send(3,peer,nextBefore)};$("back").onclick=back;$("refresh").onclick=refresh;$("home-button").onclick=home;$("close").onclick=close;
$("silent").onclick=()=>send(9,1,silent?0:1);$("theme").onclick=()=>send(9,3,theme?0:1);$("wall").onclick=()=>send(9,4,(wallpaper+1)%3);$("power-off").onclick=()=>send(9,2,0);$("power-on").onclick=()=>send(9,2,1);
document.querySelectorAll("[data-app]").forEach(b=>b.onclick=()=>openPage(b.dataset.app));
document.addEventListener("keydown",e=>{if(e.key==="Escape"){e.preventDefault();close()}else if(callMode&&!e.repeat&&!/INPUT|TEXTAREA/.test(e.target?.tagName||"")){const key=e.key.toLowerCase();if(key==="n"||(key==="y"&&callMode===2)){e.preventDefault();send(key==="y"?13:14)}}});document.addEventListener("contextmenu",e=>e.preventDefault(),{capture:true});
let taxiStatus=0,taxiDuty=false,taxiDestination=null;
function taxiUpdate(state,name,fare){taxiStatus=state;setText("taxi-state",["Hazır","Taksi aranıyor","Şoför geliyor","Yolculuk"][state]||"Hazır");setText("taxi-driver",name||"");setText("taxi-fare",state===3?money(fare):"");setHidden("taxi-request",state!==0||taxiDuty);setHidden("taxi-cancel",state===0);if(view==="taxi"){setBusy(false);render()}}
const taxiMap=$("taxi-map"),taxiLayer=$("taxi-map-content");
let mapZoom=1,mapX=0,mapY=0,mapDrag=null;
function mapClamp(b){mapX=Math.min(0,Math.max(b.width*(1-mapZoom),mapX));mapY=Math.min(0,Math.max(b.height*(1-mapZoom),mapY));if(taxiLayer.style){taxiLayer.style.transform="translate("+mapX+"px,"+mapY+"px) scale("+mapZoom+")";taxiLayer.style.setProperty("--taxi-inverse",String(1/mapZoom))}}
taxiMap.onwheel=e=>{e.preventDefault();const b=taxiMap.getBoundingClientRect(),x=e.clientX-b.left,y=e.clientY-b.top,old=mapZoom;mapZoom=Math.max(1,Math.min(8,mapZoom*(e.deltaY<0?1.25:0.8)));mapX=x-(x-mapX)*mapZoom/old;mapY=y-(y-mapY)*mapZoom/old;mapClamp(b)};
taxiMap.onpointerdown=e=>{if(e.button!==0)return;mapDrag=[e.clientX,e.clientY,mapX,mapY];taxiMap.setPointerCapture?.(e.pointerId)};
taxiMap.onpointermove=e=>{if(!mapDrag)return;mapX=mapDrag[2]+e.clientX-mapDrag[0];mapY=mapDrag[3]+e.clientY-mapDrag[1];mapClamp(taxiMap.getBoundingClientRect())};
taxiMap.onpointerup=taxiMap.onpointercancel=()=>{mapDrag=null};
function taxiDot(id,x,y,show=true){const dot=$(id);dot.hidden=!show;if(dot.style){dot.style.left=((x+3000)/60)+"%";dot.style.top=((3000-y)/60)+"%"}}
function taxiZone(x,y){const zones=window.savanaTaxiZones||[];let best=null,area=Infinity;for(const z of zones){if(x>=z[1]&&x<=z[3]&&y>=z[2]&&y<=z[4]){const a=(z[3]-z[1])*(z[4]-z[2]);if(a<area){best=z;area=a}}}return best?best[0]:"Seçilen nokta"}
if(taxiMap.style&&window.savanaTaxiZones){for(const z of window.savanaTaxiZones){const rect=el("span","map-region");rect.style.left=((z[1]+3000)/60)+"%";rect.style.top=((3000-z[4])/60)+"%";rect.style.width=((z[3]-z[1])/60)+"%";rect.style.height=((z[4]-z[2])/60)+"%";if(z[3]-z[1]>1100&&z[4]-z[2]>600)rect.textContent=z[0];taxiLayer.append(rect)}}
taxiMap.oncontextmenu=e=>{e.preventDefault();if(taxiStatus||taxiDuty||!taxiMap.getBoundingClientRect)return;const b=taxiMap.getBoundingClientRect();if(!b.width||!b.height)return;const px=(e.clientX-b.left-mapX)/mapZoom,py=(e.clientY-b.top-mapY)/mapZoom;const x=Math.max(-2990,Math.min(2990,Math.round(px/b.width*6000-3000))),y=Math.max(-2990,Math.min(2990,Math.round(3000-py/b.height*6000)));if(taxiDestination&&Math.hypot((taxiDestination[0]-x)*b.width/6000,(taxiDestination[1]-y)*b.height/6000)*mapZoom<=12){taxiDestination=null;taxiDot("taxi-map-dest",0,0,false);setText("taxi-map-label","Sağ tık ile varış noktası seç.");return}taxiDestination=[x,y];taxiDot("taxi-map-dest",x,y);setText("taxi-map-label","Hedef: "+taxiZone(x,y))};
function taxiChoose(x,y,label){if(taxiStatus||taxiDuty)return;taxiDestination=[Math.round(x),Math.round(y)];taxiDot("taxi-map-dest",x,y);setText("taxi-map-label","Hedef: "+label);const b=taxiMap.getBoundingClientRect();mapZoom=5;mapX=b.width/2-(x+3000)/6000*b.width*mapZoom;mapY=b.height/2-(3000-y)/6000*b.height*mapZoom;mapClamp(b)}
let taxiResults=[];
const taxiNormalize=s=>s.toLocaleLowerCase("tr-TR").replace(/ı/g,"i").normalize("NFD").replace(/[\u0300-\u036f]/g,"");
function taxiSearchStart(){taxiResults=[]}
function taxiSearchRow(name,zone,code,x,y){taxiResults.push({name,zone,code,x,y})}
function taxiSearchEnd(){if(view!=="taxi")return;const wrap=$("taxi-search-results"),q=taxiNormalize($("taxi-search").value.trim());wrap.replaceChildren();for(const z of (window.savanaTaxiZones||[]).filter(z=>taxiNormalize(z[0]).includes(q)).slice(0,12)){const x=(z[1]+z[3])/2,y=(z[2]+z[4])/2;wrap.append(btn(z[0]+" · Bölge",()=>taxiChoose(x,y,z[0])))}for(const r of taxiResults)wrap.append(btn(r.name+" · "+r.zone+(r.code?" #"+r.code:""),()=>taxiChoose(r.x,r.y,r.name)));if(!wrap.children.length)wrap.append(el("p","","Konum bulunamadı."));setBusy(false);render()}
$("taxi-search-form").onsubmit=e=>{e.preventDefault();const q=taxiNormalize($("taxi-search").value.trim());if(!q||q.length>48||!/^[a-z0-9 .#'-]+$/.test(q))return notice("Geçerli bir konum yaz.");if(!taxiStatus&&!taxiDuty)send(41,0,0,encode(q.replace(/^#/,"")))};
function taxiMapUpdate(x,y,has,dx,dy,dist,tx,ty,requested,duty){taxiDuty=!!duty;taxiDot("taxi-map-self",x,y);taxiDot("taxi-map-car",dx,dy,!!has);if(requested){taxiDestination=[tx,ty];taxiDot("taxi-map-dest",tx,ty);setText("taxi-map-label",(has?dist+" m · ":"")+"Hedef: "+taxiZone(tx,ty))}setHidden("taxi-request",taxiStatus!==0||taxiDuty);setHidden("taxi-ad",!taxiDuty)}
$("taxi-request").onclick=()=>{if(!taxiDestination){notice("Önce haritada varış noktası seç.");return}send(16,...taxiDestination)};$("taxi-cancel").onclick=()=>send(17);$("taxi-ad").onclick=()=>send(31);
function gpsUpdate(code,found,zone,name,active){
 if(view!=="gps")return;
 const wrap=$("gps-result");wrap.replaceChildren();
 if(code&&found){
  const item=row(zone+" #"+code,name);
  if(active!==code)item.append(btn("Hedefi işaretle",()=>send(22,code)));
  else item.append(el("small","","Hedef aktif"));
  wrap.append(item)
 }else if(code)wrap.append(el("p","","Bu numarada aktif mülk bulunamadı."));
 setHidden("gps-active",!active);setText("gps-active-label",active?"Aktif hedef #"+active:"");setBusy(false);render()
}
$("gps-form").onsubmit=e=>{e.preventDefault();const raw=$("gps-number").value.trim();if(!/^[1-9]\d{0,3}$/.test(raw))return notice("1–9999 arası bir mülk numarası gir.");send(21,Number(raw))};
$("gps-stop").onclick=()=>send(23);
let billRows=[];
function billsStart(){billRows=[]}
function billRow(id,kind,asset,due,amount,penalty,paid,reason="",officer=""){if(view==="bills"&&Number.isInteger(id))billRows.push({id,kind,asset,due,amount,penalty,paid,reason,officer})}
function billsEnd(){if(view!=="bills")return;const wrap=$("bills-list");wrap.replaceChildren();setText("bill-total",money(billRows.filter(b=>!b.paid).reduce((n,b)=>n+b.amount+b.penalty,0)));for(const b of billRows){const r=row((["Ev kirası","Ev vergisi","Araç vergisi","İdari ceza","Trafik cezası"][b.kind]||"Fatura")+" #"+b.asset,money(b.amount+b.penalty)+" · "+stamp(b.due)+(b.paid?" · Ödendi":b.penalty?" · Gecikmiş":" · Bekliyor"));if(b.reason)r.append(el("p","",b.reason+(b.officer?" · Memur: "+b.officer:"")));if(!b.paid)r.append(btn("Bankadan öde",()=>send(26,b.id)));wrap.append(r)}if(!billRows.length)wrap.append(el("p","","Faturan bulunmuyor."));setBusy(false);render()}
function myVehicles(raw){if(view!=="vehicles")return;let rows;try{rows=JSON.parse(raw)}catch{return}if(!Array.isArray(rows))return;const wrap=$("my-vehicle-list");wrap.replaceChildren();for(const v of rows){const r=row(v.name+" · SVN"+String(v.plate).padStart(5,"0"),(v.blocked?"Kısıtlı":v.parked?"Park edilmiş":"Haritada")+" · Yakıt %"+v.fuel+" · "+v.km+" km · Vergi "+money(v.tax));if(v.parked&&!v.blocked)r.append(btn("Aracı çıkar",()=>send(28,v.id)));if(!v.blocked)r.append(btn("Konumu işaretle",()=>send(29,v.id)));wrap.append(r)}if(!rows.length)wrap.append(el("p","","Kayıtlı aracın yok."));setBusy(false);render()}
$("vehicle-gps-clear").onclick=()=>send(30);
let saleRows=[];
function saleStart(){saleRows=[]}
function saleRow(id,name,plate,price,km,hp,color,tax,seller,mine,phone){saleRows.push({id,name,plate,price,km,hp,color,tax,seller:seller.replace(/_/g," "),mine,phone})}
function saleEnd(){if(view!=="sales")return;const wrap=$("sale-list");wrap.replaceChildren();const search=$("sale-search").value.toLocaleLowerCase("tr-TR");for(const v of saleRows){const plate="SVN"+String(v.plate).padStart(5,"0");if(!(v.name+" "+plate+" "+v.seller).toLocaleLowerCase("tr-TR").includes(search))continue;const r=row(v.name+" · "+plate,money(v.price)+" · "+v.seller);r.append(el("p","",v.km+" km · Motor %"+v.hp+" · Renk "+v.color+" · Vergi "+money(v.tax)));if(v.mine)r.append(btn("İlanı kaldır",()=>send(35,v.id)));else if(v.phone>0)r.append(btn("Telefonla ara",()=>dial(v.phone)),btn("SMS bırak",()=>openThread(v.phone)));else r.append(el("p","","Satıcının aktif hattı yok."));wrap.append(r)}if(!wrap.children.length)wrap.append(el("p","","İlan bulunmuyor."));setBusy(false);render()}
$("sale-search").oninput=saleEnd;

function handshake(){if(loaded||closed)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;if(!bridge){bridge=b;b.on("savana:phone",state);b.on("savana:billsstart",billsStart);b.on("savana:billrow",billRow);b.on("savana:billsend",billsEnd);b.on("savana:myvehicles",myVehicles);b.on("savana:salestart",saleStart);b.on("savana:salerow",saleRow);b.on("savana:saleend",saleEnd);b.on("savana:propertygps",gpsUpdate);b.on("savana:taxi",taxiUpdate);b.on("savana:taximap",taxiMapUpdate);b.on("savana:taxisearchstart",taxiSearchStart);b.on("savana:taxiresult",taxiSearchRow);b.on("savana:taxisearchend",taxiSearchEnd);b.on("savana:call",callUpdate);b.on("savana:callhistory",callHistory);b.on("savana:callrow",callRow);b.on("savana:phlist",startList);b.on("savana:phcontact",contact);b.on("savana:phmessage",message);b.on("savana:phbank",bankRow);b.on("savana:phlistend",endList);b.on("savana:phalert",alert);b.on("savana:notice",m=>{notice(m);setBusy(false);render()});b.on("cef:escape_menu",v=>{if(v)close()})}b.emit("savana:ready",1)}
render();clockTimer=setInterval(clock,1000);retry=setInterval(handshake,1000);handshake();
