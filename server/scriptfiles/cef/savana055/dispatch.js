"use strict";
(() => {
 const labels={1:["112","Sağlık çağrısı"],2:["10-31","Silah sesi ihbarı"],3:["10-13A","Memur yaralandı (acil)"],4:["30","Destek talebi"]};
 let rows=[],modal=false,calling=false;
 const host=()=>document.getElementById("dispatch-feed");
 const ageText=seconds=>{const n=Math.max(0,Math.floor(seconds));return n<60?"Az önce":n<3600?Math.floor(n/60)+" dakika önce":Math.floor(n/3600)+" saat önce"};
 const label=(tag,cls,value)=>{const n=document.createElement(tag);n.className=cls;n.textContent=value;return n};
 function updateAge(){for(const row of rows){const card=host()?.querySelector('[data-id="'+row.id+'"]');const age=card?.querySelector(".dispatch-age");if(age)age.textContent=ageText(row.age+Math.floor((Date.now()-row.received)/1000));}}
 function visibility(){if(host())host().hidden=modal||calling||rows.length===0}
 function draw(){
  const panel=host();if(!panel)return;
  const existing=new Map(Array.from(panel.children).map(n=>[Number(n.dataset.id),n]));
  rows.forEach((r,i)=>{
   let card=existing.get(r.id);
   if(!card){card=document.createElement("article");card.className="dispatch-card";card.dataset.id=String(r.id);card.dataset.kind=String(r.kind);
    const header=label("div","dispatch-header","");
    header.append(label("span","dispatch-code",labels[r.kind][0]),label("span","dispatch-id","#"+r.id),label("time","dispatch-age",""));
    const loc=label("div","dispatch-location","");loc.append(label("span","","Konum: "),document.createTextNode(r.zone));
    const key=label("div","dispatch-key","");key.append(label("kbd","","Y"),document.createTextNode("Konumu işaretle"));
    card.append(header,label("div","dispatch-title",labels[r.kind][1]),loc,key);}
   card.querySelector(".dispatch-key").hidden=i!==0;card.querySelector(".dispatch-key").style.display=i===0?"flex":"none";
   panel.append(card);existing.delete(r.id);
  });
  for(const card of existing.values())card.remove();
  visibility();updateAge();
 }
 function receive(raw){
  try{const input=JSON.parse(raw);if(!Array.isArray(input))return;const now=Date.now();rows=input.slice(0,3).filter(r=>Number.isSafeInteger(r.id)&&r.id>0&&labels[r.kind]&&typeof r.zone==="string"&&Number.isFinite(r.age)).map(r=>({id:r.id,kind:r.kind,zone:r.zone.slice(0,64),age:Math.max(0,r.age),received:now}));draw();}catch{}
 }
 window.SavanaDispatch={receive,modal:hidden=>{modal=!!hidden;visibility()},phone:mode=>{calling=Number(mode)===2;visibility()},ageText};
 setInterval(updateAge,15000);
})();
