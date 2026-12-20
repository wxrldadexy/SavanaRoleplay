// v0.15-v0.17: in-game licensed equipment, practical driving exam, service interaction.
// All inventory/wallet changes are committed before publishing game or CEF state.
#define WEAPON_LICENSE_PRICE (750)
#define EXAM_PRICE (500)
#define EXAM_SPEED (80)
#define EXAM_WORLD (6000)
#define EXAM_X (1481.0)
#define EXAM_Y (-1740.0)
#define EXAM_Z (13.55)
#define WEAPON_SHOP_X (1368.0)
#define WEAPON_SHOP_Y (-1278.0)
#define WEAPON_SHOP_Z (13.55)
#define AMMO_PRICE (5)
new const gServiceModels[]={22,25,28};
new const gServicePrices[]={3000,5500,7000};
new gServiceKind[MAX_PLAYERS],gServiceRevision[MAX_PLAYERS];
new gEquippedWeapon[MAX_PLAYERS],gEquippedAmmo[MAX_PLAYERS],gLoadedAmmo[MAX_PLAYERS];
new gExamVehicle[MAX_PLAYERS],gExamPoint[MAX_PLAYERS],gExamUntil[MAX_PLAYERS],gExamFast[MAX_PLAYERS],gExamGeneration[MAX_PLAYERS];
new const Float:gExamRoute[][3]={
    {1850.0,-2490.0,13.5},{1750.0,-2490.0,13.5},{1650.0,-2490.0,13.5},
    {1580.0,-2490.0,13.5},{1580.0,-2460.0,13.5},{1700.0,-2460.0,13.5},
    {1820.0,-2460.0,13.5},{1900.0,-2460.0,13.5},{1900.0,-2490.0,13.5}
};
stock bool:ExamActive(playerid){return gExamVehicle[playerid]!=0;}
stock ExamVehicle(playerid){return gExamVehicle[playerid];}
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
stock WeaponHolster(playerid,bool:emote=false)
{
    new model=gEquippedWeapon[playerid];
    gEquippedWeapon[playerid]=0;gEquippedAmmo[playerid]=0;gLoadedAmmo[playerid]=0;
    if(!model||!IsPlayerConnected(playerid))return 1;
    SetPlayerAmmo(playerid,WEAPON:model,0);SetPlayerArmedWeapon(playerid,WEAPON_FIST);
    if(emote&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT)
    {
        ApplyAnimation(playerid,"PED","GUN_STAND",4.1,false,false,false,false,500,SYNC_ALL);
        RPChatSend(playerid,RP_ME,"silahini indirip kaldirir.",true);
    }
    return 1;
}
stock WeaponToggle(playerid)
{
    if(!InvCanOpen(playerid)||ExamActive(playerid)||CallMode(playerid)||gItemAnimTimer[playerid]||AccessoryEditing(playerid))return InvNotice(playerid,"Once mevcut islemi bitirin.");
    if(gCefOpen[playerid]&&gCefMode[playerid]!=1)return InvNotice(playerid,"Once acik menuyu kapatin.");
    if(gEquippedWeapon[playerid]){WeaponHolster(playerid,true);InvClose(playerid);return InvNotice(playerid,"Silah kaldirildi.");}
    if(!InvSeedSync(playerid)||!InvReadRows(playerid,false)||!gInvQuantity[playerid][_:INV_LICENSE]||!gInvQuantity[playerid][_:INV_WEAPON]||!gInvQuantity[playerid][_:INV_AMMO])
        return InvNotice(playerid,"Silah, ruhsat ve muhimmat gerekli.");
    new model,serial;
    if(!WeaponInfo(playerid,model,serial))return InvNotice(playerid,"Silah kaydi bulunamadi.");
    AnimInterrupt(playerid,true);
    InvClose(playerid);ResetPlayerWeapons(playerid);
    new ammo=gInvQuantity[playerid][_:INV_AMMO],loaded=ammo>10?10:ammo;
    if(!GivePlayerWeapon(playerid,WEAPON:model,loaded))return InvNotice(playerid,"Silah kusanilamadi.");
    gEquippedWeapon[playerid]=model;gEquippedAmmo[playerid]=ammo;gLoadedAmmo[playerid]=loaded;
    SetPlayerArmedWeapon(playerid,WEAPON:model);
    ApplyAnimation(playerid,"PED","GUN_STAND",4.1,false,false,false,false,500,SYNC_ALL);
    RPChatSend(playerid,RP_ME,"silahini cikarir.",true);
    return InvNotice(playerid,"Silah kusanildi. /silah ile kaldir.");
}
stock bool:WeaponSpendShot(playerid,WEAPON:weaponid)
{
    // Server-side ammunition decrement; no ammo can be created by a client event.
    if(!CharacterReady(playerid)||MedicalBlocked(playerid)||gCefOpen[playerid]||ExamActive(playerid)||
        GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||gEquippedWeapon[playerid]!=_:weaponid||gEquippedAmmo[playerid]<1||gLoadedAmmo[playerid]<1||LawRestricted(playerid))
        return false;
    new q[256];mysql_format(gDB,q,sizeof q,"UPDATE character_inventory SET quantity=quantity-1 WHERE character_id=%d AND item_id=9 AND quantity=%d AND quantity>0",gCharId[playerid],gEquippedAmmo[playerid]);
    if(!InvSQL(q,1)){WeaponHolster(playerid);return false;}
    gLoadedAmmo[playerid]--;gEquippedAmmo[playerid]--;gInvQuantity[playerid][_:INV_AMMO]=gEquippedAmmo[playerid];
    if(!gEquippedAmmo[playerid])WeaponHolster(playerid);
    else if(!gLoadedAmmo[playerid])ServiceNotice(playerid,"Sanal sarjor bos. /sarjor ile yenile.");
    return true;
}
stock WeaponReload(playerid)
{
    if(!InvCanOpen(playerid)||gCefOpen[playerid]||!gEquippedWeapon[playerid]||gLoadedAmmo[playerid]>=10||!gEquippedAmmo[playerid]||CallMode(playerid)||gItemAnimTimer[playerid])return ServiceNotice(playerid,"Sarjor yenilenemedi.");
    new loaded=gEquippedAmmo[playerid]>10?10:gEquippedAmmo[playerid];
    if(loaded<=gLoadedAmmo[playerid])return ServiceNotice(playerid,"Yedek muhimmat yok.");
    gLoadedAmmo[playerid]=loaded;SetPlayerAmmo(playerid,WEAPON:gEquippedWeapon[playerid],loaded);SetPlayerArmedWeapon(playerid,WEAPON:gEquippedWeapon[playerid]);
    return ServiceNotice(playerid,"Sarjor yenilendi.");
}
stock bool:ServiceNear(playerid,kind)
{
    if(!CharacterReady(playerid)||MedicalBlocked(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return false;
    if(kind==1)return IsPlayerInRangeOfPoint(playerid,3.0,WEAPON_SHOP_X,WEAPON_SHOP_Y,WEAPON_SHOP_Z);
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
    format(data,sizeof data,"{\"kind\":%d,\"rev\":%d,\"cash\":%d,\"license\":%d,\"drive\":%d,\"weapon\":%d,\"ammo\":%d,\"permitPrice\":%d,\"examPrice\":%d,\"ammoPrice\":%d,\"prices\":[%d,%d,%d]}",
        gServiceKind[playerid],gServiceRevision[playerid],gBankCash[playerid],gInvQuantity[playerid][_:INV_LICENSE],gInvQuantity[playerid][_:INV_DRIVER],gInvQuantity[playerid][_:INV_WEAPON],gInvQuantity[playerid][_:INV_AMMO],WEAPON_LICENSE_PRICE,EXAM_PRICE,AMMO_PRICE,gServicePrices[0],gServicePrices[1],gServicePrices[2]);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:service",CEF_STR(data));
    return 1;
}
stock ServiceInteract(playerid)
{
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
    gExamVehicle[playerid]=0;gExamPoint[playerid]=0;gExamUntil[playerid]=0;gExamFast[playerid]=0;gExamGeneration[playerid]=0;
    if(!vid)return 1;
    if(IsPlayerConnected(playerid))DisablePlayerCheckpoint(playerid);
    if(IsValidVehicle(vid))
    {
        if(returnPlayer&&IsPlayerConnected(playerid)&&IsPlayerInAnyVehicle(playerid)&&GetPlayerVehicleID(playerid)==vid)RemovePlayerFromVehicle(playerid);
        DestroyVehicle(vid);
    }
    if(returnPlayer&&IsPlayerConnected(playerid)&&CharacterReady(playerid)&&GetPlayerState(playerid)!=PLAYER_STATE_WASTED)
    {
        SetPlayerVirtualWorld(playerid,0);SetPlayerInterior(playerid,0);
        SetPlayerPos(playerid,EXAM_X,EXAM_Y,EXAM_Z);SetCameraBehindPlayer(playerid);
        PositionRemember(playerid,EXAM_X,EXAM_Y,EXAM_Z,0.0,0,0);
        PositionSave(playerid);
        ServiceNotice(playerid,message);
    }
    return 1;
}
stock ExamCheckpoint(playerid)
{
    new p=gExamPoint[playerid];
    if(p<0||p>=sizeof gExamRoute)return 0;
    SetPlayerCheckpoint(playerid,gExamRoute[p][0],gExamRoute[p][1],gExamRoute[p][2],5.0);
    return 1;
}
stock bool:ExamValid(playerid)
{
    return ExamActive(playerid)&&CharacterReady(playerid)&&!MedicalBlocked(playerid)&&
        gExamGeneration[playerid]==gGeneration[playerid]&&gExamUntil[playerid]>gettime()&&
        IsValidVehicle(gExamVehicle[playerid])&&GetPlayerState(playerid)==PLAYER_STATE_DRIVER&&
        GetPlayerVehicleID(playerid)==gExamVehicle[playerid]&&GetPlayerVirtualWorld(playerid)==EXAM_WORLD+playerid&&GetPlayerInterior(playerid)==0;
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
    new vid=CreateVehicle(401,1900.0,-2490.0,13.5,90.0,1,1,-1);
    if(vid==INVALID_VEHICLE_ID||vid<=0)return ExamStartError(playerid,"Sinav araci olusturulamadi.");
    new cash,bank;
    if(!InvSQL("START TRANSACTION")){DestroyVehicle(vid);return ExamStartError(playerid,"Veritabani mesgul.");}
    if(!MarketWallet(playerid,cash,bank)||cash<EXAM_PRICE||!InvReadRows(playerid,true)||gInvQuantity[playerid][_:INV_DRIVER]||
        !MarketWriteWallet(playerid,cash-EXAM_PRICE,bank)||!InvSQL("COMMIT"))
    {DestroyVehicle(vid);return ServiceAbort(playerid,"Sinav icin $500 nakit ve gecerli envanter gerekli.");}
    PositionCapture(playerid,true);PositionSave(playerid);
    WeaponHolster(playerid);SavanaCefClose(playerid);MarketWalletHUD(playerid,cash-EXAM_PRICE,bank);
    gExamVehicle[playerid]=vid;gExamPoint[playerid]=0;gExamUntil[playerid]=gettime()+300;gExamFast[playerid]=0;gExamGeneration[playerid]=gGeneration[playerid];
    SetVehicleVirtualWorld(vid,EXAM_WORLD+playerid);SetVehicleParamsEx(vid,1,0,0,0,0,0,0);
    SetPlayerVirtualWorld(playerid,EXAM_WORLD+playerid);SetPlayerInterior(playerid,0);
    SetPlayerPos(playerid,1900.0,-2490.0,13.5);PutPlayerInVehicle(playerid,vid,0);SetCameraBehindPlayer(playerid);
    ExamCheckpoint(playerid);
    return ServiceNotice(playerid,"Direksiyon sinavi basladi. 80 km/sa sinirini asma, araci hasarlama. /sinaviptal");
}
stock ExamTick(playerid)
{
    if(!ExamActive(playerid))return 1;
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
    new item,amount=1,cost,model;
    switch(action)
    {
        case 1:{item=_:INV_LICENSE;cost=WEAPON_LICENSE_PRICE;}
        case 2:{if(value<0||value>=sizeof gServiceModels)return ServiceSnapshot(playerid);item=_:INV_WEAPON;model=gServiceModels[value];cost=gServicePrices[value];}
        case 3:{if(value<1||value>100)return ServiceSnapshot(playerid);item=_:INV_AMMO;amount=value;cost=value*AMMO_PRICE;}
        default:return ServiceSnapshot(playerid);
    }
    WeaponHolster(playerid);
    if(!InvSQL("START TRANSACTION")){ServiceSnapshot(playerid);return ServiceNotice(playerid,"Veritabani mesgul.");}
    new cash,bank;
    if(!InvSeedSync(playerid)||!InvReadRows(playerid,true)||!MarketWallet(playerid,cash,bank)||cash<cost)return ServiceAbort(playerid,"Nakit veya envanter yetersiz.");
    if(item!=_:INV_LICENSE&&!gInvQuantity[playerid][_:INV_LICENSE])return ServiceAbort(playerid,"Once silah ruhsati edin.");
    if(item==_:INV_WEAPON&&gInvQuantity[playerid][_:INV_WEAPON])return ServiceAbort(playerid,"Bir karakter bir silah tasiyabilir.");
    if(item==_:INV_LICENSE&&gInvQuantity[playerid][_:INV_LICENSE])return ServiceAbort(playerid,"Zaten ruhsatin var.");
    if(gInvQuantity[playerid][item]+amount>100||InvWeight(playerid)+amount*gInvGrams[item]>INV_CAPACITY)return ServiceAbort(playerid,"Envanter kapasitesi yetersiz.");
    if(item==_:INV_WEAPON&&!ServiceWeaponInsert(playerid,model))return ServiceAbort(playerid,"Silah kaydi olusturulamadi.");
    if(!InvAdjust(playerid,item,amount)||!MarketWriteWallet(playerid,cash-cost,bank)||!InvSQL("COMMIT"))return ServiceAbort(playerid,"Satin alma tamamlanamadi.");
    MarketWalletHUD(playerid,cash-cost,bank);ServiceSnapshot(playerid);
    return ServiceNotice(playerid,"Satin alma tamamlandi.");
}
public SavanaCefServiceEvent(playerid,browserid,action,value,revision)
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=SERVICE_MODE)return 1;
    return ServicePurchase(playerid,action,value,revision);
}
stock ServiceStart()
{
    if(!DatabaseReady())return 0;
    CreatePickup(1239,1,WEAPON_SHOP_X,WEAPON_SHOP_Y,WEAPON_SHOP_Z,0);
    Create3DTextLabel("Savana | Ruhsat ve silah galerisi - Y",0xD2B578FF,WEAPON_SHOP_X,WEAPON_SHOP_Y,WEAPON_SHOP_Z+0.5,12.0,0);
    CreatePickup(1239,1,EXAM_X,EXAM_Y,EXAM_Z,0);
    Create3DTextLabel("Savana | Surucu kursu - Y",0xD2B578FF,EXAM_X,EXAM_Y,EXAM_Z+0.5,12.0,0);
    return 1;
}
stock ServiceIcons(playerid)
{
    SetPlayerMapIcon(playerid,50,WEAPON_SHOP_X,WEAPON_SHOP_Y,WEAPON_SHOP_Z,6,0,MAPICON_GLOBAL);
    SetPlayerMapIcon(playerid,51,EXAM_X,EXAM_Y,EXAM_Z,29,0,MAPICON_GLOBAL);
    VehicleServiceIcons(playerid);return 1;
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
        if(op==27)return AdminMove(playerid,playerid,EXAM_X,EXAM_Y,EXAM_Z,0.0,"kursgoto");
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
