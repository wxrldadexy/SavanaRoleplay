const assert=require("node:assert/strict"),vm=require("node:vm"),fs=require("node:fs");
const nodes=new Map(),handlers={},sent=[],keys={};
function element(){
 let hidden=false,textContent="";
 return {hiddenWrites:0,textWrites:0,get hidden(){return hidden},set hidden(v){this.hiddenWrites++;hidden=!!v},get textContent(){return textContent},set textContent(v){this.textWrites++;textContent=String(v)},value:"",style:{},children:[],classList:{toggle(){}},addEventListener(n,f){this["on"+n]=f},setAttribute(k,v){this[k]=v},
  clientHeight:100,scrollTop:0,get scrollHeight(){return this.children.length*20},
  append(...x){this.children.push(...x)},prepend(...x){this.children.unshift(...x)},
  replacements:0,replaceChildren(...x){this.replacements++;this.children=x}}
}
let encodes=0,decodes=0;
class TestEncoder extends TextEncoder{encode(s){encodes++;return super.encode(s)}}
class TestDecoder extends TextDecoder{decode(bytes){decodes++;return super.decode(bytes)}}
function get(id){if(!nodes.has(id))nodes.set(id,element());return nodes.get(id)}
const apps=["contacts","messages","bank","settings","calls","taxi","ads","gps","bills","vehicles","sales","twitter","camera","photos"].map(app=>({...element(),dataset:{app}}));
let queries=0;const document={getElementById:get,createElement:tag=>{const n=element();if(tag==="canvas"){n.getContext=()=>({createImageData:(w,h)=>({data:new Uint8ClampedArray(w*h*4)}),putImageData(){}});n.toDataURL=()=>"data:image/jpeg;base64,VEVTVA==";}return n;},querySelector:s=>get("bank-stage"),querySelectorAll:s=>{queries++;return s==="[data-app]"?apps:[]},addEventListener:(name,fn)=>keys[name]=fn};
const timers=new Map();let timerId=0;
const galleryStore=new Map(),localStorage={getItem:key=>galleryStore.get(key)||null,setItem:(key,value)=>galleryStore.set(key,value)};
let screenStart=0,screenStop=0,screenCallback;
const screen={start(cb,w,h,fps){screenStart++;screenCallback=cb;assert.ok(w<=640&&h<=640);assert.equal(fps,1);return true},stop(){screenStop++;}};
const cef={on:(n,f)=>handlers[n]=f,emit:(...a)=>sent.push(a),screen};
const phoneContext=vm.createContext({document,window:{cef,innerWidth:1920,innerHeight:1080},localStorage,ArrayBuffer,TextEncoder:TestEncoder,TextDecoder:TestDecoder,setInterval:()=>1,clearInterval(){},setTimeout:(fn,ms)=>{const id=++timerId;timers.set(id,{fn,ms});return id},clearTimeout(id){timers.delete(id)}});
vm.runInContext(fs.readFileSync("cef/savana/phone.js","utf8"),phoneContext);
const state=(n,p=1)=>handlers["savana:phone"](n,0,p,0,0,500,0,1);
const event=(name,...args)=>handlers["savana:"+name](...args);
const submit=id=>get(id).onsubmit({preventDefault(){}});
state(0);apps[1].onclick();assert.match(get("notice").textContent,/hat/);
state(1729364);assert.equal(get("home-number").textContent,"1729364");assert.equal(get("home-line").hidden,false);
const stableIds=["home","app","off","title","carrier","line-state","home-number","home-line","number","balance","badge","older"];
const writes=()=>stableIds.map(id=>[get(id).textWrites,get(id).hiddenWrites]);
const oldWrites=writes();state(1729364);assert.deepEqual(writes(),oldWrites);
apps[0].onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",1,0,0,1,""]);
event("phlist",1,0,0,1);event("phcontact",5000002,"c38761c49f72c4b1");event("phlistend",1,0);assert.equal(get("contact-list").children.length,1);
get("contact-number").value="2847391";get("contact-name").value="Çağrı";submit("contact-form");assert.equal(encodes,1);assert.equal(sent.at(-1)[2],2847391);assert.equal(sent.at(-1)[5],"c38761c49f72c4b1");
state(5000001);get("home-button").onclick();apps[1].onclick();event("phlist",2,0,0,0);event("phlistend",2,0);
get("message-number").value="ÇAĞRI";get("message-number").oninput();assert.equal(get("message-matches").children.length,1);submit("new-thread");assert.equal(sent.at(-1)[2],5000002);event("phlist",3,5000002,0,0);event("phlistend",3,0);get("message-body").value="Taslak";
event("phalert",1,0,500,0,5000002);
const live=[...timers].find(([id,t])=>t.ms===450);assert.ok(live);timers.delete(live[0]);live[1].fn();
assert.deepEqual(sent.at(-1),["savana:phoneaction",3,5000002,0,1,""]);
event("phlist",3,5000002,0,1);event("phmessage",3,12,5000002,0,12345,0,"6d657268616261");event("phlistend",3,0);
assert.equal(get("message-list").children[0].textContent,"merhaba");assert.equal(get("message-body").value,"Taslak");
get("message-body").value="İyi günler";submit("message-form");assert.equal(encodes,2);assert.equal(sent.at(-1)[5],Buffer.from("İyi günler").toString("hex"));
state(5000001);get("home-button").onclick();apps[1].onclick();event("phlist",1,0,0,2);event("phcontact",5000002,"c38761c49f72c4b1");event("phcontact",5000003,"c38761c49f72c4b1");event("phlistend",1,0);event("phlist",2,0,0,0);event("phlistend",2,0);get("message-number").value="Çağrı";let count=sent.length;submit("new-thread");assert.equal(sent.length,count);assert.equal(get("message-matches").children.length,2);get("message-number").value="5000003";submit("new-thread");assert.equal(sent.at(-1)[2],5000003);state(5000001);get("home-button").onclick();apps[2].onclick();event("phlist",7,0,0,0);event("phlistend",7,0);
event("phalert",0,1,550,0,0);event("phalert",0,1,600,0,0);
const bankLive=[...timers].filter(([id,t])=>t.ms===450);assert.equal(bankLive.length,1);timers.delete(bankLive[0][0]);bankLive[0][1].fn();
assert.deepEqual(sent.at(-1),["savana:phoneaction",7,0,0,1,""]);event("phlist",7,0,0,1);event("phbank",100,600,12345);event("phlistend",7,0);assert.equal(get("bank-list").children.length,1);
state(5000001);
get("transfer-number").value="5000002";get("amount").value="501";let before=sent.length;submit("transfer-form");assert.equal(sent.length,before);
get("amount").value="100";submit("transfer-form");assert.deepEqual(sent.at(-1),["savana:phoneaction",8,5000002,100,1,""]);
state(5000001);get("home-button").onclick();apps[4].onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",11,0,0,1,""]);event("callhistory",0);event("callrow",5000002,1,1,12345,12);event("callhistory",1);assert.equal(get("call-history").children.length,1);get("dial-number").value="5000002";submit("dial-form");assert.equal(sent.at(-1)[1],12);event("notice","Araniyor");event("call",3,5000002,65,"c38761c49f72c4b1");assert.equal(get("call-peer").textContent,"Çağrı");assert.equal(get("call-countdown").textContent,"01:05");assert.equal(get("call-accept").hidden,true);const queryCount=queries;event("call",3,5000002,66,"c38761c49f72c4b1");assert.equal(queries,queryCount);assert.equal(get("call-countdown").textContent,"01:06");keys.keydown({key:"n",target:{tagName:"BODY"},preventDefault(){}});assert.equal(sent.at(-1)[1],14);event("notice","Bitti");event("call",0,0,0);
// A phone app may be busy with a list request; incoming controls must still work.
event("call",2,5000002,30,"c38761c49f72c4b1");assert.equal(get("call-status").hidden,false);assert.equal(get("call-caption").textContent,"Gelen arama");assert.equal(get("call-number").textContent,"5000002");assert.equal(get("call-accept").hidden,false);
get("call-accept").onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",13,5000002,0,1,""]);
keys.keydown({key:"y",target:{tagName:"BODY"},preventDefault(){}});assert.equal(sent.at(-1)[1],13);
let keyCount=sent.length;keys.keydown({key:"n",target:{tagName:"INPUT"},preventDefault(){}});assert.equal(sent.length,keyCount);
get("call-reject").onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",14,5000002,0,1,""]);event("call",0,0,0);assert.equal(get("call-status").hidden,true);assert.equal(get("call-status").hidden,true);
// Initial page, older pages and overlapping live responses use one ID index per peer.
const list=get("message-list"),alice=5000002,bob=5000003;
function openPeer(n){
 get("home-button").onclick();apps[1].onclick();
 event("phlist",2,0,0,0);event("phlistend",2,0);
 get("message-number").value=String(n);submit("new-thread");
 assert.deepEqual(sent.at(-1),["savana:phoneaction",3,n,0,1,""])
}
function row(id,n=alice,text=String(id)){
 event("phmessage",3,id,n,0,12345,0,Buffer.from(text).toString("hex"))
}
function page(last,before=0){
 event("phlist",3,alice,before,50);
 for(let id=last;id>last-50;id--)row(id);
 event("phlistend",3,0)
}
function runLive(){
 event("phalert",1,0,500,0,alice);event("phalert",2,0,500,0,alice);
 const live=[...timers].filter(([,t])=>t.ms===450);
 assert.equal(live.length,1);timers.delete(live[0][0]);live[0][1].fn();
 assert.deepEqual(sent.at(-1),["savana:phoneaction",3,alice,0,1,""])
}
openPeer(alice);page(100);
assert.equal(list.children.length,50);assert.equal(list.children[0].textContent,"51");
const firstBubble=list.children[0];list.scrollTop=40;
get("older").onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",3,alice,51,1,""]);
page(50,51);assert.equal(list.children.length,100);assert.equal(list.children[50],firstBubble);
assert.equal(list.scrollTop,1040);assert.equal(get("older").hidden,false);
get("message-body").value="Kaybolmayan taslak";
const oldDecodes=decodes,oldReplacements=list.replacements;
runLive();page(100);
assert.equal(decodes,oldDecodes);assert.equal(list.replacements,oldReplacements);
assert.equal(list.children.length,100);assert.equal(list.scrollTop,1040);
runLive();page(101);
assert.equal(decodes,oldDecodes+1);assert.equal(list.replacements,oldReplacements);
assert.equal(list.children.length,101);assert.equal(list.children[50],firstBubble);
assert.equal(list.children.at(-1).textContent,"101");assert.equal(get("message-body").value,"Kaybolmayan taslak");
submit("message-form");state(5000001);page(102);
assert.equal(list.children.length,102);assert.equal(list.children[50],firstBubble);
get("older").onclick();assert.equal(sent.at(-1)[3],1);
event("phlist",3,alice,1,0);event("phlistend",3,0);assert.equal(get("older").hidden,true);
runLive();page(103);assert.equal(get("older").hidden,true);assert.equal(list.children.length,103);
// A retry must include even rows staged before a missing list end.
runLive();event("phlist",3,alice,0,1);row(104);
const timeout=[...timers].find(([,t])=>t.ms===10000);
assert.ok(timeout);timers.delete(timeout[0]);timeout[1].fn();
runLive();page(104);assert.equal(list.children.length,104);assert.equal(list.children.at(-1).textContent,"104");
// A full refresh resets the IDs. A stale peer response must not erase the current thread.
get("refresh").onclick();event("phlist",3,alice,0,2);row(103,alice,"Yenilendi");row(103);event("phlistend",3,0);
assert.equal(list.children.length,1);assert.equal(list.children[0].textContent,"Yenilendi");
openPeer(bob);assert.equal(list.children.length,0);
event("phlist",3,bob,0,2);row(103,alice,"Eski konuşma");row(103,bob,"Şimdi Burak");event("phlistend",3,0);
event("phlist",3,alice,0,1);row(104);event("phlistend",3,0);
assert.equal(list.children.length,1);assert.equal(list.children[0].textContent,"Şimdi Burak");
console.log("PASS: single UTF-8 encoding, duplicate suppression, live drafts, history, pagination and peer isolation.");
// The stored game region is appended to the message event, independently of the GPS action.
state(5000001);openPeer(alice);event("phlist",3,alice,0,1);event("phmessage",3,999,alice,0,12345,0,"4b6f6e756d","",1,0,"Idlewood");event("phlistend",3,0);
const loc=list.children[0];assert.ok(loc.children.some(c=>c.textContent==="Idlewood"));const gps=loc.children.find(c=>c.textContent==="Haritada göster");assert.ok(gps);gps.onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",63,999,0,1,""]);
console.log("PASS: shared location displays its stored region and preserves GPS action.");
event("notice","Paylasilan konum isaretlendi.");
// Taxi dispatch only acts once while awaiting its authoritative state.
get("home-button").onclick();apps[5].onclick();
assert.deepEqual(sent.at(-1),["savana:phoneaction",15,0,0,1,""]);
event("taxi",0,"",0);assert.equal(get("taxi-request").hidden,false);
get("taxi-map").getBoundingClientRect=()=>({left:0,top:0,width:100,height:100});get("taxi-map").oncontextmenu({clientX:60,clientY:70,preventDefault(){}});get("taxi-map").oncontextmenu({clientX:60,clientY:70,preventDefault(){}});assert.equal(get("taxi-map-dest").hidden,true);get("taxi-map").oncontextmenu({clientX:60,clientY:70,preventDefault(){}});get("taxi-request").onclick();const taxiSent=sent.length;
assert.deepEqual(sent.at(-1),["savana:phoneaction",16,600,-1200,1,""]);
get("taxi-request").onclick();assert.equal(sent.length,taxiSent);
event("taxi",1,"",0);assert.equal(get("taxi-request").hidden,true);
event("taxi",2,"Kayra Test",0);assert.equal(get("taxi-driver").textContent,"Kayra Test");
event("taxi",3,"Kayra Test",25);assert.match(get("taxi-fare").textContent,/25/);
get("taxi-cancel").onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",17,0,0,1,""]);
event("taxi",0,"",0);assert.equal(get("taxi-cancel").hidden,true);
console.log("PASS: taxi request deduplication, dispatch states, fare and cancellation.");
// GPS works directly on the powered handset, even without an active SIM.
state(0);get("home-button").onclick();apps[7].onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",24,0,0,1,""]);
event("propertygps",0,0,"","",0);const gpsBefore=sent.length;
get("gps-number").value="10000";submit("gps-form");assert.equal(sent.length,gpsBefore);
get("gps-number").value="2344";submit("gps-form");assert.deepEqual(sent.at(-1),["savana:phoneaction",21,2344,0,1,""]);
event("propertygps",2344,1,"Idlewood","Devlet Marketi",0);
const result=get("gps-result").children[0];assert.equal(result.children[0].textContent,"Idlewood #2344");
result.children[1].onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",22,2344,0,1,""]);
event("propertygps",2344,1,"Idlewood","Devlet Marketi",2344);assert.equal(get("gps-active").hidden,false);
get("gps-stop").onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",23,0,0,1,""]);
event("propertygps",0,0,"","",0);assert.equal(get("gps-active").hidden,true);
get("gps-number").value="9999";submit("gps-form");event("propertygps",9999,0,"","",0);assert.match(get("gps-result").children[0].textContent,/bulunamadı/);
console.log("PASS: phone-only GPS search, bounds, server result, selection and cancellation.");
state(5000001);get("home-button").onclick();apps[2].onclick();event("phlist",7,0,0,0);event("phlistend",7,0);get("bank-view-home").checked=false;get("bank-view-bills").checked=true;get("bank-view-bills").onchange();assert.deepEqual(sent.at(-1),["savana:phoneaction",25,0,0,1,""]);assert.equal(get("title").textContent,"Savana Bank");
event("billsstart",1);event("billrow",10,4,22,123456,400,0,0,"Trafik ihlali","Test Memur");event("billsend",1);
const bill=get("bills-list").children[0];assert.match(bill.children[0].textContent,/Trafik/);assert.match(bill.children[1].textContent,/Test Memur/);bill.children[2].onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",26,10,0,1,""]);event("billsstart",1);event("billrow",10,4,22,123456,400,0,123457,"Trafik ihlali","Test Memur");event("billsend",1);assert.equal(get("bill-total").textContent,"$0");get("bank-view-bills").checked=false;get("bank-view-home").checked=true;get("bank-view-home").onchange();assert.equal(sent.at(-1)[1],7);event("phlist",7,0,0,0);event("phlistend",7,0);
get("home-button").onclick();apps[9].onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",27,0,0,1,""]);event("myvehicles",JSON.stringify([{id:5,name:"Sultan",plate:12345,fuel:90,km:15,parked:0,blocked:0,tax:0}]));
const own=get("my-vehicle-list").children[0];assert.equal(own.children.length,2);
get("home-button").onclick();apps[10].onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",33,0,0,1,""]);event("salestart",1);event("salerow",5,"Sultan",12345,9000,15,100,0,0,"Test_Satici",0,5000002);event("saleend",1);
const listing=get("sale-list").children[0];assert.match(listing.children[0].textContent,/SVN12345/);assert.match(listing.children[0].children[0].textContent,/Test Satici/);listing.children[2].onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",12,5000002,0,1,""]);
console.log("PASS: police fine rows and payment, classifieds contact without transfer.");
// The new dialer retains original contact CRUD, with persistent favorites and real filters.
state(5000001);get("home-button").onclick();apps[4].onclick();
event("phlist",1,0,0,2);event("phcontact",5000002,"c38761c49f72c4b1",1);event("phcontact",5000003,"44656e697a",0);event("phlistend",1,0);
event("callhistory",0);event("callrow",5000002,0,2,12345,0);event("callrow",5000003,1,2,12346,0);event("callhistory",1);
assert.equal(get("favorite-list").children.length,1);get("favorite-list").children[0].children[3].onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",42,5000002,0,1,""]);
event("phlist",1,0,0,2);event("phcontact",5000002,"c38761c49f72c4b1",0);event("phcontact",5000003,"44656e697a",1);event("phlistend",1,0);
get("call-contact-search").value="deniz";get("call-contact-search").oninput();assert.equal(get("call-contact-list").children[0].children[0].textContent,"Deniz");get("call-filter-missed").onclick();assert.equal(get("call-history").children.length,1);assert.equal(get("call-history").children[0].children[0].textContent,"Çağrı");get("call-filter-all").onclick();assert.equal(get("call-history").children.length,2);
get("home-button").onclick();apps[3].onclick();state(5000001);get("airplane").onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",9,5,1,1,""]);event("phone",5000001,0,1,0,0,500,0,1,1,2,"Test Oyuncu");get("home-button").onclick();count=sent.length;apps[1].onclick();assert.equal(sent.length,count);assert.match(get("notice").textContent,/Uçak modu/);apps[3].onclick();event("phone",5000001,0,1,0,0,500,0,1,1,2,"Test Oyuncu");get("airplane").onclick();event("phone",5000001,0,1,0,0,500,0,1,0,2,"Test Oyuncu");
get("profile-photo-actions").hidden=true;get("settings-avatar").onclick();assert.equal(get("profile-photo-actions").hidden,false);assert.equal(get("profile-photo-remove").hidden,true);get("profile-photo-cancel").onclick();assert.equal(get("profile-photo-actions").hidden,true);state(5000001);event("profilephoto","/9j/"+ "A".repeat(36));assert.match(get("settings-avatar").style.backgroundImage,/data:image/);get("settings-avatar").onclick();assert.equal(get("profile-photo-remove").hidden,false);get("profile-photo-remove").onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",59,0,0,1,""]);state(5000001);event("profilephoto","");assert.equal(get("settings-avatar").style.backgroundImage,"");assert.equal(galleryStore.get("savana-ui-quality"),"normal");assert.equal(get("theme").textContent,"Açık");event("phone",5000001,0,1,1,0,500,0,1);assert.equal(get("theme").textContent,"Kapalı");get("wall-2").onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",9,4,2,1,""]);state(5000001);
get("home-button").onclick();apps[11].onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",43,0,0,1,""]);event("socialstart",0,0,1,0);event("socialtweet",1,"Deniz_Kaya",Buffer.from("İyi roller!").toString("hex"),0,12345,3,0,1,0,1);event("socialend",0,0,1);
get("social-mentions-tab").onclick();assert.equal(get("twitter-feed-list").children[0].textContent,"Yüklenen tweetlerde bahseden yok.");
event("socialstart",0,0,1,0);event("socialtweet",2,"Deniz_Kaya",Buffer.from("@SavanaMobil #rol").toString("hex"),0,12345,0,0,0,0,1);event("socialend",0,0,1);assert.equal(get("twitter-feed-list").children[0].className,"twitter-tweet");get("social-trends-tab").onclick();assert.equal(get("social-trends").hidden,false);assert.equal(get("social-trends").children[1].textContent,"#rol · 1");get("social-feed-tab").onclick();event("socialstart",0,0,1,0);event("socialtweet",1,"Deniz_Kaya",Buffer.from("İyi roller!").toString("hex"),0,12345,3,0,1,0,1);event("socialend",0,0,1);
let tweet=get("twitter-feed-list").children[0];assert.equal(tweet.children[1].textContent,"İyi roller!");tweet.children[2].children[0].onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",46,1,1,1,""]);event("socialstart",0,0,1,0);event("socialtweet",1,"Deniz_Kaya","74657374",0,12345,4,1,1,0,1);event("socialend",0,0,1);
tweet=get("twitter-feed-list").children[0];tweet.children[2].children[1].onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",44,1,0,1,""]);event("socialstart",1,0,1,0);event("socialtweet",1,"Deniz_Kaya","74657374",0,12345,4,1,1,0,1);event("socialcomment",2,"Test","79616e6974",12346,1,2);event("socialend",1,0,1);
assert.equal(get("twitter-comment-list").children.length,1);get("twitter-reply").value="Güzel";get("twitter-reply-send").onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",47,1,0,1,Buffer.from("Güzel").toString("hex")]);event("socialack",47,1);assert.equal(get("twitter-reply").value,"");event("socialstart",1,0,1,0);event("socialtweet",1,"Deniz_Kaya","74657374",0,12345,4,1,2,0,1);event("socialend",1,0,0);
get("back").onclick();event("socialstart",0,0,0,0);event("socialend",0,0,0);get("twitter-compose-open").onclick();assert.equal(typeof get("twitter-media-gif").onclick,"undefined");get("twitter-post-content").value="ş".repeat(281);count=sent.length;get("twitter-post-send").onclick();assert.equal(sent.length,count);get("twitter-post-content").value="Merhaba 🌇";get("twitter-post-send").onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",45,0,0,1,Buffer.from("Merhaba 🌇").toString("hex")]);event("socialack",45,4);event("socialstart",0,0,1,0);event("socialtweet",4,"Test_Oyuncu","74657374",4,12345,0,0,0,1,0);event("socialend",0,0,1);assert.equal(get("twitter-post-content").value,"");assert.equal(get("twitter-feed-list").children.length,1);
console.log("PASS: persistent favorites protocol, contact search, missed calls, airplane/profile/wallpaper, Twitter Unicode, media, likes, replies and acknowledgements.");
// Independent Twitter identity and follow protocol.
get("social-my").onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",49,0,0,1,""]);event("socialprofile",7,"Test_Oyuncu","TestOyuncu","",2,0,1,3,0,1,0);event("socialstart",0,0,0,0);event("socialend",0,0,0);assert.equal(get("twitter-profile").hidden,false);assert.equal(get("social-profile-info").children[2].textContent,"Test Oyuncu");assert.equal(get("social-profile-info").children[1].children[1]["aria-label"],"Profili düzenle");const phoneHTML=fs.readFileSync("cef/savana/phone.html","utf8");assert.ok(!phoneHTML.includes('id="social-handle-input"')&&!phoneHTML.includes('id="social-bio-input"')&&!phoneHTML.includes('id="social-find"'));event("socialpulse",99,1);assert.doesNotMatch(get("notice").textContent,/yeni tweet/);event("socialmention",0);assert.match(get("notice").textContent,/etiketlendin/);console.log("PASS: character-derived handle and profile display; no username, biography or profile search controls.");

