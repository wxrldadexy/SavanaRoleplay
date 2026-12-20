const assert=require("node:assert/strict"),vm=require("node:vm"),fs=require("node:fs");
const nodes=new Map(),handlers={},sent=[],keys={};
function element(){return {hidden:false,value:"",textContent:"",children:[],classList:{toggle(){}},append(...x){this.children.push(...x)},replaceChildren(...x){this.children=x}}}
function get(id){if(!nodes.has(id))nodes.set(id,element());return nodes.get(id)}
const apps=["contacts","messages","bank","settings","calls"].map(app=>({...element(),dataset:{app}}));
let queries=0;const document={getElementById:get,createElement:element,querySelectorAll:s=>{queries++;return s==="[data-app]"?apps:[]},addEventListener:(name,fn)=>keys[name]=fn};
const timers=new Map();let timerId=0;
const cef={on:(n,f)=>handlers[n]=f,emit:(...a)=>sent.push(a)};
vm.runInNewContext(fs.readFileSync("cef/savana/phone.js","utf8"),{document,window:{cef},TextEncoder,TextDecoder,setInterval:()=>1,clearInterval(){},setTimeout:(fn,ms)=>{const id=++timerId;timers.set(id,{fn,ms});return id},clearTimeout(id){timers.delete(id)}});
const state=(n,p=1)=>handlers["savana:phone"](n,0,p,0,0,500,0,1);
const event=(name,...args)=>handlers["savana:"+name](...args);
const submit=id=>get(id).onsubmit({preventDefault(){}});
state(0);apps[1].onclick();assert.match(get("notice").textContent,/hat/);
state(1729364);assert.equal(get("home-number").textContent,"1729364");assert.equal(get("home-line").hidden,false);apps[0].onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",1,0,0,1,""]);
event("phlist",1,0,0,1);event("phcontact",5000002,"c38761c49f72c4b1");event("phlistend",1,0);assert.equal(get("contact-list").children.length,1);
get("contact-number").value="2847391";get("contact-name").value="Çağrı";submit("contact-form");assert.equal(sent.at(-1)[2],2847391);assert.equal(sent.at(-1)[5],"c38761c49f72c4b1");
state(5000001);get("home-button").onclick();apps[1].onclick();event("phlist",2,0,0,0);event("phlistend",2,0);
get("message-number").value="ÇAĞRI";get("message-number").oninput();assert.equal(get("message-matches").children.length,1);submit("new-thread");assert.equal(sent.at(-1)[2],5000002);event("phlist",3,5000002,0,0);event("phlistend",3,0);get("message-body").value="Taslak";
event("phalert",1,0,500,0,5000002);
const live=[...timers].find(([id,t])=>t.ms===450);assert.ok(live);timers.delete(live[0]);live[1].fn();
assert.deepEqual(sent.at(-1),["savana:phoneaction",3,5000002,0,1,""]);
event("phlist",3,5000002,0,1);event("phmessage",3,12,5000002,0,12345,0,"6d657268616261");event("phlistend",3,0);
assert.equal(get("message-list").children[0].textContent,"merhaba");assert.equal(get("message-body").value,"Taslak");
get("message-body").value="İyi günler";submit("message-form");assert.equal(sent.at(-1)[5],Buffer.from("İyi günler").toString("hex"));
state(5000001);get("home-button").onclick();apps[1].onclick();event("phlist",1,0,0,2);event("phcontact",5000002,"c38761c49f72c4b1");event("phcontact",5000003,"c38761c49f72c4b1");event("phlistend",1,0);event("phlist",2,0,0,0);event("phlistend",2,0);get("message-number").value="Çağrı";let count=sent.length;submit("new-thread");assert.equal(sent.length,count);assert.equal(get("message-matches").children.length,2);get("message-number").value="5000003";submit("new-thread");assert.equal(sent.at(-1)[2],5000003);state(5000001);get("home-button").onclick();apps[2].onclick();event("phlist",7,0,0,0);event("phlistend",7,0);
get("transfer-number").value="5000002";get("amount").value="501";let before=sent.length;submit("transfer-form");assert.equal(sent.length,before);
get("amount").value="100";submit("transfer-form");assert.deepEqual(sent.at(-1),["savana:phoneaction",8,5000002,100,1,""]);
state(5000001);get("home-button").onclick();apps[4].onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",11,0,0,1,""]);event("callhistory",0);event("callrow",5000002,1,1,12345,12);event("callhistory",1);assert.equal(get("call-history").children.length,1);get("dial-number").value="5000002";submit("dial-form");assert.equal(sent.at(-1)[1],12);event("notice","Araniyor");event("call",3,5000002,65,"c38761c49f72c4b1");assert.equal(get("call-peer").textContent,"Çağrı");assert.match(get("call-state").textContent,/01:05 · N Kapat/);const queryCount=queries;event("call",3,5000002,66,"c38761c49f72c4b1");assert.equal(queries,queryCount);assert.equal(get("call-state").textContent,"01:06 · N Kapat");keys.keydown({key:"n",target:{tagName:"BODY"},preventDefault(){}});assert.equal(sent.at(-1)[1],14);event("notice","Bitti");event("call",0,0,0);assert.equal(get("call-status").hidden,true);
state(5000001,0);assert.equal(get("off").hidden,false);get("power-on").onclick();assert.deepEqual(sent.at(-1),["savana:phoneaction",9,2,1,1,""]);get("close").onclick();assert.deepEqual(sent.at(-1),["savana:close",1]);console.log("PASS: phone bridge, Unicode text, validation and power.");
