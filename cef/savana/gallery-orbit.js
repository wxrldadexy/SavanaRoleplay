"use strict";
// Coalesce absolute headings at ~21 Hz; the server interpolates the car camera.
// Do not change the model, payment, transaction or revision from here.
function createGalleryOrbit(surface,enabled,send){
 let heading=125,pointer=null,previousX=0,lastSent=125,pending=null,timer=null;
 const normalize=n=>((Math.round(n)%360)+360)%360;
 function flush(){
   timer=null;
   if(pending===null)return;
   const next=pending;pending=null;
   if(enabled()&&next!==lastSent){send(next);lastSent=next}
 }
 function queue(){
   pending=normalize(heading);
   if(timer===null)timer=setTimeout(flush,48);
 }
 function finish(e){
   if(pointer===null||(e&&e.pointerId!==pointer))return;
   const id=pointer;pointer=null;
   surface.classList.remove("dragging");
   if(surface.hasPointerCapture(id))surface.releasePointerCapture(id);
 }
 function cancel(){finish();if(timer!==null)clearTimeout(timer);timer=null;pending=null}
 surface.addEventListener("pointerdown",e=>{
   if(e.button!==0||!e.isPrimary||pointer!==null||!enabled())return;
   e.preventDefault();pointer=e.pointerId;previousX=e.clientX;
   surface.setPointerCapture(pointer);surface.classList.add("dragging");
 });
 surface.addEventListener("pointermove",e=>{
   if(e.pointerId!==pointer||pointer===null)return;
   if(!enabled()||!(e.buttons&1)){finish(e);return}
   const delta=e.clientX-previousX;previousX=e.clientX;
   heading=((heading-delta*0.325)%360+360)%360;queue();
 });
 surface.addEventListener("pointerup",finish);
 surface.addEventListener("pointercancel",finish);
 surface.addEventListener("lostpointercapture",finish);
 return {cancel,sync(value){cancel();if(Number.isInteger(value)&&value>=0&&value<360){heading=value;lastSent=value}}};
}

