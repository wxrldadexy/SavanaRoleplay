"use strict";
const $=id=>document.getElementById(id),pages=["calls","contacts","messages","thread","bank","settings","taxi","gps","vehicles","sales","twitter","camera","photos"],titles={calls:"Telefon",contacts:"Rehber",messages:"Mesajlar",thread:"Mesaj",bank:"Savana Bank",settings:"Ayarlar",taxi:"Taksi",gps:"GPS",bills:"Faturalar",vehicles:"Araçlarım",sales:"Auto Market",twitter:"Twitter",camera:"Kamera",photos:"Galeri"};
let bridge=null,loaded=false,busy=true,closed=false,revision=0,number=0,powered=1,silent=0,theme=0,wallpaper=0,unread=0,balance=0,view="home",peer=0,contacts=new Map(),messages=[],threads=[],bankRows=[],listKind=0,listRows=0,nextBefore=0,retry,busyTimeout,callMode=0,callNumber=0,callSeconds=0,callAlias="",callAliasHex="",clockMinute=-1,clockTimer,liveTimer=0,livePending=false,bankPending=false,keepHistory=false;
let ownPhoto="",airplane=0,avatar=0,profileName="Savana Mobil",favorites=new Set(),callRows=[],missedOnly=false;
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
function notice(text){$("notice").textContent=text||"";if(view==="camera")setText("camera-feedback",text||"")}
function setBusy(value){busy=value;clearTimeout(busyTimeout);if(value)busyTimeout=setTimeout(()=>{busy=false;cancelCameraRequest();notice("Yanıt alınamadı. Yenileyip tekrar deneyin.");render()},10000)}
function send(action,a=0,b=0,hex="",live=false){if(!bridge||!loaded||busy||closed)return false;if(airplane&&action!==9&&action!==10&&!(action>=56&&action<=59)&&action!==64){notice("Uçak modu açık.");return false;}keepHistory=live||[6,60,61].includes(action);setBusy(true);notice("");bridge.emit("savana:phoneaction",action,a,b,revision,hex);render();return true}
function setText(id,value){const node=$(id),text=String(value);if(node.textContent!==text)node.textContent=text}
function setHidden(id,value){const node=$(id);if(node.hidden!==value)node.hidden=value}
function clock(){if(closed||!powered)return;const d=new Date(),minute=Math.floor(d.getTime()/60000);if(minute===clockMinute)return;clockMinute=minute;setText("clock",timeFormat.format(d));setText("date",dateFormat.format(d))}
const duration=s=>String(Math.floor(s/60)).padStart(2,"0")+":"+String(s%60).padStart(2,"0");
function renderCall(){
 const visible=!!callMode&&!!powered;setHidden("call-status",!visible);if(!visible)return;
 const incoming=callMode===2,connected=callMode===3;
 $("call-status").classList.toggle("incoming",incoming);$("call-status").classList.toggle("connected",connected);
 setText("call-caption",incoming?"Gelen arama":connected?"Görüşme devam ediyor":"Giden arama");
 setText("call-countdown",duration(callSeconds));setText("call-peer",callAlias||String(callNumber));
 setText("call-number",callAlias?String(callNumber):"");setHidden("call-number",!callAlias);
 setText("call-avatar",callAlias?Array.from(callAlias.trim())[0]?.toLocaleUpperCase("tr-TR")||"•":"☎");
 setHidden("call-accept",!incoming);
 const rejectTitle=incoming?"Aramayı reddet":connected?"Görüşmeyi sonlandır":"Aramayı iptal et";
 $("call-reject").setAttribute("aria-label",rejectTitle);$("call-reject").title=rejectTitle;
}
// Call controls are independent of app requests and never modify contact/message state.
function sendCallControl(action){
 if(!bridge||!loaded||!powered||airplane||closed||!callMode||(action===13&&callMode!==2))return false;
 bridge.emit("savana:phoneaction",action,callNumber,0,revision,"");return true;
}
$("call-accept").onclick=()=>sendCallControl(13);
$("call-reject").onclick=()=>sendCallControl(14);
function callUpdate(mode,n,seconds,hex){callMode=mode;callNumber=n;callSeconds=seconds;if(hex!==callAliasHex){callAliasHex=hex;callAlias=decode(hex)}renderCall()}
$("thread-call").onclick=()=>dial(peer);
function dial(n){if(callMode)return notice("Önce mevcut aramayı bitir.");if(!n||n===number)return notice("Geçerli bir numara gir.");if(send(12,n)){view="calls";$("dial-number").value=n;document.activeElement?.blur?.();render()}}
function callHistory(end){if(!end){callRows=[];return}setBusy(false);renderHistory();render()}
function callRow(n,out,status,at,secs){callRows.push({n,out,status,at,secs})}
function renderHistory(){const wrap=$("call-history");wrap.replaceChildren();const names=["Çalıyor","Görüşme","Cevapsız","Reddedildi","İptal edildi","Ulaşılamıyor","Meşgul"];for(const {n,out,status,at,secs} of callRows){if(missedOnly&&(out||status!==2))continue;const r=row(label(n),(out?"Giden":"Gelen")+" · "+(names[status]||"Bilinmiyor")+" · "+stamp(at)+(secs?" · "+duration(secs):""));r.append(btn("Ara",()=>dial(n)));wrap.append(r)}if(!wrap.children.length)wrap.append(el("p","",missedOnly?"Cevapsız arama yok.":"Arama geçmişi boş."));$("call-filter-all").classList.toggle("filter-selected",!missedOnly);$("call-filter-missed").classList.toggle("filter-selected",missedOnly)}
function renderPeople(){const people=$("call-contact-list"),faves=$("favorite-list"),q=normalizeName($("call-contact-search").value);people.replaceChildren();faves.replaceChildren();for(const [n,name] of contacts){const make=()=>{const r=row(name,String(n));r.append(btn("Ara",()=>dial(n)),btn("Mesaj",()=>openThread(n)),btn(favorites.has(n)?"★":"☆",()=>send(42,n,favorites.has(n)?0:1)));return r};if(!q||String(n).includes(q)||normalizeName(name).includes(q))people.append(make());if(favorites.has(n))faves.append(make())}if(!people.children.length)people.append(el("p","",q?"Kişi bulunamadı.":"Kayıtlı kişi yok."));if(!faves.children.length)faves.append(el("p","","Favori kişin yok."));const manage=btn("Kişileri yönet",()=>openPage("contacts"));manage.className="call-link";people.append(manage)}
$("call-contact-search").oninput=renderPeople;$("call-filter-all").onclick=()=>{missedOnly=false;renderHistory()};$("call-filter-missed").onclick=()=>{missedOnly=true;renderHistory()};
let wallpaperDetail=false;
function render(){
 const wallOpen=view==="settings"&&wallpaperDetail; $("settings").classList.toggle("wallpaper-detail-open",wallOpen);setHidden("settings-wall",!wallOpen);setHidden("wall-open",wallOpen);
 const cam=!!powered&&view==="camera"&&!closed;setHidden("camera-controls",!cam);document.body?.classList.toggle("camera-mode",cam);
 $("phone").classList.toggle("app-open",!!powered&&view!=="home");$("phone").classList.toggle("phone-off",!powered);
 $("phone").classList.toggle("light",theme===1);for(let i=0;i<3;i++)$("phone").classList.toggle("wall"+i,wallpaper===i);
 setHidden("home",!powered||view!=="home");setHidden("app",!powered||view==="home");setHidden("off",!!powered);
 setText("title",wallOpen?"Arka plan":view==="thread"?label(peer):titles[view]||"");setHidden("thread-call",view!=="thread");$("phone").classList.toggle("thread-open",view==="thread");$("phone").classList.toggle("photos-open",view==="photos");pages.forEach(p=>setHidden(p,view!==p));
 setText("carrier",number?"Savana Mobil":"Hat yok");setText("line-state",airplane?"Uçak modu":number?"Hat aktif":"Hat bulunmuyor");setText("home-hint",number?"":"Devlet marketinden hat satın alabilirsin.");
 setHidden("badge",!unread);setText("badge",unread>99?"99+":String(unread));
 setHidden("home-line",!number);setText("home-number",number?String(number):"");setText("number",number||"Hat yok");setText("active-line",airplane?"Uçak modu":number?"Aktif":"Pasif");setText("airplane",airplane?"Açık":"Kapalı");$("airplane").classList.toggle("on",!!airplane);setText("phone-profile-name",profileName);renderProfilePhoto();for(let i=0;i<3;i++)$("wall-"+i).classList.toggle("selected",wallpaper===i);socialRender();setText("silent",silent?"Açık":"Kapalı");$("silent").classList.toggle("on",!!silent);
 setText("theme",theme===0?"Açık":"Kapalı");$("theme").setAttribute("aria-pressed",String(theme===0));setText("wall",["Mor-yeşil","Turkuaz","Mor-mavi"][wallpaper]||"Mor-yeşil");setText("balance",money(balance));
 renderCall();clock();for(const name of ["home","transfer","history","bills"])$("bank-view-"+name).disabled=busy;
 setText("peer-title",label(peer));setHidden("older",!nextBefore);setHidden("peer-title",true);
 for(const b of document.querySelectorAll("form button,#refresh,#silent,#theme,#wall,#power-off,#power-on,#older,#airplane,.avatar-buttons button,.settings-wall-option,.row button,#twitter button"))if(b.disabled!==busy)b.disabled=busy;
}
const normalizeName=value=>String(value).trim().toLocaleLowerCase("tr-TR");
function messageMatches(value){const q=normalizeName(value);if(!q)return [];return Array.from(contacts).filter(([n,name])=>String(n).includes(q)||normalizeName(name).includes(q))}
function updateMessageMatches(){const wrap=$("message-matches");wrap.replaceChildren();const q=$("message-number").value.trim(),matches=messageMatches(q);wrap.hidden=!q||!matches.length;for(const [n,name] of matches){const b=btn(name,()=>{$("message-number").value=String(n);wrap.hidden=true;openThread(n)});b.className="contact-match";b.append(el("small","",String(n)));wrap.append(b)}}
function openPage(page){if(busy||!powered||cameraRequest)return;if(airplane&&!["settings","camera","photos"].includes(page)){notice("Uçak modu açık. Ayarlardan kapat.");return}if(!["settings","gps","bank","bills","vehicles","sales","camera","photos"].includes(page)&&!number){notice("Önce devlet marketinden hat satın al.");return}view=page;if(page==="settings"){wallpaperDetail=false;$("settings").scrollTop=0;}if(page==="bank")$("bank-view-home").checked=true;if(page==="twitter"){twitterPane="feed";socialTab="feed";renderSocialFeed();}if(page!=="settings")closeProfilePhoto();notice("");render();if(page==="camera"){setText("camera-hint","WASD: kadraj · Sol tık: çek · Sağ tık: kamera · Tekerlek: yakınlaştır · ESC: çık");cameraMode=1;$("camera-angle").value=0;applyCamera();}else refresh()}
function refresh(){if(view==="camera")return;if(view==="photos"){renderPhotos();return}if(view==="calls")send(11);else if(view==="contacts")send(1);else if(view==="messages")send(2);else if(view==="thread")send(3,peer,0);else if(view==="bank")send($("bank-view-bills").checked?25:7);else if(view==="taxi")send(15);else if(view==="gps")send(24);else if(view==="vehicles")send(27);else if(view==="sales")send(33);else if(view==="twitter"){if(twitterPane==="feed")send(43);else if(twitterPane==="comments")send(44,selectedPost);else if(twitterPane==="profile")send(49,socialTarget)}else send(10)}
function home(){closeSharedPhoto();if(!powered||busy||cameraRequest)return;clearTimeout(cameraWheelTimer);if(view==="photos"){closePhotoDetail();photoGroup="";photoPane="library";}if(view==="camera"&&cameraActive){send(57);cameraActive=false;}view="home";notice("");render()}
function back(){if(closeSharedPhoto())return;if(view==="settings"&&wallpaperDetail){wallpaperDetail=false;render();return}if(view==="photos"&&photoSelected){closePhotoDetail();renderPhotos();return}if(view==="photos"&&photoGroup){photoGroup="";renderPhotos();return}if(view==="contacts"){openPage("calls");return}if(view==="twitter"&&twitterPane!=="feed"){twitterPane="feed";render();if(!busy)send(43);return}if(view==="thread"){view="messages";render();if(!busy)send(2)}else home()}
// The ID index belongs to a single conversation. Manual reload replaces its contents.
const messageIds=new Set(),pendingMessages=[];
function resetMessages(){messages=[];messageIds.clear();pendingMessages.length=0;nextBefore=0}
function openThread(n){
 if(!n||n===number){notice("Geçerli bir telefon numarası gir.");return}
 if(busy)return;
 $("message-new").open=false;peer=n;resetMessages();view="thread";$("message-list").replaceChildren();render();send(3,n,0)
}
function state(n,s,p,t,w,bank,count,rev,air=0,ava=0,name="Savana Mobil"){if(!Number.isInteger(rev))return;if(cameraRequest&&(n!==number||String(name).replace(/_/g," ")!==profileName))cancelCameraRequest();if(n!==number||String(name).replace(/_/g," ")!==profileName){ownPhoto="";socialOwnHandle="";mediaCache.clear();mediaQueue=[];finishMediaRead()}number=n;silent=s;powered=p;theme=t;wallpaper=w;balance=bank;unread=count;revision=rev;airplane=!!air;avatar=ava;profileName=String(name).replace(/_/g," ");loaded=true;setBusy(false);clearInterval(retry);if(!powered){cancelCameraRequest();cameraActive=false;view="home";}render()}
function startList(kind,a,b,rows){
 if(kind===3&&a!==peer){listKind=0;return}
 listKind=kind;listRows=rows;
 if(kind===1){contacts=new Map();favorites=new Set()}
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
function contact(n,hex,favorite=0){if(listKind===1){contacts.set(n,decode(hex));if(favorite)favorites.add(n)}}
function renderThreads(){const wrap=$("thread-list"),q=normalizeName($("thread-search").value);wrap.replaceChildren();for(const m of threads){if(q&&!normalizeName(label(m.n)+" "+m.n+" "+m.body).includes(q))continue;const r=row(label(m.n),m.body.slice(0,45)+" · "+stamp(m.at));r.append(btn("Aç",()=>openThread(m.n)));wrap.append(r)}if(!wrap.children.length)wrap.append(el("p","",q?"Mesaj bulunamadı.":"Henüz mesaj yok."))}
$("thread-search").oninput=renderThreads;
let sharedPhotoViewer=null;
function closeSharedPhoto(){if(!sharedPhotoViewer)return false;sharedPhotoViewer.remove();sharedPhotoViewer=null;return true;}
function viewSharedPhoto(src){
 closeSharedPhoto();
 const viewer=el("div","shared-photo-viewer"),img=el("img");img.src=src;img.alt="Paylaşılan fotoğraf";viewer.append(img);viewer.onclick=closeSharedPhoto;$("phone").append(viewer);sharedPhotoViewer=viewer;
}
function message(kind,id,n,mine,at,read,hex,image="",hasLocation=0,hd=0,zone=""){
 if(kind!==listKind)return;
 if(kind===2){threads.push({n,at,body:decode(hex)});return}
 if(kind!==3||n!==peer||messageIds.has(id))return;
 messageIds.add(id);
 const bubble=el("div","bubble"+(mine?" mine":""),decode(hex));
 if(safeAvatar(image)){const img=el("img","shared-photo");img.decoding="async";img.src="data:image/jpeg;base64,"+image;bubble.classList.add("has-photo");img.alt="Paylaşılan fotoğraf";bindSharedMedia(img,1,id,hd);bubble.append(img)}
 if(hasLocation){if(zone)bubble.append(el("strong","message-location-name",String(zone)));bubble.append(btn("Haritada göster",()=>send(63,id)));}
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
 if(kind===1){const wrap=$("contact-list");wrap.replaceChildren();for(const [n,name] of contacts){const r=row(name,String(n));r.append(btn("Ara",()=>dial(n)),btn("Mesaj",()=>openThread(n)),btn("Düzenle",()=>{$("contact-number").value=n;$("contact-name").value=name}),btn("Sil",()=>send(5,n)));wrap.append(r)}if(!contacts.size)wrap.append(el("p","","Rehberin boş."));updateMessageMatches();renderPeople();renderHistory()}
 if(kind===2)renderThreads();
 if(kind===3)finishMessages();
 if(kind===7){const wrap=$("bank-list");wrap.replaceChildren();for(const m of bankRows)wrap.append(row((m.delta>0?"+":"")+money(m.delta),stamp(m.at)+" · Bakiye "+money(m.after)));if(!bankRows.length)wrap.append(el("p","","Henüz hareket yok."))}
 render()
}
function scheduleLive(){if(airplane||liveTimer||closed||(!livePending&&!bankPending))return;liveTimer=setTimeout(()=>{liveTimer=0;if(closed||!powered){livePending=false;bankPending=false;return}if(busy){scheduleLive();return}if(view==="bank"&&bankPending){bankPending=false;livePending=false;if(!send(7)){bankPending=true;scheduleLive()}return}bankPending=false;if(view!=="thread"&&view!=="messages"){livePending=false;return}if(!livePending)return;livePending=false;if(view==="thread")send(3,peer,0,"",true);else send(2)},450)}
function alert(count,isMoney,bank,muted,senderNumber,transferAmount=0){unread=count;balance=bank;if(!airplane&&(isMoney||!muted))notice(isMoney?(transferAmount>0?"Hesabınıza para girişi yapıldı. "+money(transferAmount):"Banka transferi geldi."):"Yeni mesaj aldın.");if(isMoney&&view==="bank"){bankPending=true;scheduleLive()}if(!isMoney&&(view==="messages"||(view==="thread"&&(!senderNumber||senderNumber===peer)))){livePending=true;scheduleLive()}render()}
function close(){if(bridge&&!closed){cancelCameraRequest();if(mediaUpload)abortMediaUpload();mediaQueue=[];clearTimeout(mediaReadTimer);mediaRead=null;closed=true;setHidden("camera-controls",true);clearInterval(retry);clearInterval(clockTimer);clearTimeout(liveTimer);clearTimeout(socialLiveTimer);clearTimeout(busyTimeout);$("phone").classList.toggle("phone-leave",true);setTimeout(()=>bridge.emit("savana:close",1),qualityMode()==="high"?290:qualityMode()==="low"?0:180)}}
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
$("message-location").onclick=()=>{if(peer)send(61,peer)};
$("message-photo").onclick=()=>{const target=peer;gallerySharePicker($("message-media-picker"),p=>{thumbnailShare(p,(img,hd)=>{if(view==="thread"&&peer===target){sendSharedMedia(60,target,img,hd);setHidden("message-media-picker",true)}})})};

$("new-thread").onsubmit=e=>{e.preventDefault();const value=$("message-number").value.trim(),n=num(value);if(n)return openThread(n);const exact=messageMatches(value).filter(([unused,name])=>normalizeName(name)===normalizeName(value));if(exact.length===1)return openThread(exact[0][0]);notice(exact.length>1?"Aynı isimli kişilerden birini seç.":"Numara gir veya rehberden bir kişi seç.");updateMessageMatches()};
$("message-form").onsubmit=e=>{
 e.preventDefault();
 const hex=encode($("message-body").value.trim());
 if(!hex||hex.length>1280)return notice("Mesaj boş veya çok uzun.");
 if(send(6,peer,0,hex))$("message-body").value=""
};
$("transfer-form").onsubmit=e=>{e.preventDefault();const n=num($("transfer-number").value),amount=Number($("amount").value);if(!n||n===number||!Number.isInteger(amount)||amount<1||amount>balance)return notice("Numara veya tutar geçersiz.");if(send(8,n,amount))$("amount").value=""};
$("older").onclick=()=>{if(nextBefore)send(3,peer,nextBefore)};$("back").onclick=back;$("refresh").onclick=refresh;$("home-button").onclick=()=>view==="home"?close():home();$("close").onclick=close;
$("wall-open").onclick=()=>{wallpaperDetail=true;$("settings").scrollTop=0;render()};
$("airplane").onclick=()=>send(9,5,airplane?0:1);for(let i=0;i<3;i++)$("wall-"+i).onclick=()=>send(9,4,i);$("silent").onclick=()=>send(9,1,silent?0:1);$("theme").onclick=()=>send(9,3,theme?0:1);$("wall").onclick=()=>send(9,4,(wallpaper+1)%3);$("power-off").onclick=()=>send(9,2,0);$("power-on").onclick=()=>send(9,2,1);
document.querySelectorAll("[data-app]").forEach(b=>b.onclick=()=>openPage(b.dataset.app));
let cameraMoveAt=0;
document.addEventListener("keydown",e=>{const direction={KeyW:1,KeyS:2,KeyA:3,KeyD:4,ArrowUp:1,ArrowDown:2,ArrowLeft:3,ArrowRight:4}[e.code]||{w:1,s:2,a:3,d:4}[String(e.key).toLowerCase()];if(direction&&view==="camera"){e.preventDefault();const now=Date.now();if(cameraActive&&!cameraRequest&&!closed&&bridge&&loaded&&now-cameraMoveAt>=95){cameraMoveAt=now;bridge.emit("savana:cameramove",direction)}return}if(e.key==="Escape"){e.preventDefault();if(closeSharedPhoto())return;if(view==="camera"){cancelCameraRequest();setBusy(false);home()}else close()}else if(callMode&&!e.repeat&&!/INPUT|TEXTAREA/.test(e.target?.tagName||"")){const key=e.key.toLowerCase();if(key==="n"||(key==="y"&&callMode===2)){e.preventDefault();sendCallControl(key==="y"?13:14)}}});document.addEventListener("contextmenu",e=>e.preventDefault(),{capture:true});
let taxiStatus=0,taxiDuty=false,taxiDestination=null;
function taxiUpdate(state,name,fare){taxiStatus=state;setText("taxi-state",["Hazır","Taksi aranıyor","Şoför geliyor","Yolculuk"][state]||"Hazır");setText("taxi-driver",name||"");setText("taxi-fare",state===3?money(fare):"");setHidden("taxi-request",state!==0||taxiDuty);setHidden("taxi-cancel",state===0);if(view==="taxi"){setBusy(false);render()}}
const taxiMap=$("taxi-map"),taxiLayer=$("taxi-map-content");
let mapZoom=1,mapX=0,mapY=0,mapDrag=null,mapBounds=null,mapTransform="";
function mapClamp(b){mapX=Math.min(0,Math.max(b.width*(1-mapZoom),mapX));mapY=Math.min(0,Math.max(b.height*(1-mapZoom),mapY));if(taxiLayer.style){const transform="translate("+mapX+"px,"+mapY+"px) scale("+mapZoom+")";if(transform!==mapTransform){mapTransform=transform;taxiLayer.style.transform=transform;taxiLayer.style.setProperty("--taxi-inverse",String(1/mapZoom))}}}
taxiMap.onwheel=e=>{e.preventDefault();const b=taxiMap.getBoundingClientRect(),x=e.clientX-b.left,y=e.clientY-b.top,old=mapZoom;mapZoom=Math.max(1,Math.min(8,mapZoom*(e.deltaY<0?1.25:0.8)));mapX=x-(x-mapX)*mapZoom/old;mapY=y-(y-mapY)*mapZoom/old;mapClamp(b)};
taxiMap.onpointerdown=e=>{if(e.button!==0)return;mapBounds=taxiMap.getBoundingClientRect();mapDrag=[e.clientX,e.clientY,mapX,mapY];taxiMap.setPointerCapture?.(e.pointerId)};
taxiMap.onpointermove=e=>{if(!mapDrag)return;mapX=mapDrag[2]+e.clientX-mapDrag[0];mapY=mapDrag[3]+e.clientY-mapDrag[1];mapClamp(mapBounds)};
taxiMap.onpointerup=taxiMap.onpointercancel=()=>{mapDrag=null;mapBounds=null};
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
  const item=row(zone+(code>0?" #"+code:""),name);
  if(active!==code)item.append(btn("Hedefi işaretle",()=>send(22,code)));
  else item.append(el("small","","Hedef aktif"));
  wrap.append(item)
 }else if(code)wrap.append(el("p","","Bu numarada aktif mülk bulunamadı."));
 setHidden("gps-active",!active);setText("gps-active-label",active===-2?"Aktif hedef: Araç":active===-1?"Aktif hedef: Paylaşılan konum":active===-3?"Aktif hedef: Harita":active?"Aktif hedef #"+active:"");setBusy(false);render()
}
$("gps-form").onsubmit=e=>{e.preventDefault();const raw=$("gps-number").value.trim();if(!/^[1-9]\d{0,3}$/.test(raw))return notice("1–9999 arası bir mülk numarası gir.");send(21,Number(raw))};
$("gps-stop").onclick=()=>send(23);
let billRows=[];
function billsStart(){billRows=[]}
function billRow(id,kind,asset,due,amount,penalty,paid,reason="",officer=""){if(view==="bank"&&$("bank-view-bills").checked&&Number.isInteger(id))billRows.push({id,kind,asset,due,amount,penalty,paid,reason,officer})}
function billsEnd(){if(view!=="bank"||!$("bank-view-bills").checked){setBusy(false);return}const wrap=$("bills-list");wrap.replaceChildren();setText("bill-total",money(billRows.filter(b=>!b.paid).reduce((n,b)=>n+b.amount+b.penalty,0)));for(const b of billRows){const r=row((["Ev kirası","Ev vergisi","Araç vergisi","İdari ceza","Trafik cezası","Hastane faturası"][b.kind]||"Fatura")+" #"+b.asset,money(b.amount+b.penalty)+" · "+stamp(b.due)+(b.paid?" · Ödendi":b.penalty?" · Gecikmiş":" · Bekliyor"));r.children[0].append(el("strong","bill-amount",money(Number(b.amount)+Number(b.penalty))));if(b.reason)r.append(el("p","",b.reason+(b.officer?(b.kind===5?" · Sağlık personeli: ":" · Memur: ")+b.officer:"")));if(!b.paid)r.append(btn("Bankadan öde",()=>send(26,b.id)));wrap.append(r)}if(!billRows.length)wrap.append(el("p","","Faturan bulunmuyor."));setBusy(false);render()}
function myVehicles(raw){if(view!=="vehicles")return;let rows;try{rows=JSON.parse(raw)}catch{return}if(!Array.isArray(rows))return;const wrap=$("my-vehicle-list");wrap.replaceChildren();for(const v of rows){const r=row(v.name+" · SVN"+String(v.plate).padStart(5,"0"),(v.blocked?"Kısıtlı":v.parked?"Park edilmiş":"Haritada")+" · Yakıt %"+v.fuel+" · "+v.km+" km · Vergi "+money(v.tax));if(v.parked&&!v.blocked)r.append(btn("Aracı çıkar",()=>send(28,v.id)));if(!v.blocked)r.append(btn("Konumu işaretle",()=>send(29,v.id)));wrap.append(r)}if(!rows.length)wrap.append(el("p","","Kayıtlı aracın yok."));setBusy(false);render()}
$("vehicle-gps-clear").onclick=()=>send(30);
let saleRows=[];
function saleStart(){saleRows=[]}
function saleRow(id,name,plate,price,km,hp,color,tax,seller,mine,phone){saleRows.push({id,name,plate,price,km,hp,color,tax,seller:seller.replace(/_/g," "),mine,phone})}
function saleEnd(){if(view!=="sales")return;const wrap=$("sale-list");wrap.replaceChildren();const search=$("sale-search").value.toLocaleLowerCase("tr-TR");for(const v of saleRows){const plate="SVN"+String(v.plate).padStart(5,"0");if(!(v.name+" "+plate+" "+v.seller).toLocaleLowerCase("tr-TR").includes(search))continue;const r=row(v.name+" · "+plate,money(v.price)+" · "+v.seller);r.append(el("p","",v.km+" km · Motor %"+v.hp+" · Renk "+v.color+" · Vergi "+money(v.tax)));if(v.mine)r.append(btn("İlanı kaldır",()=>send(35,v.id)));else if(v.phone>0)r.append(btn("Telefonla ara",()=>dial(v.phone)),btn("SMS bırak",()=>openThread(v.phone)));else r.append(el("p","","Satıcının aktif hattı yok."));wrap.append(r)}if(!wrap.children.length)wrap.append(el("p","","İlan bulunmuyor."));setBusy(false);render()}
$("sale-search").oninput=saleEnd;

