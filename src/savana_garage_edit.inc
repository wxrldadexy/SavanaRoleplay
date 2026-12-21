// Admin-only mouse editor. The original doorway crossing guard stays active.
new gGarageEditSlot[MAX_PLAYERS],gGarageEditObject[MAX_PLAYERS],gGarageEditGen[MAX_PLAYERS],gGarageEditRev[MAX_PLAYERS],gGarageEditUntil[MAX_PLAYERS];
stock bool:GarageEditing(playerid){return gGarageEditSlot[playerid]>0;}
stock GarageCancel(playerid,bool:cancelNative=true)
{
    new objectid=gGarageEditObject[playerid]-1;
    gGarageEditSlot[playerid]=0;gGarageEditObject[playerid]=0;gGarageEditGen[playerid]=0;
    if(objectid>=0&&IsPlayerConnected(playerid)){if(cancelNative)CancelEdit(playerid);DestroyPlayerObject(playerid,objectid);}
    return 1;
}
stock bool:GarageContext(playerid)
{
    return AdminLevel(playerid)>=ADMIN_MOD&&AdminIdle(playerid)&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT&&GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0&&!gAdminFly[playerid]&&!TransitionActive(playerid);
}
stock GarageTick(playerid)
{
    if(GarageEditing(playerid)&&(!GarageContext(playerid)||gGarageEditGen[playerid]!=gGeneration[playerid]||gettime()>=gGarageEditUntil[playerid]))GarageCancel(playerid);
    return 1;
}
stock GarageCommand(playerid,const cmdtext[])
{
    if(strcmp(cmdtext,"/kapiduzenle",true))return 0;
    if(!gVehReady||!GarageContext(playerid))return AdminNotice(playerid,"Kapi duzenlemek icin yetkili ve disarida yaya olmalisin.");
    new slot=-1;new Float:best=8.0;
    for(new i;i<sizeof gGarageObjects;i++){new Float:d=GetPlayerDistanceFromPoint(playerid,gGaragePose[i][0],gGaragePose[i][1],gGaragePose[i][2]);if(d<best){best=d;slot=i;}}
    if(slot<0)return AdminNotice(playerid,"Yakinda duzenlenecek garaj kapisi yok.");
    new obj=CreatePlayerObject(playerid,gRepairStaticModels[slot],gGaragePose[slot][0],gGaragePose[slot][1],gGaragePose[slot][2],gGaragePose[slot][3],gGaragePose[slot][4],gGaragePose[slot][5],80.0);
    if(obj==INVALID_OBJECT_ID)return AdminNotice(playerid,"Kapi onizlemesi olusturulamadi.");
    gGarageEditSlot[playerid]=slot+1;gGarageEditObject[playerid]=obj+1;gGarageEditGen[playerid]=gGeneration[playerid];gGarageEditRev[playerid]=gGarageRevision[slot];gGarageEditUntil[playerid]=gettime()+180;
    EditPlayerObject(playerid,obj);
    return AdminNotice(playerid,"Kapi: oklarla konum/aci, disket kaydet, ESC iptal.");
}
stock GarageEdited(playerid,playerobject,objectid,EDIT_RESPONSE:response,Float:x,Float:y,Float:z,Float:rx,Float:ry,Float:rz)
{
    if(!playerobject||objectid+1!=gGarageEditObject[playerid])return 1;
    if(response==EDIT_RESPONSE_UPDATE)return 1;
    if(response!=EDIT_RESPONSE_FINAL){GarageCancel(playerid,false);return AdminNotice(playerid,"Kapi duzenleme iptal.");}
    new slot=gGarageEditSlot[playerid]-1;
    if(rz>=-360.0&&rz<0.0)rz+=360.0;if(rz>=360.0&&rz<=720.0)rz-=360.0;
    if(!GarageContext(playerid)||gGarageEditGen[playerid]!=gGeneration[playerid]||gettime()>=gGarageEditUntil[playerid]||slot<0||slot>=sizeof gGarageObjects||gGarageEditRev[playerid]!=gGarageRevision[slot]||!GaragePoseValid(slot,x,y,z,rx,ry,rz))
    {GarageCancel(playerid,false);return AdminNotice(playerid,"Kapi kaydedilmedi: konum veya yetki gecersiz.");}
    new q[384],detail[128];mysql_format(gDB,q,sizeof q,"INSERT INTO garage_door_overrides(door_id,x,y,z,rx,ry,rz) VALUES(%d,%f,%f,%f,%f,%f,%f) ON DUPLICATE KEY UPDATE x=VALUES(x),y=VALUES(y),z=VALUES(z),rx=VALUES(rx),ry=VALUES(ry),rz=VALUES(rz)",slot+1,x,y,z,rx,ry,rz);
    format(detail,sizeof detail,"%.3f %.3f %.3f %.3f %.3f %.3f",x,y,z,rx,ry,rz);
    if(!InvSQL("START TRANSACTION")){GarageCancel(playerid,false);return AdminNotice(playerid,"Veritabani mesgul.");}
    if(!InvSQL(q)||!AdminAudit(playerid,playerid,"kapiduzenle",slot+1,0,detail)||!InvSQL("COMMIT")){GarageCancel(playerid,false);return AdminRollback(playerid,"Kapi kaydedilemedi.");}
    gGaragePose[slot][0]=x;gGaragePose[slot][1]=y;gGaragePose[slot][2]=z;gGaragePose[slot][3]=rx;gGaragePose[slot][4]=ry;gGaragePose[slot][5]=rz;gGarageRevision[slot]++;
    SetObjectPos(gGarageObjects[slot],x,y,z);SetObjectRot(gGarageObjects[slot],rx,ry,rz);
    GarageCancel(playerid,false);return AdminNotice(playerid,"Kapi konumu ve acisi kalici kaydedildi.");
}