// Explicit user shutter, single validated frame, local-only storage and teardown.
const runTimer=ms=>{const e=[...timers].find(([,t])=>t.ms===ms);assert.ok(e,"Expected timer "+ms);timers.delete(e[0]);e[1].fn();};
state(5000001);get("home-button").onclick();apps[12].onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",56,1,0,1,""]);event("notice","Kadraj");
keys.keydown({key:"w",preventDefault(){}});assert.deepEqual(sent.at(-1),["savana:cameramove",1]);
event("cameracapture",4);assert.equal(screenStart,0);assert.notEqual(get("phone").style.visibility,"hidden");
get("camera-controls").oncontextmenu({preventDefault(){}});assert.deepEqual(sent.at(-1),["savana:phoneaction",56,0,0,1,""]);event("notice","Kadraj");get("camera-controls").onwheel({preventDefault(){},deltaY:-1});runTimer(100);assert.equal(sent.at(-1)[3],8);event("notice","Kadraj");
get("camera-controls").onclick({button:0});assert.deepEqual(sent.at(-1),["savana:phoneaction",58,1,0,1,""]);event("cameracapture",4);event("cameracapture",4);assert.equal(get("phone").style.visibility,"hidden");runTimer(300);assert.equal(screenStart,1);
const frame={format:"RGBA",width:2,height:2,data:new ArrayBuffer(16)};
const sentBeforeFrame=sent.length;screenCallback(frame);screenCallback(frame);runTimer(0);assert.equal(screenStop,1);assert.equal(sent.length,sentBeforeFrame);
event("camerarestore",1);assert.equal(get("phone").style.visibility,"");assert.equal(get("camera-controls").hidden,false);get("home-button").onclick();event("notice","Kamera kapatildi");apps[13].onclick();assert.equal(get("photo-grid").children.length,1);
assert.equal(JSON.parse(galleryStore.get("savana-local-gallery-5000001")).length,1);
for(const period of ["day","month","year"]){get("photo-"+period).onclick();assert.equal(get("photo-grid").children.length,1);assert.ok(get("photo-grid").children[0].children[1].textContent);}
get("photo-all").onclick();get("photo-grid").children[0].oncontextmenu({preventDefault(){}});assert.equal(get("photo-context").hidden,false);get("photo-delete-cancel").onclick();
const key="savana-local-gallery-5000001",first=JSON.parse(galleryStore.get(key))[0];
galleryStore.set(key,JSON.stringify([first,{id:"test-delete",at:first.at,src:first.src}]));
get("photo-all").onclick();get("photo-grid").children[1].oncontextmenu({preventDefault(){}});get("photo-delete-confirm").onclick();
assert.deepEqual(JSON.parse(galleryStore.get(key)),[first]);
console.log("PASS: timestamp grouping, right-click deletion, cancellation and persistence.");
// Invalid frame (wrong byte count) never creates a second photo.
get("home-button").onclick();apps[12].onclick();event("notice","Kadraj");get("camera-rear").onclick();event("notice","Kadraj");get("camera-shutter").onclick();event("cameracapture",4);runTimer(300);screenCallback({...frame,data:new ArrayBuffer(1)});runTimer(0);event("camerarestore",1);assert.equal(JSON.parse(galleryStore.get("savana-local-gallery-5000001")).length,1);
// A missing-frame timeout stops capture; late callbacks cannot alter the gallery.
get("camera-rear").onclick();event("notice","Kadraj");get("camera-shutter").onclick();event("cameracapture",4);runTimer(300);runTimer(1800);screenCallback(frame);event("camerarestore",1);assert.equal(screenStop,3);assert.equal(JSON.parse(galleryStore.get("savana-local-gallery-5000001")).length,1);
// Older clients without the explicit screen capture API must not start a stream.
delete cef.screen;get("camera-rear").onclick();event("notice","Kadraj");let shotCount=sent.length;get("camera-shutter").onclick();assert.equal(sent.length,shotCount);assert.match(get("notice").textContent,/CEF istemcisi/);assert.equal(screenStart,3);cef.screen=screen;
console.log("PASS: explicit one-shot game-frame gallery, no network payload, malformed frame, timeout and unsupported-client guard.");
// HD transfer chunks, exact offsets, completion and server response sequence.
state(5000001);
const hd="/9j/"+"A".repeat(2044);
assert.equal(vm.runInContext('sendSharedMedia(60,5000002,"/9j/"+"B".repeat(28),'+JSON.stringify(hd)+')',phoneContext),true);
assert.deepEqual(sent.at(-1),["savana:media",0,60,5000002,1,""]);
event("mediaack",0);assert.equal(sent.at(-1)[1],1);assert.equal(sent.at(-1)[5].length,1024);
event("mediaack",1024);assert.equal(sent.at(-1)[2],1024);assert.equal(sent.at(-1)[5].length,1024);
event("mediaack",2048);assert.deepEqual(sent.at(-1),["savana:media",2,60,5000002,1,"/9j/"+"B".repeat(28)]);
event("notice","sent");
vm.runInContext('queueSharedMedia(1,42,document.getElementById("hd-test"))',phoneContext);
assert.deepEqual(sent.at(-1),["savana:media",3,1,42,0,""]);
event("mediapiece",1,42,0,2048,hd.slice(0,1024));runTimer(40);
assert.deepEqual(sent.at(-1),["savana:media",3,1,42,1024,""]);
event("mediapiece",1,42,1024,2048,hd.slice(1024));assert.equal(get("hd-test").src,"data:image/jpeg;base64,"+hd);
console.log("PASS: bounded HD upload and download chunks, offset validation, full image reconstruction.");
state(5000001,0);assert.equal(get("off").hidden,false);get("power-on").onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",9,2,1,1,""]);
state(5000001);apps[12].onclick();event("notice","Kadraj");get("camera-rear").onclick();event("notice","Kadraj");get("camera-shutter").onclick();event("cameracapture",4);runTimer(300);
get("close").onclick();assert.notDeepEqual(sent.at(-1),["savana:close",1]);runTimer(180);assert.deepEqual(sent.at(-1),["savana:close",1]);assert.equal(screenStop,4);screenCallback(frame);assert.equal(JSON.parse(galleryStore.get("savana-local-gallery-5000001")).length,1);assert.ok(JSON.parse(galleryStore.get("savana-local-gallery-5000001"))[0].at>0);console.log("PASS: phone bridge, Unicode text, validation and power.");
