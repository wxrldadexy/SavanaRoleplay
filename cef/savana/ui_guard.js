"use strict";
(()=>{const editable=e=>e.target instanceof HTMLInputElement||e.target instanceof HTMLTextAreaElement;
document.addEventListener("selectstart",e=>{if(!editable(e))e.preventDefault()},true);
for(const type of ["copy","cut"])document.addEventListener(type,e=>e.preventDefault(),true);
document.addEventListener("keydown",e=>{if((e.ctrlKey||e.metaKey)&&(["c","x"].includes(e.key.toLowerCase())||e.key.toLowerCase()==="a"&&!editable(e)))e.preventDefault()},true);
document.addEventListener("dragstart",e=>{if(e.target instanceof HTMLImageElement)e.preventDefault()},true);
})();
