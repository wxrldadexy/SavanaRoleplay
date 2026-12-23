// Hospital player objects are shared by stable map index, not by transient per-player object ID.
#define HOSPITAL_DOOR_DIALOG (4984)
#define HOSPITAL_RING_DUTY (-20320)
#define HOSPITAL_RING_DEPOT (-20321)
new const gHospitalDoorIndices[]={212,213,268,270,271,272,353,354,556,558,559,560,561,562};
new const gHospitalBedIndices[]={528,530,534,557,572,573,583,584,585,586,603,679,687};
new gHospitalDoorRank[HOSPITAL_MODEL_COUNT],gHospitalDoorPair[HOSPITAL_MODEL_COUNT];
new bool:gHospitalDoorLocked[HOSPITAL_MODEL_COUNT];
new gHospitalDoorOwner[HOSPITAL_MODEL_COUNT];
new gHospitalDoorSelect[MAX_PLAYERS],gHospitalDoorChoice[MAX_PLAYERS];
new gHospitalBedOwner[HOSPITAL_MODEL_COUNT],gHospitalBed[MAX_PLAYERS];
new Float:gHospitalBedReturn[MAX_PLAYERS][4];
new bool:gHospitalLastValid[MAX_PLAYERS];
new Float:gHospitalLastXYZ[MAX_PLAYERS][3];
new gHospitalRing[MAX_PLAYERS][2],gHospitalRingRevision[MAX_PLAYERS],gHospitalMarkerRevision=1;
new bool:gHospitalRingReady;
stock bool:HospitalDoorProp(prop)
{
    return prop>=0&&prop<HOSPITAL_MODEL_COUNT&&(gHospitalProps[prop][HP_MODEL]==1523||gHospitalProps[prop][HP_MODEL]==3089);
}
stock Float:HospitalPropDistance(playerid,prop)
{
    new Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
    x-=gHospitalProps[prop][HP_X];y-=gHospitalProps[prop][HP_Y];z-=gHospitalProps[prop][HP_Z];
    return x*x+y*y+z*z;
}
stock HospitalDoorFindPair(prop)
{
    for(new i;i<HOSPITAL_MODEL_COUNT;i++)
    {
        if(i==prop||!HospitalDoorProp(i)||gHospitalProps[i][HP_MODEL]!=gHospitalProps[prop][HP_MODEL])continue;
        new Float:dx=gHospitalProps[i][HP_X]-gHospitalProps[prop][HP_X],Float:dy=gHospitalProps[i][HP_Y]-gHospitalProps[prop][HP_Y];
        new Float:d=dx*dx+dy*dy,Float:a=floatabs(gHospitalProps[i][HP_RZ]-gHospitalProps[prop][HP_RZ]);
        if(d>8.0&&d<10.5&&floatabs(a-180.0)<5.0&&floatabs(gHospitalProps[i][HP_Z]-gHospitalProps[prop][HP_Z])<0.1)return i;
    }
    return -1;
}
stock HospitalDoorApplyProp(playerid,prop,bool:locked)
{
    if(prop<0||!gHospitalObjects[playerid][prop])return 1;
    new Float:a=gHospitalProps[prop][HP_RZ];
    if(!locked)a+=90.0;
    SetPlayerObjectRot(playerid,gHospitalObjects[playerid][prop]-1,gHospitalProps[prop][HP_RX],gHospitalProps[prop][HP_RY],a);
    return 1;
}
stock HospitalDoorSync(playerid)
{
    if(!gHospitalMapLoaded[playerid])return 1;
    for(new i;i<HOSPITAL_MODEL_COUNT;i++)if(gHospitalDoorRank[i])
    {
        HospitalDoorApplyProp(playerid,i,gHospitalDoorLocked[i]);
        HospitalDoorApplyProp(playerid,gHospitalDoorPair[i],gHospitalDoorLocked[i]);
    }
    return 1;
}
stock HospitalDoorBroadcast(prop)
{
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(IsPlayerConnected(i)&&gHospitalMapLoaded[i])
    {
        HospitalDoorApplyProp(i,prop,gHospitalDoorLocked[prop]);
        HospitalDoorApplyProp(i,gHospitalDoorPair[prop],gHospitalDoorLocked[prop]);
    }
    return 1;
}
stock bool:HospitalDoorLoad()
{
    new Cache:r=mysql_query(gDB,"SELECT prop_id,pair_id,min_rank,locked FROM hospital_doors ORDER BY prop_id");
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return false;}
    new bool:ok=true;
    for(new i,rows=cache_num_rows();i<rows;i++)
    {
        new p,q,rank,locked;
        cache_get_value_name_int(i,"prop_id",p);cache_get_value_name_int(i,"pair_id",q);cache_get_value_name_int(i,"min_rank",rank);cache_get_value_name_int(i,"locked",locked);
        if(!HospitalDoorProp(p)||(q!=-1&&(!HospitalDoorProp(q)||HospitalDoorFindPair(p)!=q))||gHospitalDoorOwner[p]||(q>=0&&gHospitalDoorOwner[q])||rank<1||rank>9||(locked!=0&&locked!=1)){ok=false;break;}
        gHospitalDoorRank[p]=rank;gHospitalDoorPair[p]=q;gHospitalDoorLocked[p]=locked!=0;gHospitalDoorOwner[p]=p+1;
        if(q>=0)gHospitalDoorOwner[q]=p+1;
    }
    cache_delete(r);return ok;
}
stock bool:HospitalInside(playerid)
{
    return AdminTarget(playerid)&&gHospitalMapLoaded[playerid]&&GetPlayerVirtualWorld(playerid)==HOSPITAL_WORLD&&GetPlayerInterior(playerid)==0&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT;
}
stock HospitalDoorChoose(playerid,op)
{
    if(!HospitalInside(playerid)||!AdminIdle(playerid)||AdminLevel(playerid)!=ADMIN_OWNER)return AdminNotice(playerid,"Hastane icinde kurucu yetkisi gerekli.");
    gHospitalDoorSelect[playerid]=op;gHospitalDoorChoice[playerid]=0;
    SelectObject(playerid);return AdminNotice(playerid,"Mevcut kapi kanadina tikla.");
}
stock HospitalDoorSelected(playerid,objectid,modelid)
{
    if(!gHospitalDoorSelect[playerid])return 0;
    new op=gHospitalDoorSelect[playerid];gHospitalDoorSelect[playerid]=0;CancelEdit(playerid);
    if(!HospitalInside(playerid)||AdminLevel(playerid)!=ADMIN_OWNER||!AdminIdle(playerid))return 1;
    new prop=-1;
    for(new i;i<HOSPITAL_MODEL_COUNT;i++)if(gHospitalObjects[playerid][i]==objectid+1&&HospitalDoorProp(i)&&gHospitalProps[i][HP_MODEL]==modelid){prop=i;break;}
    if(prop<0||HospitalPropDistance(playerid,prop)>25.0)return AdminNotice(playerid,"Yakindaki mevcut kapi objesini sec.");
    new owner=gHospitalDoorOwner[prop]-1;
    if(op==3)
    {
        if(owner<0)return AdminNotice(playerid,"Kapi kayitli degil.");
        new q[128];mysql_format(gDB,q,sizeof q,"DELETE FROM hospital_doors WHERE prop_id=%d",owner);
        if(!InvSQL(q,1))return AdminNotice(playerid,"Kapi silinemedi.");
        new pair=gHospitalDoorPair[owner];
        gHospitalDoorLocked[owner]=true;HospitalDoorBroadcast(owner);
        gHospitalDoorRank[owner]=0;gHospitalDoorOwner[owner]=0;if(pair>=0)gHospitalDoorOwner[pair]=0;
        return AdminNotice(playerid,"Kapi kilit kaydi kaldirildi.");
    }
    if(op==1&&owner>=0)return AdminNotice(playerid,"Kapi zaten kayitli. /emskapiduzenle");
    if(op==2&&owner<0)return AdminNotice(playerid,"Kapi kayitli degil. /emskapiekle");
    if(owner>=0)prop=owner;
    gHospitalDoorChoice[playerid]=prop+1;
    ShowPlayerDialog(playerid,HOSPITAL_DOOR_DIALOG,DIALOG_STYLE_LIST,"EMS - Kapi yetkisi","Rutbe 1+\nRutbe 2+\nRutbe 3+\nRutbe 4+\nRutbe 5+\nRutbe 6+\nRutbe 7+\nRutbe 8+\nRutbe 9+","Kaydet","Vazgec");
    return 1;
}
stock HospitalDoorDialog(playerid,dialogid,response,listitem)
{
    if(dialogid!=HOSPITAL_DOOR_DIALOG)return 0;
    new prop=gHospitalDoorChoice[playerid]-1;gHospitalDoorChoice[playerid]=0;
    if(!response||listitem<0||listitem>8||!HospitalInside(playerid)||AdminLevel(playerid)!=ADMIN_OWNER||!AdminIdle(playerid)||!HospitalDoorProp(prop)||HospitalPropDistance(playerid,prop)>25.0)return 1;
    new pair=gHospitalDoorRank[prop]?gHospitalDoorPair[prop]:HospitalDoorFindPair(prop);
    if(gHospitalDoorOwner[prop]&&gHospitalDoorOwner[prop]!=prop+1)return AdminNotice(playerid,"Kapi baska bir kilide bagli.");
    if(pair>=0&&gHospitalDoorOwner[pair]&&gHospitalDoorOwner[pair]!=prop+1)return AdminNotice(playerid,"Cift kanat baska bir kilide bagli.");
    new locked=1,q[256];if(gHospitalDoorRank[prop]&&!gHospitalDoorLocked[prop])locked=0;
    mysql_format(gDB,q,sizeof q,"INSERT INTO hospital_doors(prop_id,pair_id,min_rank,locked) VALUES(%d,%d,%d,%d) ON DUPLICATE KEY UPDATE min_rank=VALUES(min_rank)",prop,pair,listitem+1,locked);
    if(!InvSQL(q))return AdminNotice(playerid,"Kapi kaydedilemedi.");
    gHospitalDoorRank[prop]=listitem+1;gHospitalDoorPair[prop]=pair;gHospitalDoorLocked[prop]=locked!=0;gHospitalDoorOwner[prop]=prop+1;
    if(pair>=0)gHospitalDoorOwner[pair]=prop+1;
    HospitalDoorBroadcast(prop);return AdminNotice(playerid,pair>=0?"Cift kanatli kapi kaydedildi.":"Kapi kaydedildi.");
}
stock HospitalDoorToggle(playerid,prop)
{
    if(!BetaMedicOn(playerid)||gFacRank[playerid]<gHospitalDoorRank[prop])return BetaNotice(playerid,"Kapi icin EMS mesai ve rutbe yetkisi gerekli.");
    new bool:locked=!gHospitalDoorLocked[prop],q[128];
    mysql_format(gDB,q,sizeof q,"UPDATE hospital_doors SET locked=%d WHERE prop_id=%d",_:locked,prop);
    if(!InvSQL(q,1))return BetaNotice(playerid,"Kapi durumu kaydedilemedi.");
    gHospitalDoorLocked[prop]=locked;HospitalDoorBroadcast(prop);
    RPChatSend(playerid,RP_ME,locked?"hastane kapisini kilitler.":"hastane kapisinin kilidini acar.",true);
    return BetaNotice(playerid,locked?"Kapi kilitlendi.":"Kapi acildi.");
}
stock HospitalDoorBarrier(playerid)
{
    if(!HospitalInside(playerid)||TransitionActive(playerid)||MedicalBlocked(playerid)){gHospitalLastValid[playerid]=false;return 1;}
    new Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
    if(gHospitalLastValid[playerid])for(new n;n<sizeof gHospitalDoorIndices;n++)
    {
        new p=gHospitalDoorIndices[n];
        if(!gHospitalDoorRank[p]||!gHospitalDoorLocked[p])continue;
        new pair=gHospitalDoorPair[p],Float:cx=gHospitalProps[p][HP_X],Float:cy=gHospitalProps[p][HP_Y];
        new Float:ang=gHospitalProps[p][HP_RZ],Float:ux=floatcos(ang,degrees),Float:uy=floatsin(ang,degrees),Float:half=0.82;
        if(pair>=0){cx=(cx+gHospitalProps[pair][HP_X])*0.5;cy=(cy+gHospitalProps[pair][HP_Y])*0.5;half=1.58;}
        else if(gHospitalProps[p][HP_MODEL]==1523){cx+=ux*0.75;cy+=uy*0.75;}
        if(floatabs(z-gHospitalProps[p][HP_Z])>2.0||floatabs(x-cx)>4.0||floatabs(y-cy)>4.0)continue;
        new Float:oldSide=(gHospitalLastXYZ[playerid][0]-cx)*(-uy)+(gHospitalLastXYZ[playerid][1]-cy)*ux;
        new Float:side=(x-cx)*(-uy)+(y-cy)*ux;
        if(oldSide*side>=0.0||floatabs(oldSide-side)<0.001)continue;
        new Float:t=oldSide/(oldSide-side),Float:hx=gHospitalLastXYZ[playerid][0]+(x-gHospitalLastXYZ[playerid][0])*t,Float:hy=gHospitalLastXYZ[playerid][1]+(y-gHospitalLastXYZ[playerid][1])*t;
        if(floatabs((hx-cx)*ux+(hy-cy)*uy)<=half)
        {
            SetPlayerPos(playerid,gHospitalLastXYZ[playerid][0],gHospitalLastXYZ[playerid][1],gHospitalLastXYZ[playerid][2]);return 1;
        }
    }
    gHospitalLastXYZ[playerid][0]=x;gHospitalLastXYZ[playerid][1]=y;gHospitalLastXYZ[playerid][2]=z;gHospitalLastValid[playerid]=true;
    return 1;
}
stock HospitalBedRelease(playerid,bool:stand)
{
    new prop=gHospitalBed[playerid]-1;if(prop<0)return 1;
    gHospitalBed[playerid]=0;gHospitalLastValid[playerid]=false;if(gHospitalBedOwner[prop]==playerid+1)gHospitalBedOwner[prop]=0;
    if(stand&&HospitalInside(playerid)&&!MedicalBlocked(playerid))
    {
        ClearAnimations(playerid,SYNC_ALL);
        SetPlayerPos(playerid,gHospitalBedReturn[playerid][0],gHospitalBedReturn[playerid][1],gHospitalBedReturn[playerid][2]);SetPlayerFacingAngle(playerid,gHospitalBedReturn[playerid][3]);
    }
    return 1;
}
stock HospitalBedLie(playerid,prop)
{
    if(gHospitalBedOwner[prop])return BetaNotice(playerid,"Bu yatak dolu.");
    GetPlayerPos(playerid,gHospitalBedReturn[playerid][0],gHospitalBedReturn[playerid][1],gHospitalBedReturn[playerid][2]);GetPlayerFacingAngle(playerid,gHospitalBedReturn[playerid][3]);
    new Float:a=gHospitalProps[prop][HP_RZ];while(a<0.0)a+=360.0;while(a>=360.0)a-=360.0;
    gHospitalBedOwner[prop]=playerid+1;gHospitalBed[playerid]=prop+1;gHospitalLastValid[playerid]=false;
    SetPlayerPos(playerid,gHospitalProps[prop][HP_X],gHospitalProps[prop][HP_Y],gHospitalProps[prop][HP_Z]+0.96);
    SetPlayerFacingAngle(playerid,a);
    ApplyAnimation(playerid,"BEACH","Lay_Bac_Loop",4.1,true,true,true,true,0,SYNC_ALL);
    return BetaNotice(playerid,"Yataktan kalkmak icin grup kontrolu (G/H).");
}
stock HospitalKey(playerid)
{
    if(!HospitalInside(playerid))return 0;
    if(gHospitalBed[playerid])
    {
        if(MedicalBlocked(playerid))return BetaNotice(playerid,"Yaraliyken kalkamazsin.");
        if(!AdminIdle(playerid))return 1;
        return HospitalBedRelease(playerid,true);
    }
    if(!AdminIdle(playerid)||MedicalCarryActive(playerid))return 0;
    new bed=-1,door=-1,Float:bd=2.56,Float:dd=6.25;
    for(new n;n<sizeof gHospitalBedIndices;n++){new p=gHospitalBedIndices[n];new Float:d=HospitalPropDistance(playerid,p);if(d<bd){bed=p;bd=d;}}
    for(new n;n<sizeof gHospitalDoorIndices;n++)
    {
        new p=gHospitalDoorIndices[n];
        if(gHospitalDoorRank[p]&&BetaMedicOn(playerid)&&gFacRank[playerid]>=gHospitalDoorRank[p])
        {
            new Float:d=HospitalPropDistance(playerid,p),pair=gHospitalDoorPair[p];
            if(pair>=0){new Float:e=HospitalPropDistance(playerid,pair);if(e<d)d=e;}
            if(d<dd){door=p;dd=d;}
        }
    }
    if(door>=0&&(bed<0||dd<bd))return HospitalDoorToggle(playerid,door);
    if(bed>=0)return HospitalBedLie(playerid,bed);
    return 0;
}
stock HospitalRingsClear(playerid,bool:destroy)
{
    for(new i;i<2;i++)if(gHospitalRing[playerid][i])
    {
        if(destroy)DestroyPlayerObject(playerid,gHospitalRing[playerid][i]-1);
        gHospitalRing[playerid][i]=0;
    }
    gHospitalRingRevision[playerid]=0;return 1;
}
