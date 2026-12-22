// v0.15-v0.17: in-game licensed equipment, practical driving exam, service interaction.
// All inventory/wallet changes are committed before publishing game or CEF state.
#define WEAPON_LICENSE_PRICE (750)
#define EXAM_PRICE (500)
#define EXAM_SPEED (80)
#define AMMU_WORLD (730000)
#define AMMU_INTERIOR (1)
#define AMMU_X (286.15)
#define AMMU_Y (-40.64)
#define AMMU_Z (1001.52)
#define AMMU_COUNTER_Y (-38.3363)
#define AMMU_COUNTER_X (295.8035)
#define BAT_PRICE (150)
#define EXAM_X (1219.1810)
#define EXAM_Y (-1812.0679)
#define EXAM_Z (16.5938)
#define WEAPON_SHOP_X (1368.0)
#define WEAPON_SHOP_Y (-1278.0)
#define WEAPON_SHOP_Z (13.55)
#define AMMO_PRICE (5)
new const gServiceModels[]={22,25,28};
new const gServicePrices[]={3000,5500,7000};
new gServiceKind[MAX_PLAYERS],gServiceRevision[MAX_PLAYERS];
new bool:gNativeBat[MAX_PLAYERS],bool:gExamStarted[MAX_PLAYERS];
new gEquippedWeapon[MAX_PLAYERS],gEquippedAmmo[MAX_PLAYERS],gLoadedAmmo[MAX_PLAYERS];
#define EXAM_FLEET (4)
new gExamFleet[EXAM_FLEET];
new gExamVehicle[MAX_PLAYERS],gExamPoint[MAX_PLAYERS],gExamUntil[MAX_PLAYERS],gExamFast[MAX_PLAYERS],gExamGeneration[MAX_PLAYERS];
// Public Los Santos streets; return to the course on the final checkpoint.
// Coordinates use road-level Z and require a live route driving check before production.
#define EXAM_CAR_X (1210.0)
#define EXAM_CAR_Y (-1828.5)
#define EXAM_CAR_Z (13.5)
new const Float:gExamRoute[][3]={
    {1210.0,-1846.0,13.5},{1289.0,-1846.0,13.5},{1350.0,-1846.0,13.5},
    {1358.0,-1719.0,13.5},{1358.0,-1667.0,13.5},{1260.0,-1667.0,13.5},
    {1198.0,-1709.0,13.5},{1198.0,-1818.0,13.5},{1210.0,-1828.5,13.5}
};
stock bool:ExamActive(playerid){return gExamUntil[playerid]>0;}
stock bool:ExamDriving(playerid){return gExamStarted[playerid];}
stock ExamVehicle(playerid){return gExamVehicle[playerid];}
stock ExamCarOwner(vid){for(new i,limit=PlayerSlotLimit();i<limit;i++)if(gExamVehicle[i]==vid&&vid>0)return i;return INVALID_PLAYER_ID;}
stock ExamFleetIndex(vid){for(new i;i<EXAM_FLEET;i++)if(vid>0&&gExamFleet[i]==vid)return i;return -1;}
stock ExamFleetReset(index)
{
    if(index<0||index>=EXAM_FLEET)return 0;
    new vid=gExamFleet[index];if(IsValidVehicle(vid))DestroyVehicle(vid);
    gExamFleet[index]=CreateVehicle(401,EXAM_CAR_X+float(index)*5.0,EXAM_CAR_Y,EXAM_CAR_Z,0.0,1,1,-1);
    if(!IsValidVehicle(gExamFleet[index])){gExamFleet[index]=0;return 0;}
    SetVehicleParamsEx(gExamFleet[index],0,0,0,0,0,0,0);return 1;
}
stock WeaponEquipped(playerid){return gEquippedWeapon[playerid];}
stock WeaponLoaded(playerid){return gLoadedAmmo[playerid];}
stock ServiceNotice(playerid,const message[])
{
    SendClientMessage(playerid,COLOR_INFO,"Savana | %s",message);
    SavanaCefNotice(playerid,message);
    return 1;
}
stock WeaponModelIndex(model)
{
    for(new i;i<sizeof gServiceModels;i++)if(gServiceModels[i]==model)return i;
    return -1;
}
stock bool:WeaponInfo(playerid,&model,&serial)
{
    model=0;serial=0;
    new q[160];mysql_format(gDB,q,sizeof q,"SELECT id,model FROM character_weapons WHERE character_id=%d AND storage_kind=0",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);
    new bool:ok=r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1;
    if(ok){cache_get_value_name_int(0,"id",serial);cache_get_value_name_int(0,"model",model);}
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    return ok&&WeaponModelIndex(model)>=0&&serial>0;
}
stock WeaponClearNative(playerid)
{
    gNativeBat[playerid]=false;gEquippedWeapon[playerid]=0;gEquippedAmmo[playerid]=0;gLoadedAmmo[playerid]=0;
    if(IsPlayerConnected(playerid))ResetPlayerWeapons(playerid);
    return 1;
}
stock WeaponHolster(playerid,bool:emote=false)
{
    if(IsPlayerConnected(playerid)&&GetPlayerWeapon(playerid)!=WEAPON_FIST)
    {
        SetPlayerArmedWeapon(playerid,WEAPON_FIST);
        if(emote)RPChatSend(playerid,RP_ME,"Silahını indirerek güvenli bir konuma alır.",true);
    }
    return 1;
}
stock WeaponRestoreNative(playerid)
{
    WeaponClearNative(playerid);
    if(!CharacterReady(playerid)||MedicalBlocked(playerid))return 1;
    new q[256];mysql_format(gDB,q,sizeof q,"SELECT model,native_ammo FROM character_weapons WHERE character_id=%d AND storage_kind=0",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);
    if(r!=MYSQL_INVALID_CACHE)
    {
        if(cache_num_rows()==1){cache_get_value_name_int(0,"model",gEquippedWeapon[playerid]);cache_get_value_name_int(0,"native_ammo",gEquippedAmmo[playerid]);}
        cache_delete(r);
    }
    if(WeaponModelIndex(gEquippedWeapon[playerid])>=0&&gEquippedAmmo[playerid]>0)
    {GivePlayerWeapon(playerid,WEAPON:gEquippedWeapon[playerid],gEquippedAmmo[playerid]);gLoadedAmmo[playerid]=gEquippedAmmo[playerid];}
    mysql_format(gDB,q,sizeof q,"SELECT character_id FROM character_bats WHERE character_id=%d",gCharId[playerid]);
    r=mysql_query(gDB,q);if(r!=MYSQL_INVALID_CACHE){gNativeBat[playerid]=cache_num_rows()==1;cache_delete(r);}
    if(gNativeBat[playerid])GivePlayerWeapon(playerid,WEAPON:5,1);
    SetPlayerArmedWeapon(playerid,WEAPON_FIST);return 1;
}
stock bool:WeaponNativeAllowed(playerid,WEAPON:weapon)
{
    return weapon==WEAPON_FIST||(_:weapon==5&&gNativeBat[playerid])||(_:weapon==gEquippedWeapon[playerid]&&gEquippedAmmo[playerid]>0);
}
stock WeaponToggle(playerid){return InvNotice(playerid,"Silah secimi GTA silah tekerlegi ile yapilir.");}
stock bool:WeaponSpendShot(playerid,WEAPON:weaponid)
{
    if(!CharacterReady(playerid)||MedicalBlocked(playerid)||gCefOpen[playerid]||ExamActive(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||gEquippedWeapon[playerid]!=_:weaponid||gEquippedAmmo[playerid]<1||LawRestricted(playerid))return false;
    new q[256];mysql_format(gDB,q,sizeof q,"UPDATE character_weapons SET native_ammo=native_ammo-1 WHERE character_id=%d AND storage_kind=0 AND model=%d AND native_ammo=%d AND native_ammo>0",gCharId[playerid],_:weaponid,gEquippedAmmo[playerid]);
    if(!InvSQL(q,1)){WeaponRestoreNative(playerid);return false;}
    gLoadedAmmo[playerid]=--gEquippedAmmo[playerid];
    return true;
}
stock WeaponReload(playerid){return ServiceNotice(playerid,"GTA silah sisteminin kendi sarjor mekanigini kullan.");}
stock bool:AmmuWorld(world,interior){return interior==AMMU_INTERIOR&&world>AMMU_WORLD&&world<=AMMU_WORLD+PUBLIC_SLOT_LIMIT&&PublicPointActive(6,world-AMMU_WORLD-1);}
stock bool:AmmuPosition(world,interior,Float:x,Float:y,Float:z){return AmmuWorld(world,interior)&&floatabs(x-AMMU_X)<20.0&&floatabs(y-AMMU_Y)<25.0&&floatabs(z-AMMU_Z)<4.0;}
stock AmmuMove(playerid,index,bool:inside)
{
    new Float:x,Float:y,Float:z,world,interior;
    if(inside){x=AMMU_X;y=AMMU_Y;z=AMMU_Z;world=AMMU_WORLD+index+1;interior=AMMU_INTERIOR;}
    else{x=gPublicPos[6][index][0];y=gPublicPos[6][index][1];z=gPublicPos[6][index][2];}
    SetPlayerVirtualWorld(playerid,world);SetPlayerInterior(playerid,interior);SetPlayerPos(playerid,x,y,z);
    SetCameraBehindPlayer(playerid);PositionRemember(playerid,x,y,z,0.0,world,interior);TransitionBegin(playerid);return 1;
}
stock bool:ServiceNear(playerid,kind)
{
    if(!CharacterReady(playerid)||MedicalBlocked(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT )return false;
    if(kind==1)return AmmuWorld(GetPlayerVirtualWorld(playerid),GetPlayerInterior(playerid))&&IsPlayerInRangeOfPoint(playerid,3.5,AMMU_COUNTER_X,AMMU_COUNTER_Y,AMMU_Z);
    if(GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return false;
    if(kind==2)return IsPlayerInRangeOfPoint(playerid,3.0,EXAM_X,EXAM_Y,EXAM_Z);
    return false;
}
stock bool:ServiceValid(playerid)
{
    return gServiceKind[playerid]>0&&ServiceNear(playerid,gServiceKind[playerid])&&gBankReady[playerid]&&
        !ExamActive(playerid)&&!AccessoryEditing(playerid)&&!gItemAnimTimer[playerid]&&!gVehTest[playerid]&&!CallMode(playerid)&&
        gInvState[playerid]==INV_CLOSED&&gBankPhase[playerid]==BANK_CLOSED&&!gMarketBiz[playerid]&&!gVehicleMode[playerid];
}
stock ServiceRelease(playerid){gServiceKind[playerid]=0;gServiceRevision[playerid]++;return 1;}
stock ServiceSnapshot(playerid)
{
    if(!ServiceValid(playerid)||!InvSeedSync(playerid)||!InvReadRows(playerid,false))return SavanaCefClose(playerid);
    new data[320];
    gServiceRevision[playerid]++;
    format(data,sizeof data,"{\"kind\":%d,\"rev\":%d,\"cash\":%d,\"license\":%d,\"drive\":%d,\"weapon\":%d,\"ammo\":%d,\"permitPrice\":%d,\"examPrice\":%d,\"bat\":%d,\"batPrice\":%d,\"ammoPrice\":%d,\"prices\":[%d,%d,%d]}",
        gServiceKind[playerid],gServiceRevision[playerid],gBankCash[playerid],gInvQuantity[playerid][_:INV_LICENSE],gInvQuantity[playerid][_:INV_DRIVER],gInvQuantity[playerid][_:INV_WEAPON],gInvQuantity[playerid][_:INV_AMMO],WEAPON_LICENSE_PRICE,EXAM_PRICE,_:gNativeBat[playerid],BAT_PRICE,AMMO_PRICE,gServicePrices[0],gServicePrices[1],gServicePrices[2]);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:service",CEF_STR(data));
    return 1;
}
stock ServiceInteract(playerid)
{
    if(!InvCanOpen(playerid)||!AdminIdle(playerid))return 0;
    new world=GetPlayerVirtualWorld(playerid),interior=GetPlayerInterior(playerid);
    if(AmmuWorld(world,interior)&&IsPlayerInRangeOfPoint(playerid,2.5,AMMU_X,AMMU_Y,AMMU_Z))return AmmuMove(playerid,world-AMMU_WORLD-1,false);
    if(!world&&!interior)for(new i;i<PUBLIC_SLOT_LIMIT;i++)if(PublicPointActive(6,i)&&IsPlayerInRangeOfPoint(playerid,2.2,gPublicPos[6][i][0],gPublicPos[6][i][1],gPublicPos[6][i][2]))return AmmuMove(playerid,i,true);
    new kind=ServiceNear(playerid,1)?1:(ServiceNear(playerid,2)?2:0);
    if(!kind)return 0;
    if(!AdminIdle(playerid)||!gBankReady[playerid]||CallMode(playerid)||ExamActive(playerid))return ServiceNotice(playerid,"Once mevcut islemi bitir.");
    gServiceKind[playerid]=kind;
    // Opening a new modal always closes the previous one; no existing modal is permitted here.
    return SavanaCefOpenMode(playerid,SERVICE_MODE);
}
stock bool:ServiceWeaponInsert(playerid,model)
{
    if(WeaponModelIndex(model)<0)return false;
    new q[192];mysql_format(gDB,q,sizeof q,"INSERT INTO character_weapons(character_id,model) VALUES(%d,%d)",gCharId[playerid],model);
    if(!InvSQL(q,1))return false;
    new serial,actual;return WeaponInfo(playerid,actual,serial)&&ArmoryLog(serial,playerid,playerid,"issue");
}
stock ServiceAbort(playerid,const message[])
{
    InvSQL("ROLLBACK");
    if(gCefMode[playerid]==SERVICE_MODE)ServiceSnapshot(playerid);
    return ServiceNotice(playerid,message);
}
stock ExamEnd(playerid,bool:returnPlayer,const message[])
{
    new vid=gExamVehicle[playerid];
    if(!ExamActive(playerid)&&!vid)return 1;
    gExamVehicle[playerid]=0;gExamStarted[playerid]=false;gExamPoint[playerid]=0;gExamUntil[playerid]=0;gExamFast[playerid]=0;gExamGeneration[playerid]=0;
    if(IsPlayerConnected(playerid))DisablePlayerCheckpoint(playerid);
    if(!vid){if(returnPlayer&&IsPlayerConnected(playerid))ServiceNotice(playerid,message);return 1;}
    if(IsValidVehicle(vid))
    {
        if(returnPlayer&&IsPlayerConnected(playerid)&&IsPlayerInAnyVehicle(playerid)&&GetPlayerVehicleID(playerid)==vid)RemovePlayerFromVehicle(playerid);
        ExamFleetReset(ExamFleetIndex(vid));
    }
    if(returnPlayer&&IsPlayerConnected(playerid)&&CharacterReady(playerid)&&GetPlayerState(playerid)!=PLAYER_STATE_WASTED)
    {
        SetCameraBehindPlayer(playerid);PositionCapture(playerid,true);PositionSave(playerid);
        ServiceNotice(playerid,message);
    }
    return 1;
}
stock ExamCheckpoint(playerid)
{
    new p=gExamPoint[playerid];
    if(p<0||p>=sizeof gExamRoute)return 0;
    PropertyGpsStop(playerid);SetPlayerCheckpoint(playerid,gExamRoute[p][0],gExamRoute[p][1],gExamRoute[p][2],5.0);
    return 1;
}
stock bool:ExamValid(playerid)
{
    return ExamActive(playerid)&&CharacterReady(playerid)&&!MedicalBlocked(playerid)&&
        gExamGeneration[playerid]==gGeneration[playerid]&&gExamUntil[playerid]>gettime()&&
        IsValidVehicle(gExamVehicle[playerid])&&GetPlayerState(playerid)==PLAYER_STATE_DRIVER&&
        GetPlayerVehicleID(playerid)==gExamVehicle[playerid]&&GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0;
}
stock Float:ExamSpeed(vehicleid)
{
    new Float:x,Float:y,Float:z;GetVehicleVelocity(vehicleid,x,y,z);
    return floatsqroot(x*x+y*y+z*z)*180.0;
}
stock ExamStartError(playerid,const message[])
{
    ServiceSnapshot(playerid);return ServiceNotice(playerid,message);
}
stock ExamStart(playerid)
{
    if(!CityCanDrive(playerid))return ExamStartError(playerid,"Ehliyet askida.");
    if(BetaMedicalDuty(playerid))return ExamStartError(playerid,"Once saglik gorevini bitir.");
    if(!ServiceValid(playerid)||gServiceKind[playerid]!=2||!InvSeedSync(playerid)||!InvReadRows(playerid,false))return ExamStartError(playerid,"Sinav su anda baslatilamadi.");
    if(gInvQuantity[playerid][_:INV_DRIVER])return ExamStartError(playerid,"Zaten ehliyetin var.");
    if(InvWeight(playerid)+gInvGrams[_:INV_DRIVER]>INV_CAPACITY)return ExamStartError(playerid,"Ehliyet icin envanterinde yer ac.");
    new free;for(new i;i<EXAM_FLEET;i++)if(IsValidVehicle(gExamFleet[i])&&ExamCarOwner(gExamFleet[i])==INVALID_PLAYER_ID)free++;
    if(!free)return ExamStartError(playerid,"Bos sinav araci yok.");
    new cash,bank;
    if(!InvSQL("START TRANSACTION")){return ExamStartError(playerid,"Veritabani mesgul.");}
    if(!MarketWallet(playerid,cash,bank)||cash<EXAM_PRICE||!InvReadRows(playerid,true)||gInvQuantity[playerid][_:INV_DRIVER]||
        !MarketWriteWallet(playerid,cash-EXAM_PRICE,bank)||!GovernmentPost(playerid,EXAM_PRICE,"driving_exam")||!InvSQL("COMMIT"))
    {return ServiceAbort(playerid,"Sinav icin $500 nakit ve gecerli envanter gerekli.");}
    PositionCapture(playerid,true);PositionSave(playerid);
    WeaponHolster(playerid);SavanaCefClose(playerid);MarketWalletHUD(playerid,cash-EXAM_PRICE,bank);
    gExamVehicle[playerid]=0;gExamPoint[playerid]=0;gExamUntil[playerid]=gettime()+120;gExamStarted[playerid]=false;gExamFast[playerid]=0;gExamGeneration[playerid]=gGeneration[playerid];
    PropertyGpsStop(playerid);SetPlayerCheckpoint(playerid,EXAM_CAR_X,EXAM_CAR_Y,EXAM_CAR_Z,3.0);
    return ServiceNotice(playerid,"Sinav araci kurs yakininda. 120 saniye icinde bos araca bin. /sinaviptal");
}
stock ExamBoard(playerid,PLAYER_STATE:nextState)
{
    if(nextState!=PLAYER_STATE_DRIVER&&nextState!=PLAYER_STATE_PASSENGER)return 1;
    new vid=GetPlayerVehicleID(playerid),slot=ExamFleetIndex(vid);
    if(slot<0)return 1;
    if(nextState!=PLAYER_STATE_DRIVER||!ExamActive(playerid)||gExamStarted[playerid]||gExamGeneration[playerid]!=gGeneration[playerid]||gettime()>=gExamUntil[playerid]||MedicalBlocked(playerid)||LawRestricted(playerid)||!CityCanDrive(playerid)||ExamCarOwner(vid)!=INVALID_PLAYER_ID)
    {if(ExamCarOwner(vid)==playerid&&nextState==PLAYER_STATE_DRIVER)return 1;RemovePlayerFromVehicle(playerid);return 0;}
    gExamVehicle[playerid]=vid;gExamStarted[playerid]=true;gExamUntil[playerid]=gettime()+300;
    SetVehicleParamsEx(vid,1,0,0,0,0,0,0);ExamCheckpoint(playerid);ServiceNotice(playerid,"Sinav basladi. 80 km/sa sinirini asma ve araci hasarlama.");return 1;
}
stock ExamTick(playerid)
{
    if(!ExamActive(playerid))return 1;
    if(!gExamStarted[playerid]){
        if(gExamUntil[playerid]<=gettime()||MedicalBlocked(playerid)||LawRestricted(playerid)||gExamGeneration[playerid]!=gGeneration[playerid])return ExamEnd(playerid,true,"Sinav araci bekleme suresi doldu.");
        if(GetPlayerState(playerid)==PLAYER_STATE_DRIVER&&GetPlayerVehicleID(playerid)==gExamVehicle[playerid]){gExamStarted[playerid]=true;gExamUntil[playerid]=gettime()+300;ExamCheckpoint(playerid);ServiceNotice(playerid,"Sinav basladi. 80 km/sa sinirini asma ve araci hasarlama.");}
        return 1;
    }
    if(!ExamValid(playerid))return ExamEnd(playerid,true,"Direksiyon sinavi iptal edildi.");
    new vid=gExamVehicle[playerid],Float:hp;GetVehicleHealth(vid,hp);
    if(hp<985.0)return ExamEnd(playerid,true,"Sinav basarisiz: arac hasar aldi.");
    if(ExamSpeed(vid)>float(EXAM_SPEED)+2.0)
    {
        if(++gExamFast[playerid]>=3)return ExamEnd(playerid,true,"Sinav basarisiz: hiz siniri asildi.");
        if(gExamFast[playerid]==1)ServiceNotice(playerid,"Hiz sinirini astin! Yavasla.");
    }
    else gExamFast[playerid]=0;
    return 1;
}
stock ExamEnter(playerid)
{
    if(!ExamActive(playerid))return 0;
    if(!gExamStarted[playerid])return 1;
    if(!ExamValid(playerid))return ExamEnd(playerid,true,"Sinav iptal edildi.");
    new p=gExamPoint[playerid],vid=gExamVehicle[playerid],Float:hp;GetVehicleHealth(vid,hp);
    if(p<0||p>=sizeof gExamRoute||!IsPlayerInRangeOfPoint(playerid,7.0,gExamRoute[p][0],gExamRoute[p][1],gExamRoute[p][2]))return 1;
    if(hp<985.0)return ExamEnd(playerid,true,"Sinav basarisiz: arac hasar aldi.");
    if(ExamSpeed(vid)>float(EXAM_SPEED)+2.0)return ServiceNotice(playerid,"Checkpoint icin hizini dusur ve tekrar gir.");
    if(++gExamPoint[playerid]<sizeof gExamRoute)return ExamCheckpoint(playerid);
    if(!InvSQL("START TRANSACTION"))return ExamEnd(playerid,true,"Ehliyet kaydedilemedi. Yonetimle iletisime gec.");
    if(!InvSeedSync(playerid)||!InvReadRows(playerid,true)||gInvQuantity[playerid][_:INV_DRIVER]||
        InvWeight(playerid)+gInvGrams[_:INV_DRIVER]>INV_CAPACITY||!InvAdjust(playerid,_:INV_DRIVER,1)||!InvSQL("COMMIT"))
    {InvSQL("ROLLBACK");return ExamEnd(playerid,true,"Ehliyet kaydedilemedi. Yonetimle iletisime gec.");}
    return ExamEnd(playerid,true,"Sinavi gectin! Ehliyet envanterine eklendi.");
}
stock ServicePurchase(playerid,action,value,revision)
{
    if(!ServiceValid(playerid))return SavanaCefClose(playerid);
    if(revision!=gServiceRevision[playerid])return 1;
    gServiceRevision[playerid]++;
    if(gServiceKind[playerid]==2)
    {
        if(action!=4)return ServiceSnapshot(playerid);
        return ExamStart(playerid);
    }
    if(action!=2||value!=0||gNativeBat[playerid])return ServiceSnapshot(playerid);
    if(!InvSQL("START TRANSACTION"))return ServiceAbort(playerid,"Veritabani mesgul.");
    new q[160],cash,bank;mysql_format(gDB,q,sizeof q,"INSERT INTO character_bats(character_id) VALUES(%d)",gCharId[playerid]);
    if(!MarketWallet(playerid,cash,bank)||cash<BAT_PRICE||!InvSQL(q,1)||!MarketWriteWallet(playerid,cash-BAT_PRICE,bank)||!GovernmentPost(playerid,BAT_PRICE,"ammunation",GetPlayerVirtualWorld(playerid)-AMMU_WORLD)||!InvSQL("COMMIT"))return ServiceAbort(playerid,"Satin alma basarisiz veya bakiye yetersiz.");
    MarketWalletHUD(playerid,cash-BAT_PRICE,bank);gNativeBat[playerid]=true;GivePlayerWeapon(playerid,WEAPON:5,1);SetPlayerArmedWeapon(playerid,WEAPON_FIST);
    ServiceSnapshot(playerid);return ServiceNotice(playerid,"Beyzbol sopasi satin alindi.");
}

public SavanaCefServiceEvent(playerid,browserid,action,value,revision)
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=SERVICE_MODE)return 1;
    return ServicePurchase(playerid,action,value,revision);
}
stock ServiceStart()
{
    if(!DatabaseReady())return 0;
    for(new i;i<EXAM_FLEET;i++)if(!ExamFleetReset(i))return 0;
    CreatePickup(1581,1,EXAM_X,EXAM_Y,EXAM_Z,0);
    Create3DTextLabel("Ehliyet Kursu | Y",0xD2B578FF,EXAM_X,EXAM_Y,EXAM_Z+0.5,12.0,0);
    return 1;
}
stock ServiceIcons(playerid)
{
    RemovePlayerMapIcon(playerid,51);
    return 1;
}
stock ServicePlayerCommand(playerid,const cmdtext[])
{
    if(!strcmp(cmdtext,"/silah",true))return WeaponToggle(playerid);
    if(!strcmp(cmdtext,"/sarjor",true))return WeaponReload(playerid);
    if(!strcmp(cmdtext,"/sinaviptal",true)){if(ExamActive(playerid))return ExamEnd(playerid,true,"Direksiyon sinavi iptal edildi.");return ServiceNotice(playerid,"Aktif sinav yok.");}
    return 0;
}
stock ServiceAdminCommand(playerid,const cmdtext[])
{
    new pos,cmd[24],arg[24],arg2[24],op;
    if(!AdminArg(cmdtext,pos,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/silahver",true))op=20;
    else if(!strcmp(cmd,"/mermiver",true))op=21;
    else if(!strcmp(cmd,"/ruhsatver",true))op=22;
    else if(!strcmp(cmd,"/ruhsatal",true))op=23;
    else if(!strcmp(cmd,"/ehliyetver",true))op=24;
    else if(!strcmp(cmd,"/ehliyetal",true))op=25;
    else if(!strcmp(cmd,"/silahal",true))op=26;
    else if(!strcmp(cmd,"/kursgoto",true))op=27;
    else if(!strcmp(cmd,"/silahgoto",true))op=28;
    else if(!strcmp(cmd,"/yakitayarla",true))op=29;
    else return 0;
    if(AdminLevel(playerid)!=ADMIN_OWNER||!AdminIdle(playerid))return AdminNotice(playerid,"Yonetici yetkisi ve bos menuler gerekli.");
    if(op==27||op==28)
    {
        if(!AdminEnd(cmdtext,pos))return AdminNotice(playerid,"Gecersiz parametre.");
        if(op==27)return AdminMove(playerid,playerid,EXAM_X,EXAM_Y,EXAM_Z,357.4323,"kursgoto");
        return AdminMove(playerid,playerid,WEAPON_SHOP_X,WEAPON_SHOP_Y,WEAPON_SHOP_Z,0.0,"silahgoto");
    }
    if(!AdminArg(cmdtext,pos,arg,sizeof arg))return AdminNotice(playerid,"Oyuncu ID girin.");
    new target=AdminNumber(arg,MAX_PLAYERS-1),value=1;
    if(!AdminTarget(target)||!AdminIdle(target)||ExamActive(target)||(target!=playerid&&AdminLevel(target)>=ADMIN_OWNER))return AdminNotice(playerid,"Hedef veya yetki gecersiz.");
    if(op==20||op==21||op==29)
    {
        if(!AdminArg(cmdtext,pos,arg2,sizeof arg2))return AdminNotice(playerid,"Silah turu 1-3 veya muhimmat miktari 1-100 girin.");
        value=AdminNumber(arg2,op==20?3:100);
        if(value<0||(op!=29&&value<1))return AdminNotice(playerid,"Gecersiz deger.");
    }
    if(!AdminEnd(cmdtext,pos))return AdminNotice(playerid,"Gecersiz parametre.");
    if(op==29)return VehicleAdminFuel(playerid,target,value);
    if(op==20||op==21||op==26)
    {
        new q[256],serial,model;WeaponInfo(target,model,serial);
        if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"Veritabani mesgul.");
        if(op==20){if(serial||!ServiceWeaponInsert(target,gServiceModels[value-1]))return AdminRollback(playerid,"Silah kaydi basarisiz.");}
        else if(op==21){if(!serial)return AdminRollback(playerid,"Once kayitli silah gerekli.");mysql_format(gDB,q,sizeof q,"UPDATE character_weapons SET native_ammo=native_ammo+%d WHERE id=%d AND native_ammo+%d<=100",value,serial,value);if(!InvSQL(q,1))return AdminRollback(playerid,"Muhimmat siniri.");}
        else{if(!serial||!ArmoryLog(serial,playerid,target,"revoke"))return AdminRollback(playerid,"Silah kaydi yok.");mysql_format(gDB,q,sizeof q,"DELETE FROM character_weapons WHERE id=%d AND character_id=%d AND storage_kind=0",serial,gCharId[target]);if(!InvSQL(q,1))return AdminRollback(playerid,"Silah kaydi yok.");}
        if(!AdminAudit(playerid,target,cmd[1],value,op)||!InvSQL("COMMIT"))return AdminRollback(playerid,"Islem basarisiz.");
        WeaponRestoreNative(target);return AdminNotice(playerid,"Ekipman kaydedildi.");
    }
    WeaponHolster(target);
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"Veritabani mesgul.");
    if(!InvSeedSync(target)||!InvReadRows(target,true))return AdminRollback(playerid,"Envanter okunamadi.");
    new item,delta=1;
    switch(op)
    {
        case 20:item=_:INV_WEAPON;
        case 21:{item=_:INV_AMMO;delta=value;}
        case 22:item=_:INV_LICENSE;
        case 23:{item=_:INV_LICENSE;delta=-1;}
        case 24:item=_:INV_DRIVER;
        case 25:{item=_:INV_DRIVER;delta=-1;}
        case 26:{item=_:INV_WEAPON;delta=-1;}
    }
    new limit=item==_:INV_AMMO?100:1;
    if(gInvQuantity[target][item]+delta<0||gInvQuantity[target][item]+delta>limit||InvWeight(target)+delta*gInvGrams[item]>INV_CAPACITY)
        return AdminRollback(playerid,"Esya limiti veya kapasite yetersiz.");
    if(op==20&&!ServiceWeaponInsert(target,gServiceModels[value-1]))return AdminRollback(playerid,"Silah kaydi basarisiz.");
    if(op==26)
    {
        new q[128],serial,model;
        if(!WeaponInfo(target,model,serial)||!ArmoryLog(serial,playerid,target,"revoke"))return AdminRollback(playerid,"Silah kaydi bulunamadi.");
        mysql_format(gDB,q,sizeof q,"DELETE FROM character_weapons WHERE character_id=%d AND storage_kind=0",gCharId[target]);
        if(!InvSQL(q,1))return AdminRollback(playerid,"Silah kaydi bulunamadi.");
    }
    if(!InvAdjust(target,item,delta)||!AdminAudit(playerid,target,cmd[1],delta,item+1)||!InvSQL("COMMIT"))return AdminRollback(playerid,"Islem basarisiz.");
    if(op==23||op==25)DocumentAbort(target);
    ServiceNotice(target,"Yetkili belge veya ekipman kaydini guncelledi.");
    return AdminNotice(playerid,"Islem kaydedildi.");
}

