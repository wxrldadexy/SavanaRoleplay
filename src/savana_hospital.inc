// All Saints interior: Pillbox map by balthazar. Only account administrators can place service points.
// Existing exterior treatment, ambulance storage, treatment records and character data stay intact.
#include <savana_hospital_models>
#include <savana_hospital_interactions>
#define HOSPITAL_POINT_COUNT (3)
#define HOSPITAL_ENTRY (0)
#define HOSPITAL_EXIT (1)
#define HOSPITAL_DUTY (2)
#define HOSPITAL_SPAWN_X (1266.3938)
#define HOSPITAL_SPAWN_Y (-1291.5040)
#define HOSPITAL_SPAWN_Z (1061.1450)
#define HOSPITAL_SPAWN_A (88.2589)
new bool:gHospitalReady;
new gHospitalGuardTick[MAX_PLAYERS];
new bool:gHospitalPointActive[HOSPITAL_POINT_COUNT];
new Float:gHospitalPointPos[HOSPITAL_POINT_COUNT][4];
new gHospitalPointPickup[HOSPITAL_POINT_COUNT],gHospitalPointLabel[HOSPITAL_POINT_COUNT];
new const gHospitalPointTitle[HOSPITAL_POINT_COUNT][]={"All Saints - Hastane girisi","Hastane cikisi","EMS - Personel islemleri"};

