"use strict";
(()=>{const editable=e=>e.target instanceof HTMLInputElement||e.target instanceof HTMLTextAreaElement;
document.addEventListener("selectstart",e=>{if(!editable(e))e.preventDefault()},true);
for(const type of ["copy","cut"])document.addEventListener(type,e=>e.preventDefault(),true);
document.addEventListener("keydown",e=>{if((e.ctrlKey||e.metaKey)&&(["c","x"].includes(e.key.toLowerCase())||e.key.toLowerCase()==="a"&&!editable(e)))e.preventDefault()},true);
document.addEventListener("dragstart",e=>{if(e.target instanceof HTMLImageElement)e.preventDefault()},true);
})();

(()=>{const sync=()=>{let v="normal";try{const saved=localStorage.getItem("savana-ui-quality");if(["low","normal","high"].includes(saved))v=saved}catch{}if(document.documentElement.getAttribute("data-ui-quality")!==v)document.documentElement.setAttribute("data-ui-quality",v)};sync();window.addEventListener("storage",e=>{if(e.key==="savana-ui-quality")sync()})})();
