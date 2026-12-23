// All Saints interior: Pillbox map by balthazar. Only account administrators can place service points.
// Existing exterior treatment, ambulance storage, treatment records and character data stay intact.
#include <savana_hospital_models>
#define HOSPITAL_POINT_COUNT (10)
#define HOSPITAL_ENTRY (0)
#define HOSPITAL_EXIT (1)
#define HOSPITAL_DUTY (2)
#define HOSPITAL_FIRST_EQUIPMENT (3)
#define HOSPITAL_SPAWN_X (1258.0)
#define HOSPITAL_SPAWN_Y (-1283.4)
#define HOSPITAL_SPAWN_Z (1061.05)
new bool:gHospitalReady;
new gHospitalGuardTick[MAX_PLAYERS];
new bool:gHospitalPointActive[HOSPITAL_POINT_COUNT];
new Float:gHospitalPointPos[HOSPITAL_POINT_COUNT][4];
new gHospitalPointPickup[HOSPITAL_POINT_COUNT],gHospitalPointLabel[HOSPITAL_POINT_COUNT];
new const gHospitalPointTitle[HOSPITAL_POINT_COUNT][]={"All Saints - Hastane girisi","Hastane cikisi","EMS - Mesai baslat / bitir","EMS - Bandaj","EMS - Tibbi canta","EMS - Turnike","EMS - Atel","EMS - Oksijen","EMS - Defibrilator","EMS - Sedye"};