// Server-authoritative Twitter. A feed/detail batch is committed only to the matching visible view.
let socialTab="feed",twitterPane="feed",selectedPost=0,selectedMedia=0,feedCursor=0,commentCursor=0,socialAdmin=false,socialBatch=null,socialLiveTimer=0;
const feedTweets=new Map(),detailComments=new Map();
const initials=name=>String(name).replace(/_/g," ").trim().split(/\s+/).slice(0,2).map(x=>x[0]||"").join("").toLocaleUpperCase("tr-TR");
function socialRender(){for(const p of ["feed","post","comments","profile","people"])setHidden("twitter-"+p,twitterPane!==p);setText("twitter-name",profileName);setText("twitter-handle","@"+(socialOwnHandle||profileName.replace(/[ _]/g,"")));setText("twitter-avatar",initials(profileName));paintAvatar($("twitter-avatar"),ownPhoto);setHidden("twitter-feed-more",!feedCursor);setHidden("twitter-comment-more",!commentCursor)}
function socialIdentity(v){const r=el("div","twitter-identity"),a=el("span","twitter-avatar",initials(v.name)),n=el("div");paintAvatar(a,v.photo);n.append(el("strong","",v.name.replace(/_/g," ")));if(v.verified)n.append(el("span","social-verified","✓"));if(v.handle)n.append(el("small","","@"+v.handle));r.append(a,n,el("time","",stamp(v.at)));return r}
function socialMedia(id){return el("div","twitter-media-card media-"+id)}
function removeSocial(post,comment){let armed=false;const b=btn("Kaldır",()=>{if(!armed){armed=true;b.textContent="Onayla";return}send(48,post,comment)});return b}
function openTweet(id){if(busy)return;selectedPost=id;commentCursor=0;detailComments.clear();$("twitter-detail-post").replaceChildren();$("twitter-comment-list").replaceChildren();$("twitter-reply").value="";twitterPane="comments";render();send(44,id)}
const knownSocialHandles=new Map();
function socialBody(body){if(!/[@#][\p{L}\p{N}_]+/u.test(body))return el("p","twitter-content",body);const p=el("p","twitter-content");for(const part of String(body).split(/([@#][\p{L}\p{N}_]+)/gu)){
 if(part.startsWith("@")&&knownSocialHandles.has(part.slice(1).toLowerCase())){p.append(el("span","social-token",part));}
 else if(part.startsWith("#"))p.append(el("span","social-token",part));else p.append(document.createTextNode?document.createTextNode(part):el("span","",part));
 }return p;}
function renderTrends(tweets){const counts=new Map();for(const v of tweets){if(v.handle&&v.author)knownSocialHandles.set(v.handle.toLowerCase(),v.author);for(const tag of new Set((String(v.body||"").match(/#[\p{L}\p{N}_]+/gu)||[]).map(x=>x.toLowerCase())))counts.set(tag,(counts.get(tag)||0)+1);}
 const wrap=$("social-trends");wrap.replaceChildren();const top=[...counts].sort((a,b)=>b[1]-a[1]).slice(0,4);wrap.hidden=!top.length;if(top.length){wrap.append(el("strong","","Akıştaki etiketler"));for(const [tag,count] of top)wrap.append(el("span","social-token",tag+" · "+count));}}
function renderSocialFeed(){
 const wrap=$("twitter-feed-list"),top=wrap.scrollTop,all=Array.from(feedTweets.values());
 const handle=(socialOwnHandle||profileName.replace(/[ _]/g,"")).toLocaleLowerCase("tr-TR");
 const shown=socialTab==="mentions"?all.filter(v=>(String(v.body||"").match(/@[\p{L}\p{N}_]+/gu)||[]).some(tag=>tag.slice(1).toLocaleLowerCase("tr-TR")===handle)):all;
 for(const tab of ["feed","mentions","trends"]){const button=$("social-"+tab+"-tab");button.classList.toggle("active",socialTab===tab);button.setAttribute("aria-pressed",String(socialTab===tab));}
 renderTrends(all);
 setHidden("social-trends",socialTab!=="trends"||!$("social-trends").children.length);
 wrap.replaceChildren(...(socialTab==="trends"?[]:shown.map(v=>tweetCard(v,false))));
 if(socialTab==="trends"){if(!$("social-trends").children.length)wrap.append(el("p","social-empty","Henüz gündem etiketi yok."));}
 else if(!shown.length)wrap.append(el("p","social-empty",socialTab==="mentions"?"Yüklenen tweetlerde bahseden yok.":"Henüz tweet yok."));
 wrap.scrollTop=top;
}
for(const tab of ["feed","mentions","trends"])$("social-"+tab+"-tab").onclick=()=>{socialTab=tab;renderSocialFeed()};
function tweetCard(v,detail){const r=el("article","twitter-tweet");r.append(socialIdentity(v));if(v.body)r.append(socialBody(v.body));if(safeAvatar(v.image)){const img=el("img","shared-photo");img.decoding="async";img.src="data:image/jpeg;base64,"+v.image;img.alt="Tweet fotoğrafı";bindSharedMedia(img,2,v.id,v.hd);r.append(img)}else if(v.media>=1&&v.media<=6)r.append(socialMedia(v.media));const actions=el("div","twitter-actions");const like=btn((v.liked?"♥ ":"♡ ")+v.likes,()=>send(46,v.id,v.liked?0:1,detail?"1":""));like.className=v.liked?"liked":"";actions.append(like,btn("Yorum "+v.comments,()=>{if(!detail)openTweet(v.id)}));if(v.mine||socialAdmin)actions.append(removeSocial(v.id,0));r.append(actions);return r}
function commentCard(v){const r=el("article","twitter-tweet twitter-reply-card");r.append(socialIdentity(v),socialBody(v.body));if(v.mine||socialAdmin){const a=el("div","twitter-actions");a.append(removeSocial(selectedPost,v.id));r.append(a)}return r}
function socialStart(post,before,rows,admin){socialBatch={post,before,rows,admin,tweets:[],comments:[]}}
function socialTweet(id,name,hex,media,at,likes,liked,comments,mine,ava,author,handle,verified,photo="",image="",hd=0){if(socialBatch)socialBatch.tweets.push({id,name:String(name),body:decode(hex),media,image,hd,at,likes,liked,comments,mine,avatar:ava,author,handle,verified,photo})}
function socialComment(id,name,hex,at,mine,ava,author,handle,verified,photo=""){if(socialBatch)socialBatch.comments.push({id,name:String(name),body:decode(hex),at,mine,avatar:ava,author,handle,verified,photo})}
function socialEnd(post,before,rows){const batch=socialBatch;socialBatch=null;setBusy(false);if(!batch||batch.post!==post||batch.before!==before||view!=="twitter"){render();return}socialAdmin=!!batch.admin;if(!post&&twitterPane==="profile"){$("social-profile-tweets").replaceChildren(...batch.tweets.map(v=>tweetCard(v,false)));render();return}if(!post&&twitterPane==="feed"){if(!before)feedTweets.clear();for(const v of batch.tweets)feedTweets.set(v.id,v);feedCursor=rows===20&&batch.tweets.length?batch.tweets[batch.tweets.length-1].id:0;renderSocialFeed()}else if(post===selectedPost&&twitterPane==="comments"){const wrap=$("twitter-comment-list");if(!batch.tweets.length){$("twitter-detail-post").replaceChildren(el("p","","Tweet artık mevcut değil."));wrap.replaceChildren();commentCursor=0;render();return}$("twitter-detail-post").replaceChildren(tweetCard(batch.tweets[0],true));if(!before)detailComments.clear();for(const v of batch.comments)detailComments.set(v.id,v);wrap.replaceChildren(...Array.from(detailComments.values(),commentCard));if(!detailComments.size)wrap.append(el("p","","Henüz yanıt yok."));commentCursor=rows===20&&batch.comments.length?batch.comments[batch.comments.length-1].id:0}render()}
function socialAck(action,id){if(action===45){$("twitter-post-content").value="";chooseMedia(0);socialCount();if(view==="twitter")twitterPane="feed"}if(action===47)$("twitter-reply").value="";if(action===48&&!id&&view==="twitter")twitterPane="feed";render()}
function socialPulse(post,kind){if(closed||!powered||airplane)return;if(view!=="twitter"||twitterPane==="people"||twitterPane==="post"||(twitterPane==="comments"&&selectedPost!==post)||socialLiveTimer)return;function update(){socialLiveTimer=0;if(closed||!powered||airplane||view!=="twitter"||twitterPane==="post")return;if(busy){socialLiveTimer=setTimeout(update,600);return}refresh()}socialLiveTimer=setTimeout(update,600)}
let sharedTweetPhoto="",sharedTweetHD="";
function chooseMedia(id){sharedTweetPhoto="";sharedTweetHD="";selectedMedia=id;const wrap=$("twitter-media-preview");wrap.replaceChildren();if(id)wrap.append(socialMedia(id));setHidden("twitter-media-preview",!id);setHidden("twitter-media-clear",!id);setHidden("twitter-media-picker",true)}
function mediaPicker(start){const wrap=$("twitter-media-picker");wrap.replaceChildren();for(let i=start;i<start+3;i++){const b=btn((start===1?"Fotoğraf ":"GIF ")+(i-start+1),()=>chooseMedia(i));b.className="twitter-media-card media-"+i;wrap.append(b)}setHidden("twitter-media-picker",false)}
function socialCount(){setText("twitter-char-count",Array.from($("twitter-post-content").value).length+"/280")}
function socialText(value){const text=String(value).trim();if(Array.from(text).length>280||/[\x00-\x08\x0b\x0c\x0e-\x1f\x7f-\x9f]/.test(text))return null;return encode(text)}
$("twitter-compose-open").onclick=()=>{if(busy)return;twitterPane="post";render()};$("twitter-post-content").oninput=socialCount;$("twitter-media-photo").onclick=()=>gallerySharePicker($("twitter-media-picker"),p=>{thumbnailShare(p,(img,hd)=>{if(view!=="twitter"||twitterPane!=="post")return;chooseMedia(0);sharedTweetPhoto=img;sharedTweetHD=hd;const elImg=el("img","shared-photo");elImg.src="data:image/jpeg;base64,"+(hd||img);$("twitter-media-preview").append(elImg);setHidden("twitter-media-preview",false);setHidden("twitter-media-clear",false)})});
$("twitter-media-gif").hidden=true;$("twitter-media-clear").onclick=()=>chooseMedia(0);
$("twitter-post-send").onclick=()=>{const hex=socialText($("twitter-post-content").value);if(hex===null||(!hex&&!sharedTweetPhoto))return notice("En fazla 280 karakter veya bir fotoğraf seç.");if(sharedTweetPhoto)sendSharedMedia(62,0,hex+"|"+sharedTweetPhoto,sharedTweetHD);else send(45,0,0,hex)};
$("twitter-reply-send").onclick=()=>{const hex=socialText($("twitter-reply").value);if(!hex)return notice("1–280 karakterlik bir yanıt yaz.");send(47,selectedPost,0,hex)};
$("twitter-feed-more").onclick=()=>{if(feedCursor)send(43,feedCursor)};$("twitter-comment-more").onclick=()=>{if(commentCursor)send(44,selectedPost,commentCursor)};
let socialTarget=0,socialOwnHandle="";
function openSocialProfile(id){if(busy)return;socialTarget=id;twitterPane="profile";render();send(49,id)}
function profileReceived(id,name,handle,bioHex,ava,verified,followers,following,follows,mine,admin,photo=""){
 socialTarget=id;if(mine)socialOwnHandle=handle;const w=$("social-profile-info"),portrait=el("span","twitter-avatar social-profile-photo",initials(name));paintAvatar(portrait,photo);const profileRow=el("div","social-profile-row");profileRow.append(portrait);if(mine){const edit=btn("✎",()=>{if(busy)return;view="settings";render();setHidden("profile-photo-actions",false);setHidden("profile-photo-choices",true)});edit.className="social-profile-edit";edit.setAttribute("aria-label","Profili düzenle");edit.title="Profili düzenle";profileRow.append(edit)}w.replaceChildren(el("div","social-cover"),profileRow,el("h2","",name.replace(/_/g," ")+(verified?" ✓":"")),el("p","","@"+handle));if(decode(bioHex))w.append(el("p","",decode(bioHex)));
 const toolbar=el("div","social-toolbar");toolbar.append(btn(followers+" takipçi",()=>{twitterPane="people";render();send(53,id)}),btn(following+" takip",()=>{twitterPane="people";render();send(54,id)}));if(!mine)toolbar.append(btn(follows?"Takibi bırak":"Takip et",()=>send(51,id,follows?0:1)));if(admin)toolbar.append(btn(verified?"Rozeti kaldır":"Rozet ver",()=>send(55,id,verified?0:1)));w.append(toolbar);
 $("social-profile-tweets").replaceChildren();
 render();
}
function peopleStart(){ $("social-people-list").replaceChildren(); }
function personRow(id,name,handle,verified){$("social-people-list").append(btn(name.replace(/_/g," ")+" · @"+handle+(verified?" ✓":""),()=>openSocialProfile(id)))}
function peopleEnd(){setBusy(false);if(!$("social-people-list").children.length)$("social-people-list").append(el("p","","Kullanıcı bulunamadı."));render()}
$("social-my").onclick=()=>openSocialProfile(0);
// A profile image is shared only after an explicit selection from the local gallery.
function safeAvatar(photo){return typeof photo==="string"&&photo.length>=32&&photo.length<=1800&&/^\/9j\/[A-Za-z0-9+/]*={0,2}$/.test(photo)?photo:""}
function paintAvatar(node,photo){const raw=safeAvatar(photo),image=raw?'url("data:image/jpeg;base64,'+raw+'")':"";if(node.style.backgroundImage!==image)node.style.backgroundImage=image;node.classList.toggle("has-profile-photo",!!raw)}
function qualityMode(){return "normal"}
function renderProfilePhoto(){paintAvatar($("settings-avatar"),ownPhoto);setText("profile-photo-select",ownPhoto?"Fotoğraf değiştir":"Fotoğraf ekle");setHidden("profile-photo-remove",!ownPhoto)}
function closeProfilePhoto(){setHidden("profile-photo-actions",true);setHidden("profile-photo-choices",true)}
function receiveProfilePhoto(photo){ownPhoto=safeAvatar(photo);closeProfilePhoto();render()}
$("settings-avatar").onclick=()=>{if(busy)return;setHidden("profile-photo-actions",!$("profile-photo-actions").hidden);setHidden("profile-photo-choices",true);renderProfilePhoto()};
$("profile-photo-cancel").onclick=closeProfilePhoto;
$("profile-photo-remove").onclick=()=>{if(ownPhoto&&send(59))closeProfilePhoto()};
$("profile-photo-select").onclick=()=>{
 const wrap=$("profile-photo-choices");wrap.replaceChildren();wrap.hidden=false;const photos=readPhotos();
 if(!photos.length){wrap.append(el("p","","Galeride fotoğraf yok. Önce fotoğraf çek."));return}
 for(const p of photos){
  const card=el("button","photo-card"),img=el("img");img.src=p.src;img.alt="Profil fotoğrafı olarak seç";card.append(img);
  card.onclick=()=>uploadProfilePhoto(p);wrap.append(card);
 }
};
function gallerySharePicker(w,choose){
 w.replaceChildren();w.hidden=false;
 const photos=readPhotos();if(!photos.length){w.append(el("p","","Galeride fotoğraf yok."));return}
 for(const p of photos){const button=el("button","photo-card"),img=el("img");img.src=p.src;img.alt="Fotoğraf seç";button.append(img);button.onclick=()=>choose(p);w.append(button)}
}
// 64 KiB base64 shared JPEGs, transported in 1024-character chunks (avatars remain separate).
const MEDIA_LIMIT=65536,MEDIA_CHUNK=1024;
function validSharedMedia(raw){return typeof raw==="string"&&raw.length>=32&&raw.length<=MEDIA_LIMIT&&raw.length%4===0&&/^\/9j\/[A-Za-z0-9+/]*={0,2}$/.test(raw)}
let mediaUpload=null,mediaRead=null,mediaReadTimer=0,mediaQueue=[],mediaCache=new Map();
function abortMediaUpload(message=""){if(!mediaUpload)return;clearTimeout(mediaUpload.timer);mediaUpload=null;if(bridge&&!closed)bridge.emit("savana:media",4,0,0,0,"");setBusy(false);if(message)notice(message);render()}
function sendSharedMedia(action,target,payload,hd){
 if(!bridge||busy||closed||!loaded||airplane||!powered||!validSharedMedia(hd))return false;
 if(mediaUpload)return false;
 keepHistory=action===60;setBusy(true);render();notice("Fotoğraf gönderiliyor…");
 mediaUpload={action,target,payload,hd,revision,offset:0,waiting:0,timer:0};
 mediaUpload.timer=setTimeout(()=>abortMediaUpload("Fotoğraf gönderilemedi. Tekrar dene."),7000);
 bridge.emit("savana:media",0,action,target,revision,"");return true;
}
function mediaAck(offset){
 const u=mediaUpload;if(!u)return;clearTimeout(u.timer);
 if(offset!==u.waiting||offset<0||offset>u.hd.length){abortMediaUpload("Fotoğraf gönderilemedi.");return}
 if(offset===u.hd.length){mediaUpload=null;setBusy(true);bridge.emit("savana:media",2,u.action,u.target,u.revision,u.payload);return}
 u.offset=offset;const part=u.hd.slice(offset,offset+MEDIA_CHUNK);u.waiting=offset+part.length;
 setBusy(true);u.timer=setTimeout(()=>abortMediaUpload("Fotoğraf aktarımı zaman aşımına uğradı."),7000);
 bridge.emit("savana:media",1,offset,0,0,part);
}
function bindSharedMedia(img,kind,id,hd){
 img.onclick=()=>{viewSharedPhoto(img.src);if(sharedPhotoViewer)sharedPhotoViewer.dataset.mediaKey=kind+":"+id;if(hd)queueSharedMedia(kind,id,img,true)};
 if(hd&&typeof IntersectionObserver==="function"){
  const observer=new IntersectionObserver(entries=>{if(entries.some(e=>e.isIntersecting)){observer.disconnect();queueSharedMedia(kind,id,img)}});observer.observe(img);
 }
}
function queueSharedMedia(kind,id,img,priority=false){
 const key=kind+":"+id,known=mediaCache.get(key);
 if(known){img.src=known;if(priority&&sharedPhotoViewer&&sharedPhotoViewer.dataset.mediaKey===key)sharedPhotoViewer.children[0].src=known;return}
 if(mediaRead?.key===key){mediaRead.nodes.push(img);mediaRead.priority||=priority;return}
 const existing=mediaQueue.find(x=>x.key===key);if(existing){existing.nodes.push(img);existing.priority||=priority;return}
 const entry={key,kind,id,nodes:[img],priority,raw:"",total:0};
 if(priority)mediaQueue.unshift(entry);else if(mediaQueue.length<12)mediaQueue.push(entry);pumpMedia();
}
function pumpMedia(){
 if(mediaRead||closed||!powered||airplane||!bridge||!mediaQueue.length)return;
 mediaRead=mediaQueue.shift();requestMediaPart();
}
function requestMediaPart(){
 const r=mediaRead;if(!r||closed)return;
 clearTimeout(mediaReadTimer);mediaReadTimer=setTimeout(finishMediaRead,5000);
 bridge.emit("savana:media",3,r.kind,r.id,r.raw.length,"");
}
function finishMediaRead(){clearTimeout(mediaReadTimer);mediaRead=null;if(!closed)setTimeout(pumpMedia,50)}
function mediaPiece(kind,id,offset,total,piece){
 const r=mediaRead;if(!r||r.kind!==kind||r.id!==id||offset!==r.raw.length)return;
 if(!Number.isInteger(total)||total<32||total>MEDIA_LIMIT||typeof piece!=="string"||!piece.length||piece.length>MEDIA_CHUNK||offset+piece.length>total||(r.total&&r.total!==total)){finishMediaRead();return}
 r.total=total;r.raw+=piece;clearTimeout(mediaReadTimer);
 if(r.raw.length===total){
  if(validSharedMedia(r.raw)){const src="data:image/jpeg;base64,"+r.raw;if(mediaCache.size>=20)mediaCache.delete(mediaCache.keys().next().value);mediaCache.set(r.key,src);r.nodes.forEach(n=>n.src=src);if(r.priority&&sharedPhotoViewer&&sharedPhotoViewer.dataset.mediaKey===r.key)sharedPhotoViewer.children[0].src=src;}
  finishMediaRead();return;
 }
 mediaReadTimer=setTimeout(requestMediaPart,40);
}
function thumbnailShare(p,done){
 if(busy||!p)return;const img=new Image(),key=photoKey();img.onload=()=>{
  if(closed||key!==photoKey())return;
  try{const canvas=document.createElement("canvas"),ctx=canvas.getContext("2d");let data="";
   for(const size of [96,80,64,48,32,24]){const scale=size/Math.max(img.width,img.height);canvas.width=Math.max(1,Math.round(img.width*scale));canvas.height=Math.max(1,Math.round(img.height*scale));ctx.drawImage(img,0,0,canvas.width,canvas.height);data=canvas.toDataURL("image/jpeg",.5).split(",")[1];if(safeAvatar(data))break}
   if(!safeAvatar(data))return notice("Fotoğraf paylaşım için küçültülemedi.");
   let hd="";const longest=Math.max(img.width,img.height);
   for(const [size,quality] of [[960,.82],[800,.79],[640,.76],[560,.71],[480,.68],[400,.62],[320,.60]]){
    const scale=Math.min(1,size/longest);canvas.width=Math.max(1,Math.round(img.width*scale));canvas.height=Math.max(1,Math.round(img.height*scale));ctx.drawImage(img,0,0,canvas.width,canvas.height);
    hd=canvas.toDataURL("image/jpeg",quality).split(",")[1];if(validSharedMedia(hd))break
   }
   if(!validSharedMedia(hd))return notice("Fotoğraf paylaşım sınırına sığmadı.");
   done(data,hd);
  }catch{notice("Fotoğraf işlenemedi.")}
 };img.onerror=()=>notice("Fotoğraf açılamadı.");img.src=p.src;
}
function uploadProfilePhoto(p){
 if(busy||!p)return;const key=photoKey(),img=new Image();
 img.onload=()=>{if(closed||view!=="settings"||key!==photoKey())return;
  try{const canvas=document.createElement("canvas"),ctx=canvas.getContext("2d"),side=Math.min(img.width,img.height);let data="";
   for(const size of [64,48,32,24]){canvas.width=size;canvas.height=size;ctx.drawImage(img,(img.width-side)/2,(img.height-side)/2,side,side,0,0,size,size);data=canvas.toDataURL("image/jpeg",.52).split(",")[1];if(safeAvatar(data))break}
   if(!safeAvatar(data))return notice("Fotoğraf küçültülemedi.");
   if(send(59,0,0,data))closeProfilePhoto();
  }catch{notice("Fotoğraf işlenemedi.")}
 };
 img.onerror=()=>notice("Fotoğraf açılamadı.");img.src=p.src;
}
let cameraWheelTimer=0,cameraMode=1,cameraActive=false,cameraRequest=null,cameraStartTimer=0,cameraDeadline=0,cameraStopTimer=0,cameraStream=null,cameraResult="";
function cameraScreen(){
 const api=bridge?.screen;
 return api&&typeof api.start==="function"&&typeof api.stop==="function"?api:null;
}
function stopCameraStream(){
 clearTimeout(cameraStopTimer);cameraStopTimer=0;
 const api=cameraStream;cameraStream=null;
 if(api)try{api.stop()}catch{}
}
function cancelCameraRequest(){
 clearTimeout(cameraStartTimer);cameraStartTimer=0;clearTimeout(cameraDeadline);cameraDeadline=0;
 cameraRequest=null;cameraResult="";stopCameraStream();
 $("phone").style.visibility="";$("camera-controls").style.visibility="";
}
function applyCamera(){
 if(cameraRequest||view!=="camera")return;
 $("camera-front").classList.toggle("active",cameraMode===1);$("camera-rear").classList.toggle("active",cameraMode===0);
 if(send(56,cameraMode,Number($("camera-angle").value)))cameraActive=true;
}
$("camera-rear").onclick=()=>{cameraMode=0;applyCamera()};$("camera-front").onclick=()=>{cameraMode=1;applyCamera()};$("camera-apply").onclick=applyCamera;
$("camera-controls").onwheel=e=>{if(view!=="camera"||cameraRequest||busy)return;e.preventDefault();const field=$("camera-angle");field.value=Math.max(-60,Math.min(60,Number(field.value)+(e.deltaY<0?(cameraMode===1?-8:8):(cameraMode===1?8:-8))));clearTimeout(cameraWheelTimer);cameraWheelTimer=setTimeout(()=>{if(view==="camera"&&!cameraRequest&&!busy)applyCamera()},100)};
$("camera-angle").onchange=applyCamera;
function requestCameraShot(manual=false){
 if(view!=="camera"||!cameraActive||busy||closed||cameraRequest)return notice("Önce bir kamera seç.");
 if(manual||!cameraScreen())return notice("Fotoğraf çekmek için desteklenen CEF istemcisi gerekli.");
 const req={manual,key:photoKey(),phase:"waiting"};cameraRequest=req;cameraResult="";
 if(!send(58,manual?0:1)){cancelCameraRequest();return;}
}
$("camera-shutter").onclick=()=>requestCameraShot(false);
$("camera-controls").onclick=e=>{if(e.button===0&&!e.target?.closest?.("[data-camera-move],#camera-key-mode"))requestCameraShot(false);};
$("camera-key-mode").onclick=e=>{e.stopPropagation();if(cameraActive&&!cameraRequest&&!busy)send(64,1)};
function cameraKeysChanged(enabled){setBusy(false);setText("camera-hint",enabled?"WASD: kadraj · Y: fare moduna dön":"WASD: kadraj · Sol tık: çek · Sağ tık: kamera · Tekerlek: yakınlaştır · ESC: çık");render()}
for(const button of document.querySelectorAll("[data-camera-move]"))button.onclick=e=>{e.stopPropagation();if(cameraActive&&!cameraRequest&&bridge&&!closed)bridge.emit("savana:cameramove",Number(button.dataset.cameraMove));};
$("camera-controls").oncontextmenu=e=>{e.preventDefault();if(view==="camera"&&!busy&&!cameraRequest){cameraMode=1-cameraMode;$("camera-angle").value=0;applyCamera()}};

$("camera-off").onclick=()=>{if(cameraRequest)return;if(send(57))cameraActive=false};
function saveLocalPhoto(data,key=photoKey()){
 if(key!==photoKey()||typeof data!=="string"||!data.startsWith("data:image/jpeg;base64,")||data.length>400000)throw Error("Photo invalid");
 const list=readPhotos();list.unshift({id:Date.now().toString(36)+"-"+Math.random().toString(36).slice(2,9),src:data,at:Date.now()});localStorage.setItem(key,JSON.stringify(list.slice(0,12)));
}
function cameraCapture(){
 const req=cameraRequest;
 // The game server confirms framing; an unsolicited event cannot start or hide anything.
 if(!req||req.phase!=="waiting"||view!=="camera"||closed||!powered||req.key!==photoKey())return;
 req.phase="framing";$("phone").style.visibility="hidden";$("camera-controls").style.visibility="hidden";setText("camera-feedback","");
 if(req.manual){cameraResult="manual";return;}
 cameraStartTimer=setTimeout(()=>{
  cameraStartTimer=0;
  if(cameraRequest!==req||closed||view!=="camera"||!powered||req.key!==photoKey())return;
  const api=cameraScreen();if(!api){cameraResult="unsupported";return;}
  req.phase="capturing";cameraStream=api;
  const ratio=(Number(window.innerWidth)||1280)/(Number(window.innerHeight)||720);
  const w=Math.max(160,Math.min(640,Math.round(640*Math.min(1,ratio))));
  const h=Math.max(90,Math.min(640,Math.round(w/ratio)));
  cameraDeadline=setTimeout(()=>{
   if(cameraRequest===req&&req.phase==="capturing"){req.phase="done";cameraResult="timeout";stopCameraStream();}
  },1800);
  try{
   const started=api.start(frame=>{
    if(cameraRequest!==req||req.phase!=="capturing"||closed||!powered||view!=="camera"||req.key!==photoKey())return;
    // Exactly one game frame. Stop after this native callback has returned.
    req.phase="done";clearTimeout(cameraDeadline);cameraDeadline=0;
    cameraStopTimer=setTimeout(stopCameraStream,0);
    try{
     const {width,height,data,format}=frame||{};
     if(format!=="RGBA"||!Number.isInteger(width)||!Number.isInteger(height)||width<1||height<1||width>640||height>640||!(data instanceof ArrayBuffer)||data.byteLength!==width*height*4)throw Error("Invalid frame");
     const canvas=document.createElement("canvas");canvas.width=width;canvas.height=height;
     const ctx=canvas.getContext("2d"),image=ctx.createImageData(width,height);
     image.data.set(new Uint8Array(data));ctx.putImageData(image,0,0);
     saveLocalPhoto(canvas.toDataURL("image/jpeg",0.7),req.key);cameraResult="saved";
    }catch{cameraResult="failed";}
   },w,h,1);
   if(started===false){req.phase="done";clearTimeout(cameraDeadline);cameraDeadline=0;cameraResult="unsupported";stopCameraStream();}
  }catch{req.phase="done";clearTimeout(cameraDeadline);cameraDeadline=0;cameraResult="failed";stopCameraStream();}
 },300);
}
function cameraRestore(){
 if(!cameraRequest)return;
 const result=cameraResult;
 cancelCameraRequest();cameraActive=true;setBusy(false);
 if(closed||!powered)return;
 if(result==="saved"){notice("Fotoğraf galerine kaydedildi.");}
 else if(result==="manual")notice("Fotoğraf çekmek için desteklenen CEF istemcisi gerekli.");
 else notice("Otomatik çekim tamamlanamadı. Tekrar dene.");
 render();
}
// CEF page teardown and ESC never leave a capture subscription behind.
if(typeof window.addEventListener==="function")window.addEventListener("pagehide",cancelCameraRequest);
const photoKey=()=>"savana-local-gallery-"+(number||profileName);
let photoPeriod="all",photoSelected=null,photoDelete=null,photoPane="library",photoGroup="";
function readPhotos(){try{
 const raw=JSON.parse(localStorage.getItem(photoKey())||"[]");
 if(!Array.isArray(raw))return [];
 return raw.map((p,i)=>typeof p==="string"?{id:"legacy-"+i,src:p,at:0}:p)
 .filter(p=>p&&typeof p.id==="string"&&typeof p.src==="string"&&p.src.startsWith("data:image/jpeg;base64,")&&p.src.length<=400000)
 .map(p=>({id:p.id,src:p.src,at:Number.isFinite(p.at)&&p.at>0?p.at:0,...(p.favorite?{favorite:true}:{})})).slice(0,12);
 }catch{return []}}
function photoDate(p,period){
 if(!p.at)return "Tarihi bilinmeyen fotoğraflar";
 const options=period==="year"?{year:"numeric"}:period==="month"?{month:"long",year:"numeric"}:{day:"numeric",month:"long",year:"numeric"};
 return new Intl.DateTimeFormat("tr-TR",options).format(p.at);
}
function closePhotoDetail(){photoSelected=null;$("photo-detail").hidden=true;$("photo-grid").hidden=false;$("photo-context").hidden=true;photoDelete=null;}
function showPhoto(p){photoSelected=p.id;$("photo-detail-image").src=p.src;setText("photo-detail-date",photoDate(p,"day"));setText("photo-favorite",p.favorite?"♥":"♡");$("photo-detail").hidden=false;$("photo-grid").hidden=true;}
function requestPhotoDelete(id){photoDelete=id;$("photo-context").hidden=false;}
function renderPhotos(){
 const w=$("photo-grid"),albums=$("photo-albums");w.replaceChildren();albums.replaceChildren();
 const list=readPhotos(),q=String($("photo-search").value||"").toLocaleLowerCase("tr-TR");
 for(const period of ["all","day","month","year"])$("photo-"+period).classList.toggle("active",photoPeriod===period);
 for(const pane of ["library","faves","albums","search"])$("photo-nav-"+pane).classList.toggle("active",photoPane===pane);
 setHidden("photo-search",photoPane!=="search");setHidden("photo-albums",photoPane!=="albums"||!!photoGroup);
 w.hidden=!!photoSelected||(photoPane==="albums"&&!photoGroup);
 let shown=list;
 if(photoPane==="faves")shown=list.filter(p=>p.favorite);
 if(photoPane==="search"&&q)shown=list.filter(p=>[photoDate(p,"day"),photoDate(p,"month"),photoDate(p,"year"),p.favorite?"favoriler":""].join(" ").toLocaleLowerCase("tr-TR").includes(q));
 const tile=p=>{const card=el("button","photo-card"),img=el("img");card.type="button";img.alt="Oyun fotoğrafı";img.src=p.src;card.append(img);card.onclick=()=>showPhoto(p);card.oncontextmenu=e=>{e.preventDefault();requestPhotoDelete(p.id)};return card};
 if(photoPane==="albums"&&!photoGroup){
  const groups=new Map();for(const p of list){const name=photoDate(p,"month");if(!groups.has(name))groups.set(name,[]);groups.get(name).push(p)}
  const faves=list.filter(p=>p.favorite);if(faves.length)groups.set("Favoriler",faves);
  for(const [name,items] of groups){const card=tile(items[0]);card.className="photo-album";card.append(el("span","",name+" · "+items.length));card.onclick=()=>{photoGroup=name;renderPhotos()};albums.append(card)}
  if(!groups.size)albums.append(el("p","photo-empty","Henüz albüm yok."));return
 }
 if(photoGroup)shown=shown.filter(p=>photoGroup==="Favoriler"?p.favorite:[photoDate(p,"day"),photoDate(p,"month"),photoDate(p,"year")].includes(photoGroup));
 if(!shown.length){w.append(el("p","photo-empty","Fotoğraf bulunamadı."));return}
 if(photoPane==="library"&&photoPeriod!=="all"&&!photoGroup){
  const groups=new Map();for(const p of shown){const name=photoDate(p,photoPeriod);if(!groups.has(name))groups.set(name,[]);groups.get(name).push(p)}
  for(const [name,items] of groups){const card=tile(items[0]);card.className="photo-timeline";card.append(el("span","",name+" · "+items.length));card.onclick=()=>{photoGroup=name;renderPhotos()};w.append(card)}return
 }
 if(photoGroup){const back=btn("‹ "+photoGroup,()=>{photoGroup="";renderPhotos()});back.className="photo-group";w.append(back)}
 for(const p of shown)w.append(tile(p));
}
for(const period of ["all","day","month","year"])$("photo-"+period).onclick=()=>{photoPane="library";photoPeriod=period;photoGroup="";closePhotoDetail();renderPhotos()};
for(const pane of ["library","faves","albums","search"])$("photo-nav-"+pane).onclick=()=>{photoPane=pane;photoGroup="";closePhotoDetail();renderPhotos()};
$("photo-search").oninput=renderPhotos;
$("photo-favorite").onclick=()=>{if(!photoSelected)return;try{const list=readPhotos(),p=list.find(p=>p.id===photoSelected);if(!p)return;p.favorite=!p.favorite;localStorage.setItem(photoKey(),JSON.stringify(list));setText("photo-favorite",p.favorite?"♥":"♡")}catch{notice("Favori kaydedilemedi.")}};
$("photo-detail-back").onclick=()=>{closePhotoDetail();renderPhotos()};
$("photo-detail-delete").onclick=()=>{if(photoSelected)requestPhotoDelete(photoSelected)};
$("photo-delete-cancel").onclick=()=>{$("photo-context").hidden=true;photoDelete=null;};
$("photo-delete-confirm").onclick=()=>{if(!photoDelete)return;try{const list=readPhotos().filter(p=>p.id!==photoDelete);localStorage.setItem(photoKey(),JSON.stringify(list));closePhotoDetail();renderPhotos();}catch{notice("Fotoğraf silinemedi.")}};
function handshake(){if(loaded||closed)return;const b=window.cef;if(!b||typeof b.on!=="function"||typeof b.emit!=="function")return;if(!bridge){bridge=b;b.on("savana:phone",state);b.on("savana:mediaack",mediaAck);b.on("savana:mediapiece",mediaPiece);b.on("savana:profilephoto",receiveProfilePhoto);b.on("savana:socialmention",muted=>{if(!muted&&powered)notice("Twitter’da etiketlendin.")});b.on("savana:cameraready",()=>{if(view==="camera"&&!closed){cameraActive=true;setBusy(false);render();$("camera-controls").focus?.({preventScroll:true})}});b.on("savana:camerakeys",cameraKeysChanged);b.on("savana:cameracapture",cameraCapture);b.on("savana:camerarestore",cameraRestore);b.on("savana:socialprofile",profileReceived);b.on("savana:socialpeoplestart",peopleStart);b.on("savana:socialperson",personRow);b.on("savana:socialpeopleend",peopleEnd);b.on("savana:socialstart",socialStart);b.on("savana:socialtweet",socialTweet);b.on("savana:socialcomment",socialComment);b.on("savana:socialend",socialEnd);b.on("savana:socialack",socialAck);b.on("savana:socialpulse",socialPulse);b.on("savana:billsstart",billsStart);b.on("savana:billrow",billRow);b.on("savana:billsend",billsEnd);b.on("savana:myvehicles",myVehicles);b.on("savana:salestart",saleStart);b.on("savana:salerow",saleRow);b.on("savana:saleend",saleEnd);b.on("savana:propertygps",gpsUpdate);b.on("savana:taxi",taxiUpdate);b.on("savana:taximap",taxiMapUpdate);b.on("savana:taxisearchstart",taxiSearchStart);b.on("savana:taxiresult",taxiSearchRow);b.on("savana:taxisearchend",taxiSearchEnd);b.on("savana:call",callUpdate);b.on("savana:callhistory",callHistory);b.on("savana:callrow",callRow);b.on("savana:phlist",startList);b.on("savana:phcontact",contact);b.on("savana:phmessage",message);b.on("savana:phbank",bankRow);b.on("savana:phlistend",endList);b.on("savana:phalert",alert);b.on("savana:notice",m=>{if(cameraRequest?.phase==="waiting")cancelCameraRequest();notice(m);setBusy(false);render()});b.on("savana:phoneclosing",v=>{if(v)close()});b.on("cef:escape_menu",v=>{if(v){if(view==="camera"){cancelCameraRequest();setBusy(false);home()}else close()}})}b.emit("savana:ready",1)}
for(const name of ["home","transfer","history","bills"]){$("bank-view-"+name).addEventListener("change",()=>{if(view!=="bank")return;const stage=document.querySelector("#bank .bank-stage");if(stage)stage.scrollTop=0;if(name==="bills")send(25);else send(7)})}
try{localStorage.setItem("savana-ui-quality","normal")}catch{}
document.documentElement?.setAttribute("data-ui-quality","normal");
render();clockTimer=setInterval(clock,1000);retry=setInterval(handshake,1000);handshake();