stock bool:HospitalPosition(world,interior,Float:x,Float:y,Float:z)
{
    return gHospitalReady&&world==HOSPITAL_WORLD&&interior==0&&x>=1232.5&&x<=1276.5&&y>=-1326.0&&y<=-1268.5&&z>=1059.75&&z<=1064.8;
}
stock bool:HospitalClientReady(playerid){return gHospitalReady&&IsPlayerConnected(playerid);}
stock HospitalRingsSync(playerid)
{
    if(!gHospitalMapLoaded[playerid]||gHospitalRingRevision[playerid]==gHospitalMarkerRevision)return 1;
    HospitalRingsClear(playerid,true);gHospitalRingRevision[playerid]=gHospitalMarkerRevision;
    if(!gHospitalRingReady||!gHospitalPointActive[HOSPITAL_DUTY])return 1;
    new objectid=CreatePlayerObject(playerid,HOSPITAL_RING_DUTY,gHospitalPointPos[HOSPITAL_DUTY][0],gHospitalPointPos[HOSPITAL_DUTY][1],gHospitalPointPos[HOSPITAL_DUTY][2]-0.95,0.0,0.0,0.0,35.0);
    if(objectid!=INVALID_OBJECT_ID)gHospitalRing[playerid]=objectid+1;
    return 1;
}
stock bool:HospitalEnsurePlayerMap(playerid)
{
    if(!HospitalClientReady(playerid))return false;
    new bool:loaded=gHospitalMapLoaded[playerid];
    if(!HospitalBuildMap(playerid))return false;
    if(!loaded)HospitalDoorSync(playerid);
    HospitalRingsSync(playerid);return true;
}
stock HospitalExteriorPosition(&Float:x,&Float:y,&Float:z,&Float:a)
{
    if(gHospitalPointActive[HOSPITAL_ENTRY])
    {x=gHospitalPointPos[HOSPITAL_ENTRY][0];y=gHospitalPointPos[HOSPITAL_ENTRY][1];z=gHospitalPointPos[HOSPITAL_ENTRY][2];a=gHospitalPointPos[HOSPITAL_ENTRY][3];}
    else {x=gMedMarker[0];y=gMedMarker[1];z=gMedMarker[2];a=90.0;}
    return 1;
}
stock bool:HospitalPointPositionValid(index,Float:x,Float:y,Float:z,Float:a)
{
    if(index<0||index>=HOSPITAL_POINT_COUNT||!(a>=0.0&&a<=360.0))return false;
    if(index==HOSPITAL_ENTRY)return PositionValid(x,y,z,a,0,0);
    return x>=1233.0&&x<=1276.0&&y>=-1325.5&&y<=-1269.0&&z>=1060.5&&z<=1061.7;
}
stock bool:HospitalPointVisual(index,const Float:p[4],&pickup,&label)
{
    if(index==HOSPITAL_EXIT){pickup=0;label=0;return true;}
    new title[100];format(title,sizeof title,"%s\nY - Etkilesim",gHospitalPointTitle[index]);
    if(index==HOSPITAL_DUTY)
    {
        new Text3D:l=Create3DTextLabel(title,0x50DC87FF,p[0],p[1],p[2]+0.2,5.0,HOSPITAL_WORLD,true);
        if(l==Text3D:INVALID_3DTEXT_ID)return false;
        pickup=0;label=_:l+1;return true;
    }
    return MapEditMakeVisual(1239,p[0],p[1],p[2]-0.45,p[2]+0.42,title,0x8CD3CFFF,5.0,index==HOSPITAL_ENTRY?0:HOSPITAL_WORLD,pickup,label);
}
stock HospitalClearPoint(index)
{
    MapEditClearVisual(gHospitalPointPickup[index],gHospitalPointLabel[index]);gHospitalPointActive[index]=false;gHospitalMarkerRevision++;return 1;
}
stock HospitalAssignPoint(index,const Float:p[4],pickup,label)
{
    HospitalClearPoint(index);
    for(new i;i<4;i++)gHospitalPointPos[index][i]=p[i];
    gHospitalPointPickup[index]=pickup;gHospitalPointLabel[index]=label;gHospitalPointActive[index]=true;return 1;
}
stock bool:HospitalDefaultExit()
{
    new Float:p[4]={1258.0,-1285.5,1061.05,180.0},pickup,label;
    if(!HospitalPointVisual(HOSPITAL_EXIT,p,pickup,label))return false;
    HospitalAssignPoint(HOSPITAL_EXIT,p,pickup,label);return true;
}
stock HospitalStop()
{
    for(new i;i<HOSPITAL_POINT_COUNT;i++)HospitalClearPoint(i);
    for(new i;i<MAX_PLAYERS;i++)if(gHospitalMapLoaded[i]){HospitalRingsClear(i,IsPlayerConnected(i));HospitalResetMap(i,IsPlayerConnected(i));}
    gHospitalReady=false;return 1;
}
stock bool:HospitalStart()
{
    if(!DatabaseReady()||!fexist("hospital_map.enabled"))return false;
    // Register original ring art globally before any clients connect.
    gHospitalRingReady=AddSimpleModel(-1,1239,HOSPITAL_RING_DUTY,"sv_ems_duty.dff","sv_ems_markers.txd");
    if(!HospitalDoorLoad())return false;
    // Native models are created for each player entering the hospital, not globally.
    if(!HospitalDefaultExit()){HospitalStop();return false;}
    new Cache:r=mysql_query(gDB,"SELECT point_id,x,y,z,angle FROM hospital_points ORDER BY point_id");
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0||cache_num_rows()>HOSPITAL_POINT_COUNT)
    {if(r!=MYSQL_INVALID_CACHE)cache_delete(r);HospitalStop();return false;}
    new bool:ok=true;
    for(new row,rows=cache_num_rows();row<rows;row++)
    {
        new index,Float:p[4],pickup,label;
        cache_get_value_name_int(row,"point_id",index);cache_get_value_name_float(row,"x",p[0]);cache_get_value_name_float(row,"y",p[1]);cache_get_value_name_float(row,"z",p[2]);cache_get_value_name_float(row,"angle",p[3]);
        if(!HospitalPointPositionValid(index,p[0],p[1],p[2],p[3])){printf("[SAVANA][HOSPITAL] invalid point=%d skipped",index);continue;}
        if(!HospitalPointVisual(index,p,pickup,label)){ok=false;break;}
        HospitalAssignPoint(index,p,pickup,label);
    }
    cache_delete(r);
    if(!ok){HospitalStop();return false;}
    if(!gHospitalPointActive[HOSPITAL_ENTRY])
    {
        new Float:p[4],pickup,label;p[0]=gMedMarker[0];p[1]=gMedMarker[1];p[2]=gMedMarker[2];p[3]=90.0;
        if(!HospitalPointVisual(HOSPITAL_ENTRY,p,pickup,label)){HospitalStop();return false;}
        HospitalAssignPoint(HOSPITAL_ENTRY,p,pickup,label);
    }
    printf("[SAVANA][HOSPITAL] ring artwork=%d",_:gHospitalRingReady);
    gHospitalReady=true;MedicalMarkerInterior();return true;
}
stock bool:HospitalNearPoint(playerid,index,Float:radius=1.6)
{
    if(!HospitalClientReady(playerid)||!AdminTarget(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerInterior(playerid)!=0||index<0||index>=HOSPITAL_POINT_COUNT||!gHospitalPointActive[index]||GetPlayerVirtualWorld(playerid)!=(index==HOSPITAL_ENTRY?0:HOSPITAL_WORLD))return false;
    return IsPlayerInRangeOfPoint(playerid,radius,gHospitalPointPos[index][0],gHospitalPointPos[index][1],gHospitalPointPos[index][2]);
}
stock bool:HospitalDutyNear(playerid)
{
    // Only a disabled hospital retains the exterior duty fallback.
    if(!gHospitalReady)return MedicalNear(playerid)!=0;
    return HospitalNearPoint(playerid,HOSPITAL_DUTY);
}
stock bool:HospitalTreatmentArea(playerid)
{
    if(!HospitalClientReady(playerid)||!AdminTarget(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT)return false;
    new Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
    // Treatment near the mapped patient beds and surgery rooms.
    if(!HospitalPosition(GetPlayerVirtualWorld(playerid),GetPlayerInterior(playerid),x,y,z))return false;
    for(new i;i<HOSPITAL_MODEL_COUNT;i++)if(gHospitalProps[i][HP_MODEL]==1997)
    {
        new Float:dx=x-gHospitalProps[i][HP_X],Float:dy=y-gHospitalProps[i][HP_Y];
        if(dx*dx+dy*dy<=16.0)return true;
    }
    return false;
}
stock HospitalMovePlayer(playerid,world,Float:x,Float:y,Float:z,Float:a)
{
    if(world==HOSPITAL_WORLD&&!HospitalEnsurePlayerMap(playerid))return BetaNotice(playerid,"Hastane objeleri yuklenemedi. Tekrar dene.");
    gHospitalLastValid[playerid]=false;SetPlayerVirtualWorld(playerid,world);SetPlayerInterior(playerid,0);
    SetPlayerPos(playerid,x,y,z);SetPlayerFacingAngle(playerid,a);SetCameraBehindPlayer(playerid);
    PositionRemember(playerid,x,y,z,a,world,0);PositionSave(playerid);TransitionBegin(playerid);
    if(world!=HOSPITAL_WORLD&&gHospitalMapLoaded[playerid]){HospitalBedRelease(playerid,false);HospitalRingsClear(playerid,true);HospitalResetMap(playerid,true);}
    return 1;
}
stock HospitalEnter(playerid)
{
    if(!HospitalClientReady(playerid))return BetaNotice(playerid,"Hastane henuz hazir degil.");
    if(!AdminIdle(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||MedicalCarryActive(playerid)||gHospitalBed[playerid])return BetaNotice(playerid,"Once acik islemleri kapat ve yaya ol.");
    return HospitalMovePlayer(playerid,HOSPITAL_WORLD,HOSPITAL_SPAWN_X,HOSPITAL_SPAWN_Y,HOSPITAL_SPAWN_Z,HOSPITAL_SPAWN_A);
}
stock HospitalExit(playerid)
{
    if(!AdminIdle(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||MedicalCarryActive(playerid)||gHospitalBed[playerid])return BetaNotice(playerid,"Once acik islemleri kapat ve yaya ol.");
    new Float:x,Float:y,Float:z,Float:a;HospitalExteriorPosition(x,y,z,a);return HospitalMovePlayer(playerid,0,x,y,z,a);
}
stock bool:HospitalDepotNear(playerid)
{
    return gEmsReady&&BetaMedicOn(playerid)&&HospitalNearPoint(playerid,HOSPITAL_DUTY)&&!gHospitalBed[playerid];
}
stock bool:HospitalDepotItem(item)
{
    return item==_:INV_BANDAGE||item==_:INV_MEDBAG||item==_:INV_PEPPER;
}
stock HospitalDepotTransfer(playerid,id,item,amount,direction)
{
    if(id!=1||gInvStorageKind[playerid]!=3||gInvStorageId[playerid]!=1||!HospitalDepotNear(playerid)||!HospitalDepotItem(item)||amount<1||amount>100||(direction!=1&&direction!=2))
    {SavanaCefSnapshot(playerid);return InvNotice(playerid,"EMS deposuna erisim yok.");}
    if(gItemAnimTimer[playerid])return InvNotice(playerid,"Esya hareketi tamamlanana kadar bekleyin.");
    if(!InvSQL("START TRANSACTION"))return InvNotice(playerid,"Veritabani mesgul.");
    if(!InvSeedSync(playerid)||!InvReadRows(playerid,true))
        return InvStorageResult(playerid,false,"Depo islemi basarisiz.");
    new delta=direction==2?amount:-amount;
    if(gInvQuantity[playerid][item]+delta<0||gInvQuantity[playerid][item]+delta>100||(direction==2&&InvWeight(playerid)+amount*gInvGrams[item]>INV_CAPACITY))
        return InvStorageResult(playerid,false,"Depo islemi basarisiz.");
    if(!InvAdjust(playerid,item,delta)||!InvSQL("COMMIT"))
        return InvStorageResult(playerid,false,"Depo islemi basarisiz.");
    return InvStorageResult(playerid,true,direction==2?"Ekipman envantere alindi.":"Ekipman depoya birakildi.");
}
stock bool:HospitalMenuValid(playerid)
{
    return gEmsReady&&HospitalNearPoint(playerid,HOSPITAL_DUTY)&&BetaMedicalMember(playerid)&&!gHospitalBed[playerid]&&!MedicalBlocked(playerid)&&!LawRestricted(playerid)&&!JobActive(playerid)&&!ExamActive(playerid)&&!MedicalCarryActive(playerid);
}
stock HospitalMenuSnapshot(playerid)
{
    if(!HospitalMenuValid(playerid))return SavanaCefClose(playerid);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:hospital",CEF_INT(BetaMedicalDuty(playerid)?1:0));
    return 1;
}
stock HospitalMenuOpen(playerid)
{
    if(!HospitalMenuValid(playerid)||!AdminIdle(playerid))return BetaNotice(playerid,"Personel islemleri icin EMS uyeligi gerekli.");
    return SavanaCefOpenMode(playerid,HOSPITAL_MENU_MODE);
}
public SavanaCefHospitalEvent(playerid,browserid,action)
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=HOSPITAL_MENU_MODE)return 1;
    if(action<1||action>3)return 1;
    new bool:onDuty=BetaMedicalDuty(playerid);
    if((action==1&&onDuty)||(action!=1&&!onDuty))return HospitalMenuSnapshot(playerid);
    SavanaCefClose(playerid);
    if(!HospitalMenuValid(playerid)||!AdminIdle(playerid))return 1;
    if(action==3)
    {
        if(!HospitalDepotNear(playerid))return BetaNotice(playerid,"Depo icin EMS mesaisi gerekli.");
        return InvOpen(playerid);
    }
    BetaEMS(playerid,2,0);
    if(HospitalMenuValid(playerid)&&AdminIdle(playerid))return HospitalMenuOpen(playerid);
    return 1;
}
stock HospitalInteract(playerid)
{
    if(!gHospitalReady||!AdminTarget(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT)return 0;
    if(gHospitalBed[playerid])return HospitalKey(playerid);
    if(HospitalNearPoint(playerid,HOSPITAL_ENTRY))return HospitalEnter(playerid);
    if(HospitalNearPoint(playerid,HOSPITAL_EXIT))return HospitalExit(playerid);
    if(HospitalNearPoint(playerid,HOSPITAL_DUTY)&&BetaMedicalMember(playerid))return HospitalMenuOpen(playerid);
    return 0;
}
stock HospitalPlace(playerid,index)
{
    if(!HospitalClientReady(playerid)||AdminLevel(playerid)!=ADMIN_OWNER||!AdminIdle(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT)return AdminNotice(playerid,"Hastane hazir, kurucu yetkisi ve yaya olman gerekli.");
    if(GetPlayerInterior(playerid)!=0||GetPlayerVirtualWorld(playerid)!=(index==HOSPITAL_ENTRY?0:HOSPITAL_WORLD))return AdminNotice(playerid,"Noktanin ait oldugu hastane alaninda dur.");
    new Float:p[4];GetPlayerPos(playerid,p[0],p[1],p[2]);GetPlayerFacingAngle(playerid,p[3]);
    if(!HospitalPointPositionValid(index,p[0],p[1],p[2],p[3]))return AdminNotice(playerid,"Konum gecersiz. Giris dis mekanda, diger noktalar hastane zemininde olmali.");
    for(new i;i<HOSPITAL_POINT_COUNT;i++)if(i!=index&&gHospitalPointActive[i]&&(i==HOSPITAL_ENTRY)==(index==HOSPITAL_ENTRY))
    {
        new Float:dx=p[0]-gHospitalPointPos[i][0],Float:dy=p[1]-gHospitalPointPos[i][1],Float:dz=p[2]-gHospitalPointPos[i][2];
        if(dx*dx+dy*dy+dz*dz<10.24)return AdminNotice(playerid,"Noktalar arasinda en az 3.2 metre birak.");
    }
    new pickup,label,q[384];
    if(!HospitalPointVisual(index,p,pickup,label))return AdminNotice(playerid,"Marker olusturulamadi.");
    if(!InvSQL("START TRANSACTION")){MapEditClearVisual(pickup,label);return AdminNotice(playerid,"Veritabani mesgul.");}
    mysql_format(gDB,q,sizeof q,"INSERT INTO hospital_points(point_id,x,y,z,angle) VALUES(%d,%f,%f,%f,%f) ON DUPLICATE KEY UPDATE x=VALUES(x),y=VALUES(y),z=VALUES(z),angle=VALUES(angle)",index,p[0],p[1],p[2],p[3]);
    if(!InvSQL(q)||!AdminAudit(playerid,playerid,"hospital_point_set",index,0)||!InvSQL("COMMIT"))
    {MapEditClearVisual(pickup,label);return AdminRollback(playerid,"Nokta kaydedilemedi.");}
    HospitalAssignPoint(index,p,pickup,label);return AdminNotice(playerid,"Hastane noktasi kaydedildi. Oyuncular Y ile kullanabilir.");
}
stock HospitalRemovePoint(playerid,index)
{
    if(!gHospitalReady||AdminLevel(playerid)!=ADMIN_OWNER||!AdminIdle(playerid)||index<2||index>=HOSPITAL_POINT_COUNT)return AdminNotice(playerid,"Kurucu yetkisi ve gecerli nokta gerekli.");
    if(!gHospitalPointActive[index])return AdminNotice(playerid,"Bu nokta henuz yerlestirilmedi.");
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"Veritabani mesgul.");
    new q[150];mysql_format(gDB,q,sizeof q,"DELETE FROM hospital_points WHERE point_id=%d",index);
    if(!InvSQL(q,1)||!AdminAudit(playerid,playerid,"hospital_point_remove",index,0)||!InvSQL("COMMIT"))return AdminRollback(playerid,"Nokta silinemedi.");
    HospitalClearPoint(index);return AdminNotice(playerid,"Nokta silindi.");
}
stock HospitalCommand(playerid,const cmdtext[])
{
    new cursor,cmd[32],arg[16],op;
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/hastaneincele",true))op=1;
    else if(!strcmp(cmd,"/hastanegirisayarla",true))op=2;
    else if(!strcmp(cmd,"/hastanecikisayarla",true))op=3;
    else if(!strcmp(cmd,"/mdekle",true))op=4;
    else if(!strcmp(cmd,"/mdsil",true))op=5;
    else if(!strcmp(cmd,"/emskapiekle",true))op=8;
    else if(!strcmp(cmd,"/emskapiduzenle",true))op=9;
    else if(!strcmp(cmd,"/emskapisil",true))op=10;
    else if(!strcmp(cmd,"/hastaneetkilesim",true))return HospitalKey(playerid);
    else if(!strcmp(cmd,"/emsnoktalar",true))op=6;
    else if(!strcmp(cmd,"/emsnoktasil",true))op=7;
    else return 0;
    if(!gHospitalReady||AdminLevel(playerid)!=ADMIN_OWNER||!AdminIdle(playerid))return AdminNotice(playerid,"Hastane hazir, kurucu yetkisi ve bos menu gerekli.");
    if(op==7)
    {
        if(!AdminArg(cmdtext,cursor,arg,sizeof arg)||!AdminEnd(cmdtext,cursor)||strcmp(arg,"personel",true))return AdminNotice(playerid,"/mdsil veya /emsnoktasil personel");
        return HospitalRemovePoint(playerid,HOSPITAL_DUTY);
    }
    if(!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"Bu komut parametre almaz.");
    switch(op)
    {
        case 1: {if(GetPlayerVirtualWorld(playerid)==HOSPITAL_WORLD)return HospitalExit(playerid);if(GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return AdminNotice(playerid,"Once dis mekana cik.");return HospitalEnter(playerid);}
        case 2:return HospitalPlace(playerid,HOSPITAL_ENTRY);
        case 3:return HospitalPlace(playerid,HOSPITAL_EXIT);
        case 4:return HospitalPlace(playerid,HOSPITAL_DUTY);
        case 5:return HospitalRemovePoint(playerid,HOSPITAL_DUTY);
        case 8,9,10:return HospitalDoorChoose(playerid,op-7);
        case 6:
        {
            for(new i;i<HOSPITAL_POINT_COUNT;i++)SendClientMessage(playerid,COLOR_INFO,"%s | %s",gHospitalPointTitle[i],gHospitalPointActive[i]?"Kayitli":"Bos");
            return 1;
        }
    }
    return 1;
}
stock HospitalPlayerReset(playerid)
{
    HospitalBedRelease(playerid,false);HospitalRingsClear(playerid,false);HospitalResetMap(playerid,false);
    gHospitalGuardTick[playerid]=0;gHospitalDoorSelect[playerid]=0;gHospitalDoorChoice[playerid]=0;gHospitalLastValid[playerid]=false;return 1;
}
stock HospitalGuard(playerid)
{
    if(GetPlayerVirtualWorld(playerid)!=HOSPITAL_WORLD)
    {
        if(gCefMode[playerid]==HOSPITAL_MENU_MODE)SavanaCefClose(playerid);
        if(gHospitalMapLoaded[playerid]){HospitalBedRelease(playerid,false);HospitalRingsClear(playerid,true);HospitalResetMap(playerid,true);}
        gHospitalLastValid[playerid]=false;
        return 1;
    }
    if(!CharacterReady(playerid))return 1;
    if(gCefMode[playerid]==HOSPITAL_MENU_MODE&&!HospitalMenuValid(playerid))SavanaCefClose(playerid);
    if(!HospitalEnsurePlayerMap(playerid))
    {
        new Float:ex,Float:ey,Float:ez,Float:ea;HospitalExteriorPosition(ex,ey,ez,ea);
        return HospitalMovePlayer(playerid,0,ex,ey,ez,ea);
    }
    if(gHospitalBed[playerid])
    {
        if(!MedicalBlocked(playerid)&&HospitalPropDistance(playerid,gHospitalBed[playerid]-1)>3.0){HospitalBedRelease(playerid,false);ClearAnimations(playerid,SYNC_ALL);}
    }
    else HospitalDoorBarrier(playerid);
    if(MedicalBlocked(playerid)||TransitionActive(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT)return 1;
    new now=GetTickCount();if(gHospitalGuardTick[playerid]&&now-gHospitalGuardTick[playerid]<750)return 1;gHospitalGuardTick[playerid]=now;
    new Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
    if(!HospitalPosition(HOSPITAL_WORLD,GetPlayerInterior(playerid),x,y,z))return HospitalMovePlayer(playerid,HOSPITAL_WORLD,HOSPITAL_SPAWN_X,HOSPITAL_SPAWN_Y,HOSPITAL_SPAWN_Z,HOSPITAL_SPAWN_A);
    return 1;
}
