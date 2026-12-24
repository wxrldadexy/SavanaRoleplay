"use strict";
(() => {
  const categories = [
    {id:"garage",title:"Garaj",icon:"▦",note:"Bu bölüm henüz sunucu eylemine bağlı değil."},
    {id:"general",title:"Genel",icon:"⚙",items:[
      {id:"carry",title:"Taşı",icon:"↔",note:"Bu eylem bu sunucu sürümünde bağlı değil."},
      {id:"put-in-car",title:"Araca Bindir",icon:"↗",note:"Bu eylem bu sunucu sürümünde bağlı değil."},
      {id:"out-of-car",title:"Araçtan İndir",icon:"↙",note:"Bu eylem bu sunucu sürümünde bağlı değil."}
    ]},
    {id:"mdt",title:"MDW",icon:"▣",action:"mdt"},
    {id:"ems",title:"EMS İşlemleri",icon:"✚",items:[
      {id:"treatment",title:"Tedavi",icon:"＋",items:[
        {id:"exam",title:"Muayene",icon:"⌕",kind:1,operation:"treatment"},
        {id:"light",title:"Hafif Tedavi",icon:"＋",kind:2,operation:"treatment"},
        {id:"medium",title:"Orta Tedavi",icon:"✚",kind:3,operation:"treatment"},
        {id:"fracture",title:"Kırık Tedavisi",icon:"✣",kind:4,operation:"treatment"},
        {id:"severe",title:"Ağır Tedavi",icon:"✚",kind:5,operation:"treatment"},
        {id:"surgery",title:"Ameliyat",icon:"⚕",kind:6,operation:"treatment"}
      ]},
      {id:"intervention",title:"Müdahale",icon:"⚕",items:[
        {id:"bandage",title:"Bandaj",icon:"＋",kind:1,operation:"intervention"},
        {id:"medical-bag",title:"Tıbbi Çanta",icon:"▣",kind:2,operation:"intervention"}
      ]}
    ]}
  ];
  const wheel=document.getElementById("wheel");
  const items=document.getElementById("items");
  const center=document.getElementById("center");
  const centerIcon=document.getElementById("center-icon");
  const centerLabel=document.getElementById("center-label");
  const inputControls=document.getElementById("input-controls");
  const patientId=document.getElementById("patient-id");
  const notice=document.getElementById("notice");
  let bridge=null;
  const path=[];

  function display(entries,isSubmenu){
    items.replaceChildren();
    const current=path[path.length-1];
    inputControls.hidden=!current||!["treatment","intervention"].includes(current.id);
    centerIcon.textContent=isSubmenu?"‹":"S";
    centerLabel.textContent=isSubmenu?"GERİ":"MENÜ";
    entries.forEach((entry,index)=>{
      const button=document.createElement("button");
      const angle=(index/entries.length)*Math.PI*2-Math.PI/2;
      const radius=isSubmenu?35:37;
      button.type="button";
      button.className="sector";
      button.style.left=(50+Math.cos(angle)*radius)+"%";
      button.style.top=(50+Math.sin(angle)*radius)+"%";
      button.dataset.id=entry.id;
      const icon=document.createElement("span");
      icon.className="icon";
      icon.textContent=entry.icon;
      const title=document.createElement("strong");
      title.textContent=entry.title;
      button.append(icon,title);
      if(entry.note){const hint=document.createElement("small");hint.textContent="Bağlı değil";button.append(hint)}
      button.onclick=()=>select(entry);
      items.append(button);
    });
    wheel.setAttribute("data-page",isSubmenu?"submenu":"root");
  }

  function select(entry){
    if(entry.items){
      path.push(entry);
      display(entry.items,true);
      notice.textContent=entry.id==="ems"?"Tedavi veya müdahale seçin":entry.id==="treatment"?"Tedavi seçin · Hasta onayı gerekir":entry.id==="intervention"?"Müdahale seçin · Yakın ve yaralı hasta gerekli":entry.title;
      return;
    }
    if(entry.operation){
      const rawTarget=patientId.value.trim();
      if(!/^\d+$/.test(rawTarget)){notice.textContent="Geçerli bir hasta oyuncu ID'si girin.";return}
      const target=Number(rawTarget);
      if(target>999){notice.textContent="Geçerli bir hasta oyuncu ID'si girin.";return}
      if(entry.operation==="treatment"){
        if(bridge)bridge.emit("savana:radialaction",3,target,entry.kind,0);
        return;
      }
      if(bridge)bridge.emit("savana:radialaction",4,target,entry.kind,0);
      return;
    }
    if(entry.action==="mdt"){if(bridge)bridge.emit("savana:radialaction",1,0,0,0);return}
    notice.textContent=entry.note||"Bu işlem bu sunucu sürümünde bağlı değil.";
  }

  center.onclick=()=>{
    if(path.length){path.pop();display(path.length?path[path.length-1].items:categories,path.length>0)}
    else if(bridge)bridge.emit("savana:close",1);
  };
  document.getElementById("close").onclick=()=>{if(bridge)bridge.emit("savana:close",1)};
  document.addEventListener("keydown",event=>{if(event.key==="Escape"&&bridge)bridge.emit("savana:close",1)});

  function handshake(){
    if(bridge)return;
    const candidate=window.cef;
    if(!candidate||typeof candidate.on!=="function"||typeof candidate.emit!=="function"){setTimeout(handshake,100);return}
    bridge=candidate;
    bridge.on("savana:notice",message=>{notice.textContent=message});
    bridge.on("cef:escape_menu",open=>{if(open)bridge.emit("savana:close",1)});
    bridge.emit("savana:ready",1);
  }
  display(categories,false);
  handshake();
})();