stock bool:HospitalPosition(world,interior,Float:x,Float:y,Float:z)
{
    return gHospitalReady&&world==HOSPITAL_WORLD&&interior==0&&x>=1232.5&&x<=1276.5&&y>=-1326.0&&y<=-1268.5&&z>=1059.75&&z<=1064.8;
}
stock bool:HospitalClientReady(playerid){return gHospitalReady&&IsPlayerConnected(playerid);}
stock bool:HospitalEnsurePlayerMap(playerid){return HospitalClientReady(playerid)&&HospitalBuildMap(playerid);}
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
    if(index==HOSPITAL_ENTRY)
    {
        if(!PositionValid(x,y,z,a,0,0))return false;
        new Float:dx=x-gMedMarker[0],Float:dy=y-gMedMarker[1],Float:dz=z-gMedMarker[2];
        new Float:d=dx*dx+dy*dy+dz*dz;
        // Keep the old public NPC treatment marker independently usable.
        return d>=25.0&&d<=6400.0;
    }
    return x>=1233.0&&x<=1276.0&&y>=-1325.5&&y<=-1269.0&&z>=1060.5&&z<=1061.7;
}
stock bool:HospitalPointVisual(index,const Float:p[4],&pickup,&label)
{
    new title[100];format(title,sizeof title,"%s\nY - Etkilesim",gHospitalPointTitle[index]);
    return MapEditMakeVisual(1239,p[0],p[1],p[2]-0.45,p[2]+0.42,title,0x8CD3CFFF,5.0,index==HOSPITAL_ENTRY?0:HOSPITAL_WORLD,pickup,label);
}
stock HospitalClearPoint(index)
{
    MapEditClearVisual(gHospitalPointPickup[index],gHospitalPointLabel[index]);gHospitalPointActive[index]=false;return 1;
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
    for(new i;i<MAX_PLAYERS;i++)if(gHospitalMapLoaded[i])HospitalResetMap(i,IsPlayerConnected(i));
    gHospitalReady=false;return 1;
}
stock bool:HospitalStart()
{
    if(!DatabaseReady()||!fexist("hospital_map.enabled"))return false;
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
    gHospitalReady=true;return true;
}
stock bool:HospitalNearPoint(playerid,index,Float:radius=1.6)
{
    if(!HospitalClientReady(playerid)||!AdminTarget(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerInterior(playerid)!=0||index<0||index>=HOSPITAL_POINT_COUNT||!gHospitalPointActive[index]||GetPlayerVirtualWorld(playerid)!=(index==HOSPITAL_ENTRY?0:HOSPITAL_WORLD))return false;
    return IsPlayerInRangeOfPoint(playerid,radius,gHospitalPointPos[index][0],gHospitalPointPos[index][1],gHospitalPointPos[index][2]);
}
stock bool:HospitalDutyNear(playerid)
{
    // Unconfigured or disabled hospital keeps the v0.56 exterior duty fallback.
    if(!gHospitalReady||!gHospitalPointActive[HOSPITAL_DUTY])return MedicalNear(playerid)!=0;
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
    SetPlayerVirtualWorld(playerid,world);SetPlayerInterior(playerid,0);
    SetPlayerPos(playerid,x,y,z);SetPlayerFacingAngle(playerid,a);SetCameraBehindPlayer(playerid);
    PositionRemember(playerid,x,y,z,a,world,0);PositionSave(playerid);TransitionBegin(playerid);
    if(world!=HOSPITAL_WORLD&&gHospitalMapLoaded[playerid])HospitalResetMap(playerid,true);
    return 1;
}
stock HospitalEnter(playerid)
{
    if(!HospitalClientReady(playerid))return BetaNotice(playerid,"Hastane henuz hazir degil.");
    if(!AdminIdle(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||MedicalCarryActive(playerid))return BetaNotice(playerid,"Once acik islemleri kapat ve yaya ol.");
    return HospitalMovePlayer(playerid,HOSPITAL_WORLD,HOSPITAL_SPAWN_X,HOSPITAL_SPAWN_Y,HOSPITAL_SPAWN_Z,0.0);
}
stock HospitalExit(playerid)
{
    if(!AdminIdle(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||MedicalCarryActive(playerid))return BetaNotice(playerid,"Once acik islemleri kapat ve yaya ol.");
    new Float:x,Float:y,Float:z,Float:a;HospitalExteriorPosition(x,y,z,a);return HospitalMovePlayer(playerid,0,x,y,z,a);
}
stock HospitalEquipmentTake(playerid,kind)
{
    if(kind<1||kind>EMS_EQUIPMENT||!HospitalNearPoint(playerid,HOSPITAL_FIRST_EQUIPMENT+kind-1)||!gEmsReady||!BetaMedicOn(playerid)||!AdminIdle(playerid))return BetaNotice(playerid,"Ekipman noktasinda ve EMS mesaisinde olmalisin.");
    if(gFacRank[playerid]<(kind==7?1:kind>=5?3:2))return BetaNotice(playerid,"Bu ekipman icin rutben yetersiz.");
    if(gEmsKit[playerid][kind-1]>=gEmsEquipmentMax[kind-1])return BetaNotice(playerid,"Cantanda bu ekipmandan yeterince var.");
    gEmsKit[playerid][kind-1]++;
    return BetaNotice(playerid,"Ekipman cantana alindi.");
}
stock HospitalInteract(playerid)
{
    if(!gHospitalReady||!AdminTarget(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT)return 0;
    if(HospitalNearPoint(playerid,HOSPITAL_ENTRY))return HospitalEnter(playerid);
    if(HospitalNearPoint(playerid,HOSPITAL_EXIT))return HospitalExit(playerid);
    if(HospitalNearPoint(playerid,HOSPITAL_DUTY))return BetaEMS(playerid,2,0);
    for(new i=1;i<=EMS_EQUIPMENT;i++)if(HospitalNearPoint(playerid,HOSPITAL_FIRST_EQUIPMENT+i-1))return HospitalEquipmentTake(playerid,i);
    return 0;
}
stock HospitalPlace(playerid,index)
{
    if(!HospitalClientReady(playerid)||AdminLevel(playerid)!=ADMIN_OWNER||!AdminIdle(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT)return AdminNotice(playerid,"Hastane hazir, kurucu yetkisi ve yaya olman gerekli.");
    if(GetPlayerInterior(playerid)!=0||GetPlayerVirtualWorld(playerid)!=(index==HOSPITAL_ENTRY?0:HOSPITAL_WORLD))return AdminNotice(playerid,"Noktanin ait oldugu hastane alaninda dur.");
    new Float:p[4];GetPlayerPos(playerid,p[0],p[1],p[2]);GetPlayerFacingAngle(playerid,p[3]);
    if(!HospitalPointPositionValid(index,p[0],p[1],p[2],p[3]))return AdminNotice(playerid,"Konum gecersiz. Giris eski tedavi markerindan 5-80 m uzakta, digerleri hastane zemininde olmali.");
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
    else if(!strcmp(cmd,"/emsmesaiekle",true))op=4;
    else if(!strcmp(cmd,"/emsekipmanekle",true))op=5;
    else if(!strcmp(cmd,"/emsnoktalar",true))op=6;
    else if(!strcmp(cmd,"/emsnoktasil",true))op=7;
    else return 0;
    if(!gHospitalReady||AdminLevel(playerid)!=ADMIN_OWNER||!AdminIdle(playerid))return AdminNotice(playerid,"Hastane hazir, kurucu yetkisi ve bos menu gerekli.");
    if(op==5||op==7)
    {
        if(!AdminArg(cmdtext,cursor,arg,sizeof arg)||!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,op==5?"/emsekipmanekle [1-7]":"/emsnoktasil [mesai veya 1-7]");
        if(op==7&&!strcmp(arg,"mesai",true))return HospitalRemovePoint(playerid,HOSPITAL_DUTY);
        new id=AdminNumber(arg,EMS_EQUIPMENT);if(id<1)return AdminNotice(playerid,"Ekipman 1-7 olmali.");
        return op==5?HospitalPlace(playerid,HOSPITAL_FIRST_EQUIPMENT+id-1):HospitalRemovePoint(playerid,HOSPITAL_FIRST_EQUIPMENT+id-1);
    }
    if(!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"Bu komut parametre almaz.");
    switch(op)
    {
        case 1: {if(GetPlayerVirtualWorld(playerid)==HOSPITAL_WORLD)return HospitalExit(playerid);if(GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return AdminNotice(playerid,"Once dis mekana cik.");return HospitalEnter(playerid);}
        case 2:return HospitalPlace(playerid,HOSPITAL_ENTRY);
        case 3:return HospitalPlace(playerid,HOSPITAL_EXIT);
        case 4:return HospitalPlace(playerid,HOSPITAL_DUTY);
        case 6:
        {
            for(new i;i<HOSPITAL_POINT_COUNT;i++)SendClientMessage(playerid,COLOR_INFO,"%s | %s",gHospitalPointTitle[i],gHospitalPointActive[i]?"Kayitli":"Bos");
            return 1;
        }
    }
    return 1;
}
stock HospitalPlayerReset(playerid){HospitalResetMap(playerid,false);gHospitalGuardTick[playerid]=0;return 1;}
stock HospitalGuard(playerid)
{
    if(GetPlayerVirtualWorld(playerid)!=HOSPITAL_WORLD)
    {
        if(gHospitalMapLoaded[playerid])HospitalResetMap(playerid,true);
        return 1;
    }
    if(!CharacterReady(playerid))return 1;
    if(!HospitalEnsurePlayerMap(playerid))
    {
        new Float:ex,Float:ey,Float:ez,Float:ea;HospitalExteriorPosition(ex,ey,ez,ea);
        return HospitalMovePlayer(playerid,0,ex,ey,ez,ea);
    }
    if(MedicalBlocked(playerid)||TransitionActive(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT)return 1;
    new now=GetTickCount();if(gHospitalGuardTick[playerid]&&now-gHospitalGuardTick[playerid]<750)return 1;gHospitalGuardTick[playerid]=now;
    new Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
    if(!HospitalPosition(HOSPITAL_WORLD,GetPlayerInterior(playerid),x,y,z))return HospitalMovePlayer(playerid,HOSPITAL_WORLD,HOSPITAL_SPAWN_X,HOSPITAL_SPAWN_Y,HOSPITAL_SPAWN_Z,0.0);
    return 1;
}
