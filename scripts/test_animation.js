"use strict";
const assert=require("node:assert/strict"),fs=require("node:fs"),vm=require("node:vm");
const read = f => fs.readFileSync("cef/savana/"+f,"utf8");
function session() {
  const nodes=new Map(),sent=[],events={},hooks={};
  function element(){return {children:[],hidden:false,value:"",disabled:false,
    append(...items){this.children.push(...items);},replaceChildren(...items){this.children=[...items];},
    setAttribute(){},set textContent(v){this.text=v;this.children=[];},get textContent(){return this.text;},
    click(){if(!this.disabled&&this.onclick)this.onclick();}};}
  for(const m of read("anim.html").matchAll(/<[^>]*\bid="([^"]+)"[^>]*>/g)){const e=element();e.hidden=/\bhidden\b/.test(m[0]);nodes.set(m[1],e);}
  const get=id=>nodes.get(id), context=vm.createContext({window:{cef:{on:(k,f)=>events[k]=f,emit:(...a)=>sent.push(a)}},document:{getElementById:get,createElement:element,addEventListener:(k,f)=>hooks[k]=f},setTimeout:()=>1,clearTimeout(){},setInterval:()=>1,clearInterval(){}});
  for(const f of ["anim_catalog.js","anim.js"])vm.runInContext(read(f),context);
  function snapshot(patch){events["savana:anim"](JSON.stringify({rev:1,walk:0,test:0,fav:[],unavailable:[],near:[[7,"Kayra_Test"]],native:[],page:0,total:0,...patch}));}
  return {get,sent,events,hooks,snapshot};
}
const a=session(),b=session();
assert.deepEqual(a.sent,[["savana:ready",1]]);
a.events["savana:anim"]("null");assert(a.get("panel").hidden);
a.snapshot();b.snapshot({test:1,native:[[100,"PED","IDLE_STANCE"]],total:30});
assert(!a.get("panel").hidden);assert.equal(b.get("title").textContent,"Animasyon testi");
assert.equal(a.get("list").children.length,8);
const last=(s,...args)=>assert.deepEqual(s.sent.at(-1),args);
a.get("list").children[0].children[1].click();last(a,"savana:animaction",2,1,0,1);
a.get("list").children[0].children[1].click();assert.equal(a.sent.length,2);
a.snapshot({rev:2,fav:[1]});a.get("tabs").children[3].click();
assert.equal(a.get("list").children.length,1);a.get("list").children[0].children[0].click();last(a,"savana:animaction",1,1,0,2);
a.snapshot({rev:3,fav:[1]});a.get("tabs").children[1].click();a.get("list").children[2].children[0].click();last(a,"savana:animaction",3,2,0,3);
a.snapshot({rev:4,walk:2});a.get("tabs").children[2].click();last(a,"savana:animaction",6,0,0,4);
a.snapshot({rev:5,walk:2});a.get("extra").children[1].value="7";a.get("extra").children[1].onchange();a.get("list").children[0].children[0].click();last(a,"savana:animaction",4,7,0,5);
b.get("list").children[0].children[0].click();last(b,"savana:animaction",7,100,0,1);
b.snapshot({rev:2,test:1,native:[[100,"PED","IDLE_STANCE"]],total:30});b.get("next").click();last(b,"savana:animsearch",1,2,"");
a.hooks.keydown({key:"Escape",preventDefault(){}});last(a,"savana:close",1);assert(a.get("panel").hidden);assert(!b.get("panel").hidden);
console.log("PASS: animation catalog UI, favorite, walking, consent, native admin paging, separate player state, ESC");
