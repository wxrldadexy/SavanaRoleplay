// Medical states: 0 active, 1 down, 2 voluntary treatment, 3 permanently retired.
#define MED_DOWN (1)
#define MED_TREAT (2)
#define MED_CK (3)
#define MED_WAIT (120)
// Client health is a guard against non-cancellable melee/environment hits.
// Never persist the reserve. Downed HP shown on Savana's HUD remains 1.
#define MED_GUARD_HP (10004.0)
#define MED_TREAT_TIME (300)
#define MED_PRICE (3000)
#define MED_X (1172.3)
#define MED_Y (-1323.1)
#define MED_Z (15.4)
new Float:gMedMarker[3]={MED_X,MED_Y,MED_Z};
#define MED_DIALOG (1960)
new gMedCode[MAX_PLAYERS],gMedUntil[MAX_PLAYERS],gMedHP[MAX_PLAYERS],gMedCause[MAX_PLAYERS],gMedWorld[MAX_PLAYERS],gMedInterior[MAX_PLAYERS];
new Float:gMedPos[MAX_PLAYERS][4];
new bool:gMedLoaded[MAX_PLAYERS],bool:gMedPose[MAX_PLAYERS];
new bool:gMedOwnsGhost[MAX_PLAYERS],bool:gMedRemoteOff[MAX_PLAYERS];
new gMedTimer,gMedPickup,gMedTick;
new gMedRespawnTimer[MAX_PLAYERS];
#define MED_RESPAWN_RETRY (1800)
new bool:gMedRespawnPending[MAX_PLAYERS];
new gMedRespawnAttempts[MAX_PLAYERS];
#define MED_RESPAWN_DELAY (500)
new Text3D:gMedLabel;
new gMedCKTarget[MAX_PLAYERS],gMedCKGeneration[MAX_PLAYERS],gMedCKChar[MAX_PLAYERS],gMedCKExpiry[MAX_PLAYERS];
forward MedicalTick();
forward MedicalRespawn(playerid,generation,charid);
stock MedicalHideSpawn(playerid)
{
    if(gCefReady[playerid]&&CEF_PlayerHasPlugin(playerid))CEF_ToggleSpawnScreen(playerid,false);
    return 1;
}
stock MedicalPrepareSpawn(playerid)
{
    if(!CharacterReady(playerid)||!gMedCode[playerid]||gMedCode[playerid]==MED_CK)return 0;
    SetSpawnInfo(playerid,NO_TEAM,gActiveSkin[playerid],gMedPos[playerid][0],gMedPos[playerid][1],gMedPos[playerid][2],gMedPos[playerid][3],WEAPON_FIST,0,WEAPON_FIST,0,WEAPON_FIST,0);
    return 1;
}
stock MedicalReleaseSpawnInput(playerid)
{
    MedicalHideSpawn(playerid);
    if(gCefReady[playerid]&&CEF_PlayerHasPlugin(playerid)&&!gCefOpen[playerid])
    {
        CEF_SetEscapeMenuMode(playerid,CEF_ESCAPE_MENU_GTA);
        if(gHudRequested[playerid]&&gHudPage[playerid])CEF_FocusBrowser(playerid,gHudBrowser[playerid],false);
    }
    return 1;
}
stock MedicalCancelRespawn(playerid)
{
    if(gMedRespawnTimer[playerid])KillTimer(gMedRespawnTimer[playerid]);
    gMedRespawnTimer[playerid]=0;
    gMedRespawnPending[playerid]=false;
    gMedRespawnAttempts[playerid]=0;
    return 1;
}
stock MedicalQueueRespawn(playerid)
{
    if(!CharacterReady(playerid)||!gMedLoaded[playerid]||!gMedCode[playerid]||gMedCode[playerid]==MED_CK||gMedPose[playerid])return 0;
    MedicalHideSpawn(playerid);
    MedicalPrepareSpawn(playerid);
    if(gMedRespawnPending[playerid])return 1;
    gMedRespawnPending[playerid]=true;
    gMedRespawnAttempts[playerid]=0;
    gMedRespawnTimer[playerid]=SetTimerEx("MedicalRespawn",MED_RESPAWN_DELAY,false,"iii",playerid,gGeneration[playerid],gCharId[playerid]);
    if(!gMedRespawnTimer[playerid]){MedicalCancelRespawn(playerid);return 0;}
    return 1;
}
public MedicalRespawn(playerid,generation,charid)
{
    if(!SessionMatches(playerid,generation,AUTH_READY)||!CharacterReady(playerid)||gCharId[playerid]!=charid||!gMedRespawnPending[playerid])return 1;
    gMedRespawnTimer[playerid]=0;
    if(!gMedLoaded[playerid]||!gMedCode[playerid]||gMedCode[playerid]==MED_CK||gMedPose[playerid])return MedicalCancelRespawn(playerid);
    MedicalHideSpawn(playerid);
    if(gMedRespawnAttempts[playerid]>0&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT)
    {
        MedicalCancelRespawn(playerid);
        MedicalApply(playerid);SetCameraBehindPlayer(playerid);
        if(!gBankReady[playerid])BankLoad(playerid,false);
        else BankHUD(playerid);
        HudTick(playerid);
        return 1;
    }
    if(gMedRespawnAttempts[playerid]>=3)
    {
        printf("[SAVANA][MED] respawn acknowledgement missing player=%d gen=%d char=%d state=%d",playerid,generation,charid,_:GetPlayerState(playerid));
        gMedRespawnAttempts[playerid]=0;
        gMedRespawnTimer[playerid]=SetTimerEx("MedicalRespawn",5000,false,"iii",playerid,generation,charid);
        if(!gMedRespawnTimer[playerid])MedicalCancelRespawn(playerid);
        return 1;
    }
    gMedRespawnAttempts[playerid]++;
    MedicalPrepareSpawn(playerid);
    SetPlayerVirtualWorld(playerid,gMedWorld[playerid]);SetPlayerInterior(playerid,gMedInterior[playerid]);
    printf("[SAVANA][MED] direct respawn player=%d gen=%d char=%d attempt=%d",playerid,generation,charid,gMedRespawnAttempts[playerid]);
    // Arm acknowledgement watchdog before the spawn; OnPlayerSpawn cancels it.
    gMedRespawnTimer[playerid]=SetTimerEx("MedicalRespawn",MED_RESPAWN_RETRY,false,"iii",playerid,generation,charid);
    SpawnPlayer(playerid);
    if(gMedRespawnPending[playerid]&&!gMedRespawnTimer[playerid])MedicalCancelRespawn(playerid);
    return 1;
}
stock MedicalIsDown(playerid)
{
    return gMedLoaded[playerid] && gMedCode[playerid]==MED_DOWN;
}
public OnPlayerWeaponShot(playerid,WEAPON:weaponid,BULLET_HIT_TYPE:hittype,hitid,Float:fX,Float:fY,Float:fZ)
{
    if(TransitionActive(playerid)||(hittype==BULLET_HIT_TYPE_PLAYER&&TransitionActive(hitid)))return 0;
    if(LawRestricted(playerid)||!WeaponSpendShot(playerid,weaponid))return 0;
    if(hittype==BULLET_HIT_TYPE_PLAYER && hitid>=0 && hitid<MAX_PLAYERS && MedicalIsDown(hitid))return 0;
    return 1;
}
public OnPlayerTakeDamage(playerid,issuerid,Float:amount,WEAPON:weaponid,bodypart)
{
    if(TransitionDamage(playerid,issuerid,amount))return 1;
    // This event arrives after the hit. Only reset the guard, never the timer,
    // position, session, inventory or database row. Also covers environmental hits.
    if(MedicalIsDown(playerid) && gMedPose[playerid] && GetPlayerState(playerid)==PLAYER_STATE_ONFOOT)
        SetPlayerHealth(playerid,MED_GUARD_HP);
    return 1;
}
stock MedicalBlocked(playerid)
{
    return CharacterReady(playerid) && (!gMedLoaded[playerid] || gMedCode[playerid]!=0);
}
// Ghost mode changes how peers see the injured character. The remote vehicle
// setting is sent separately to the injured client, never to nearby drivers.
stock MedicalGhost(playerid,bool:enable)
{
    if(enable)
    {
        if(!MedicalIsDown(playerid))return 1;
        if(!GetPlayerGhostMode(playerid))
            gMedOwnsGhost[playerid]=TogglePlayerGhostMode(playerid,true);
        if(!gMedRemoteOff[playerid])
            gMedRemoteOff[playerid]=DisableRemoteVehicleCollisions(playerid,true);
    }
    else
    {
        if(!gMedOwnsGhost[playerid] && !gMedRemoteOff[playerid])return 1;
        if(IsPlayerConnected(playerid))
        {
            if(gMedRemoteOff[playerid])DisableRemoteVehicleCollisions(playerid,false);
            if(gMedOwnsGhost[playerid])TogglePlayerGhostMode(playerid,false);
        }
        gMedOwnsGhost[playerid]=false;
        gMedRemoteOff[playerid]=false;
        if(!IsPlayerConnected(playerid))return 1;
    }
    printf("[SAVANA][MED] player=%d ghost=%d remoteOff=%d",playerid,_:GetPlayerGhostMode(playerid),_:gMedRemoteOff[playerid]);
    return 1;
}
stock MedicalReset(playerid)
{
    MedicalGhost(playerid,false);
    MedicalCancelRespawn(playerid);
    gMedCode[playerid]=0;gMedUntil[playerid]=0;gMedHP[playerid]=100;gMedCause[playerid]=0;
    gMedLoaded[playerid]=false;gMedPose[playerid]=false;gMedCKTarget[playerid]=INVALID_PLAYER_ID;gMedCKExpiry[playerid]=0;
    return 1;
}
stock MedicalWrite(playerid,code,expiry,hp,cause)
{
    new query[600];
    mysql_format(gDB,query,sizeof query,"INSERT INTO character_medical(character_id,condition_code,until_at,health,x,y,z,angle,world_id,interior_id,cause) VALUES(%d,%d,%d,%d,%f,%f,%f,%f,%d,%d,%d) ON DUPLICATE KEY UPDATE condition_code=VALUES(condition_code),until_at=VALUES(until_at),health=VALUES(health),x=VALUES(x),y=VALUES(y),z=VALUES(z),angle=VALUES(angle),world_id=VALUES(world_id),interior_id=VALUES(interior_id),cause=VALUES(cause)",gCharId[playerid],code,expiry,hp,gMedPos[playerid][0],gMedPos[playerid][1],gMedPos[playerid][2],gMedPos[playerid][3],gMedWorld[playerid],gMedInterior[playerid],cause);
    return InvSQL(query)?1:0;
}
stock MedicalCapture(playerid)
{
    new Float:x,Float:y,Float:z,Float:a,world=GetPlayerVirtualWorld(playerid),interior=GetPlayerInterior(playerid);
    GetPlayerPos(playerid,x,y,z);GetPlayerFacingAngle(playerid,a);
    if(!PositionValid(x,y,z,a,world,interior) || gVehicleMode[playerid]==4 || gVehTest[playerid])
    {
        if(!gPositionCached[playerid])PositionDefault(playerid);
        x=gPositionXYZ[playerid][0];y=gPositionXYZ[playerid][1];z=gPositionXYZ[playerid][2];a=gPositionXYZ[playerid][3];
        world=gPositionWorld[playerid];interior=gPositionInterior[playerid];
    }
    gMedPos[playerid][0]=x;gMedPos[playerid][1]=y;gMedPos[playerid][2]=z;gMedPos[playerid][3]=a;gMedWorld[playerid]=world;gMedInterior[playerid]=interior;
    return 1;
}
stock MedicalHospitalPos(playerid)
{
    gMedPos[playerid][0]=MED_X;gMedPos[playerid][1]=MED_Y;gMedPos[playerid][2]=MED_Z;gMedPos[playerid][3]=90.0;gMedWorld[playerid]=0;gMedInterior[playerid]=0;
    return 1;
}
stock MedicalMove(playerid)
{
    if(!PositionValid(gMedPos[playerid][0],gMedPos[playerid][1],gMedPos[playerid][2],gMedPos[playerid][3],gMedWorld[playerid],gMedInterior[playerid])
        || (HouseWorldSlot(gMedWorld[playerid])>=0 && !HouseRestore(playerid,gMedWorld[playerid])))
    {
        PositionDefault(playerid);
        gMedPos[playerid][0]=gPositionXYZ[playerid][0];gMedPos[playerid][1]=gPositionXYZ[playerid][1];gMedPos[playerid][2]=gPositionXYZ[playerid][2];
        gMedPos[playerid][3]=0.0;gMedWorld[playerid]=0;gMedInterior[playerid]=0;
    }
    gMarketInside[playerid]=gMedWorld[playerid]>MARKET_WORLD && gMedWorld[playerid]<=MARKET_WORLD+MARKET_COUNT ? gMedWorld[playerid]-MARKET_WORLD : 0;
    SetPlayerVirtualWorld(playerid,gMedWorld[playerid]);SetPlayerInterior(playerid,gMedInterior[playerid]);
    SetPlayerPos(playerid,gMedPos[playerid][0],gMedPos[playerid][1],gMedPos[playerid][2]);SetPlayerFacingAngle(playerid,gMedPos[playerid][3]);
    PositionRemember(playerid,gMedPos[playerid][0],gMedPos[playerid][1],gMedPos[playerid][2],gMedPos[playerid][3],gMedWorld[playerid],gMedInterior[playerid]);
    PositionSave(playerid);
    return 1;
}
stock MedicalClose(playerid)
{
    WeaponHolster(playerid);
    BetaMedicOff(playerid);BetaPatientClear(playerid);
    TaxiResetPlayer(playerid);LawUncuff(playerid);LawDutyOff(playerid);
    EcoJobCancel(playerid,"Meslek yaralanma nedeniyle iptal edildi.");
    ExamEnd(playerid,false,"");
    AnimInterrupt(playerid,true);
    AccessoryCancelEdit(playerid);
    CallFinish(playerid,4);
    DocumentAbort(playerid);
    if(gVehicleMode[playerid])VehicleClose(playerid,false);
    if(gMarketBiz[playerid])MarketClose(playerid);
    InvClose(playerid);BankClose(playerid);SavanaCefClose(playerid);ItemAnimStop(playerid,true);
    return 1;
}
stock MedicalApply(playerid)
{
    if(GetPlayerState(playerid)==PLAYER_STATE_WASTED)return 1;
    if(IsPlayerInAnyVehicle(playerid))RemovePlayerFromVehicle(playerid);
    MedicalMove(playerid);
    SetPlayerHealth(playerid,MedicalIsDown(playerid)?MED_GUARD_HP:float(gMedHP[playerid]));
    SetPlayerArmour(playerid,0.0);
    TogglePlayerControllable(playerid,false);
    if(MedicalIsDown(playerid))
    {
        MedicalGhost(playerid,true);
        ApplyAnimation(playerid,"PED","KO_skid_front",4.1,false,false,false,true,0,SYNC_ALL);
    }
    gMedPose[playerid]=true;
    return 1;
}
stock MedicalFinish(playerid,hp,bool:persist=true)
{
    if(persist&&!MedicalWrite(playerid,0,0,hp,gMedCause[playerid]))return 0;
    BetaPatientClear(playerid);MedicalGhost(playerid,false);
    gMedCode[playerid]=0;gMedUntil[playerid]=0;gMedHP[playerid]=hp;
    if(GetPlayerState(playerid)!=PLAYER_STATE_WASTED)
    {
        if(gMedPose[playerid])ClearAnimations(playerid,SYNC_ALL);
        MedicalMove(playerid);SetPlayerHealth(playerid,float(hp));TogglePlayerControllable(playerid,true);
        gMedPose[playerid]=false;HudSnapshot(playerid);
    }
    return 1;
}
stock MedicalLoad(playerid)
{
    new query[256];mysql_format(gDB,query,sizeof query,"SELECT condition_code,until_at,health,x,y,z,angle,world_id,interior_id,cause FROM character_medical WHERE character_id=%d",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,query);
    if(mysql_errno(gDB)!=0 || r==MYSQL_INVALID_CACHE){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return 0;}
    new rows=cache_num_rows();
    if(rows==1)
    {
        cache_get_value_name_int(0,"condition_code",gMedCode[playerid]);cache_get_value_name_int(0,"until_at",gMedUntil[playerid]);cache_get_value_name_int(0,"health",gMedHP[playerid]);
        cache_get_value_name_float(0,"x",gMedPos[playerid][0]);cache_get_value_name_float(0,"y",gMedPos[playerid][1]);cache_get_value_name_float(0,"z",gMedPos[playerid][2]);cache_get_value_name_float(0,"angle",gMedPos[playerid][3]);
        cache_get_value_name_int(0,"world_id",gMedWorld[playerid]);cache_get_value_name_int(0,"interior_id",gMedInterior[playerid]);cache_get_value_name_int(0,"cause",gMedCause[playerid]);
    }
    cache_delete(r);
    if(!rows){gMedCode[playerid]=0;gMedUntil[playerid]=0;gMedHP[playerid]=100;MedicalCapture(playerid);if(!MedicalWrite(playerid,0,0,100,0))return 0;}
    if(gMedCode[playerid]==MED_CK)return 0;
    gMedLoaded[playerid]=true;gMedPose[playerid]=false;
    if(gMedCode[playerid])
    {
        if(gMedUntil[playerid]<=gettime())return MedicalFinish(playerid,gMedCode[playerid]==MED_DOWN?20:100);
        MedicalApply(playerid);
        SendClientMessage(playerid,COLOR_INFO,"Savana | %s: %d saniye kaldi.",gMedCode[playerid]==MED_DOWN?"Yarali":"Tedavi",gMedUntil[playerid]-gettime());
    }
    else SetPlayerHealth(playerid,float(gMedHP[playerid]));
    return 1;
}
stock MedicalSave(playerid)
{
    if(!CharacterReady(playerid)||!gMedLoaded[playerid]||gMedCode[playerid]||GetPlayerState(playerid)==PLAYER_STATE_WASTED)return 1;
    new Float:hp;GetPlayerHealth(playerid,hp);
    new value=floatround(hp);
    if(value<1)return 1;
    if(value>100)value=100;
    if(value==gMedHP[playerid])return 1;
    new query[160];mysql_format(gDB,query,sizeof query,"UPDATE character_medical SET health=%d WHERE character_id=%d AND condition_code=0",value,gCharId[playerid]);
    if(!InvSQL(query))return 0;
    gMedHP[playerid]=value;return 1;
}
stock MedicalDown(playerid,cause)
{
    if(!CharacterReady(playerid))return 0;
    if(gMedCode[playerid]){gMedPose[playerid]=false;return 1;}
    MedicalCapture(playerid);
    new expiry=gettime()+MED_WAIT;
    if(!MedicalWrite(playerid,MED_DOWN,expiry,20,cause))return 0;
    gMedLoaded[playerid]=true;gMedCode[playerid]=MED_DOWN;gMedUntil[playerid]=expiry;gMedHP[playerid]=20;gMedCause[playerid]=cause;
    MedicalPrepareSpawn(playerid);
    MedicalClose(playerid);
    PositionRemember(playerid,gMedPos[playerid][0],gMedPos[playerid][1],gMedPos[playerid][2],gMedPos[playerid][3],gMedWorld[playerid],gMedInterior[playerid]);
    PositionSave(playerid);
    SendClientMessage(playerid,COLOR_ERROR,"Savana | Yaralandin. 2 dakika sonra 20 canla ayaga kalkacaksin. Saglik ekibi: /112.");
    return 1;
}
stock MedicalNear(playerid)
{
    return CharacterReady(playerid) && GetPlayerState(playerid)==PLAYER_STATE_ONFOOT && GetPlayerVirtualWorld(playerid)==0 && GetPlayerInterior(playerid)==0 && IsPlayerInRangeOfPoint(playerid,3.5,gMedMarker[0],gMedMarker[1],gMedMarker[2]);
}
stock MedicalInteract(playerid)
{
    if(!MedicalNear(playerid))return 0;
    if(MedicalBlocked(playerid))return 1;
    if(!AdminIdle(playerid)||!gBankReady[playerid]){SendClientMessage(playerid,COLOR_ERROR,"Savana | Once acik islemleri kapat.");return 1;}
    new Float:hp;GetPlayerHealth(playerid,hp);
    if(hp>=100.0){SendClientMessage(playerid,COLOR_INFO,"Savana | Canin dolu, tedavi gerekmiyor.");return 1;}
    if(!InvSQL("START TRANSACTION"))return 1;
    new cash,bank;
    if(!MarketWallet(playerid,cash,bank)||cash<MED_PRICE){InvSQL("ROLLBACK");SendClientMessage(playerid,COLOR_ERROR,"Savana | Tedavi icin $3000 nakit gerekli.");return 1;}
    MedicalHospitalPos(playerid);
    new expiry=gettime()+MED_TREAT_TIME,health=floatround(hp);
    if(health<1)health=1;
    if(!MarketWriteWallet(playerid,cash-MED_PRICE,bank)||!MedicalWrite(playerid,MED_TREAT,expiry,health,0)||!GovernmentPost(playerid,MED_PRICE,"hospital")||!InvSQL("COMMIT"))
    {InvSQL("ROLLBACK");SendClientMessage(playerid,COLOR_ERROR,"Savana | Tedavi baslatilamadi, para alinmadi.");return 1;}
    gMedCode[playerid]=MED_TREAT;gMedUntil[playerid]=expiry;gMedHP[playerid]=health;gMedCause[playerid]=0;
    MarketWalletHUD(playerid,cash-MED_PRICE,bank);MedicalApply(playerid);
    SendClientMessage(playerid,COLOR_INFO,"Savana | All Saints: $3000 odendi. Tedavi 5 dakika surecek.");return 1;
}
stock MedicalStart()
{
    if(!DatabaseReady())return 0;
    gMedPickup=CreatePickup(1240,1,gMedMarker[0],gMedMarker[1],gMedMarker[2],0);
    gMedLabel=Create3DTextLabel("All Saints General Hospital\nY - Tedavi ($3000 / 5 dk)",0xD8B474FF,gMedMarker[0],gMedMarker[1],gMedMarker[2]+0.7,12.0,0,true);
    gMedTimer=SetTimer("MedicalTick",1000,true);
    return gMedTimer!=0;
}
stock MedicalStop()
{
    if(gMedTimer)KillTimer(gMedTimer);
    DestroyPickup(gMedPickup);Delete3DTextLabel(gMedLabel);
    for(new i,slotLimit=PlayerSlotLimit();i<slotLimit;i++)
    {
        if(!IsPlayerConnected(i)||IsPlayerNPC(i))continue;
        MedicalGhost(i,false);
        MedicalSave(i);
    }
    return 1;
}
public MedicalTick()
{
    new savePhase=gMedTick;
    gMedTick=(gMedTick+1)%30;
    new now=gettime();
    for (new i, slotLimit = PlayerSlotLimit(); i < slotLimit; i++)
    {
        if(!gMedLoaded[i] || (!gMedCode[i] && i%30!=savePhase))continue;
        if(!CharacterReady(i)||!IsPlayerConnected(i)||IsPlayerNPC(i))continue;
        if(!gMedCode[i]){MedicalSave(i);continue;}
        if(gMedCode[i]==MED_CK||gMedRespawnPending[i])continue;
        if(!gMedPose[i])
        {
            new PLAYER_STATE:playerState=GetPlayerState(i);
            if(playerState==PLAYER_STATE_WASTED||playerState==PLAYER_STATE_NONE||playerState==PLAYER_STATE_SPECTATING)
            {
                MedicalQueueRespawn(i);
                continue;
            }
        }
        if(now>=gMedUntil[i])
        {
            new hp=gMedCode[i]==MED_DOWN?20:100;
            if(MedicalFinish(i,hp))SendClientMessage(i,COLOR_INFO,hp==20?"Savana | Ayaga kalktin. Canin 20.":"Savana | Tedavi tamamlandi. Canin 100.");
        }
        else
        {
            if(!gMedPose[i])MedicalApply(i);
            if(gMedCode[i]==MED_DOWN)
            {
                new remaining[64];
                format(remaining,sizeof remaining,"~r~YARALANDIN~n~~w~KALAN: %d SANIYE",gMedUntil[i]-now);
                GameTextForPlayer(i,remaining,1100,3);
            }
        }
    }
    return 1;
}
stock MedicalAdminCommand(playerid,const cmdtext[])
{
    new cursor,cmd[24],arg[24],op;
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/yarala",true))op=1;
    else if(!strcmp(cmd,"/iyilestir",true))op=2;
    else if(!strcmp(cmd,"/canlandir",true))op=3;
    else if(!strcmp(cmd,"/hastaneyegonder",true))op=4;
    else if(!strcmp(cmd,"/ck",true))op=5;
    else return 0;
    new level=AdminLevel(playerid);
    if(!level||!CharacterReady(playerid)||(op==5&&level<ADMIN_OWNER))return AdminNotice(playerid,"Yetki gerekli.");
    if(!AdminArg(cmdtext,cursor,arg,sizeof arg)||!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"Oyuncu ID girin.");
    new target=AdminNumber(arg,MAX_PLAYERS-1);
    if(!AdminTarget(target)||!gMedLoaded[target]||(target!=playerid&&AdminLevel(target)>=level)||gMedCode[target]==MED_CK)return AdminNotice(playerid,"Gecersiz hedef veya yetki.");
    if(op==5)
    {
        gMedCKTarget[playerid]=target;gMedCKGeneration[playerid]=gGeneration[target];gMedCKChar[playerid]=gCharId[target];gMedCKExpiry[playerid]=gettime()+30;
        new prompt[160];format(prompt,sizeof prompt,"%s karakteri kalici olarak kapatilacak. Esyalar ve kayitlar silinmez. Onayliyor musunuz?",gCharName[target]);
        ShowPlayerDialog(playerid,MED_DIALOG,DIALOG_STYLE_MSGBOX,"Savana | CK onayi",prompt,"Onayla","Vazgec");return 1;
    }
    if(op==1&&gMedCode[target])return AdminNotice(playerid,"Hedef zaten yarali veya tedavide.");
    if(op==3&&gMedCode[target]!=MED_DOWN)return AdminNotice(playerid,"Hedef yarali degil.");
    if(gMedRespawnTimer[target] || GetPlayerState(target)==PLAYER_STATE_WASTED || gBankPhase[target]==BANK_WRITING)return AdminNotice(playerid,"Hedefin islemi devam ediyor.");
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"DB mesgul.");
    if(!AdminAudit(playerid,target,cmd[1]))return AdminRollback(playerid,"Islem loglanamadi.");
    if(op==1)
    {
        MedicalCapture(target);
        new expiry=gettime()+MED_WAIT;
        if(!MedicalWrite(target,MED_DOWN,expiry,20,0)||!InvSQL("COMMIT"))return AdminRollback(playerid,"Yaralama kaydedilemedi.");
        gMedCode[target]=MED_DOWN;gMedUntil[target]=expiry;gMedHP[target]=20;gMedCause[target]=0;
        MedicalClose(target);MedicalApply(target);
        SendClientMessage(target,COLOR_ERROR,"Savana | Yetkili yaralanma testi baslatti.");
    }
    else if(op==4)
    {
        if(gMedCode[target]==MED_TREAT)return AdminRollback(playerid,"Tedavi zaten devam ediyor.");
        MedicalHospitalPos(target);
        if(!MedicalWrite(target,gMedCode[target],gMedUntil[target],gMedHP[target],gMedCause[target])||!InvSQL("COMMIT"))return AdminRollback(playerid,"Sevk kaydedilemedi.");
        MedicalClose(target);if(IsPlayerInAnyVehicle(target))RemovePlayerFromVehicle(target);
        if(gMedCode[target])MedicalApply(target);else MedicalMove(target);
        SendClientMessage(target,COLOR_INFO,"Savana | Yetkili sizi All Saints hastanesine goturdu. Tedavi Y ile istege bagli.");
    }
    else
    {
        if(!gMedCode[target])MedicalCapture(target);
        new hp=op==3?20:100;
        if(!MedicalWrite(target,0,0,hp,gMedCause[target])||!InvSQL("COMMIT"))return AdminRollback(playerid,"Saglik kaydedilemedi.");
        MedicalGhost(target,false);
        gMedCode[target]=0;gMedUntil[target]=0;gMedHP[target]=hp;
        if(gMedPose[target])ClearAnimations(target,SYNC_ALL);
        gMedPose[target]=false;TogglePlayerControllable(target,true);SetPlayerHealth(target,float(hp));HudSnapshot(target);
        SendClientMessage(target,COLOR_INFO,"Savana | Yetkili saglik durumunu guncelledi.");
    }
    return AdminNotice(playerid,"Saglik islemi kaydedildi.");
}
stock MedicalDialog(playerid,dialogid,response)
{
    if(dialogid!=MED_DIALOG)return 0;
    new target=gMedCKTarget[playerid],generation=gMedCKGeneration[playerid],cid=gMedCKChar[playerid],expiry=gMedCKExpiry[playerid];
    gMedCKTarget[playerid]=INVALID_PLAYER_ID;gMedCKExpiry[playerid]=0;
    if(!response)return 1;
    if(expiry<gettime()||AdminLevel(playerid)<ADMIN_OWNER||!CharacterReady(playerid)||!AdminTarget(target)||gGeneration[target]!=generation||gCharId[target]!=cid||(target!=playerid&&AdminLevel(target)>=ADMIN_OWNER)||gMedCode[target]==MED_CK)return AdminNotice(playerid,"CK onayi gecersiz veya hedef degisti.");
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"DB mesgul.");
    MedicalCapture(target);
    if(!MedicalWrite(target,MED_CK,0,1,0)||!AdminAudit(playerid,target,"ck",0,0,"confirmed")||!InvSQL("COMMIT"))return AdminRollback(playerid,"CK kaydedilemedi.");
    MedicalGhost(target,false);
    gMedCode[target]=MED_CK;MedicalClose(target);
    SendClientMessage(target,COLOR_ERROR,"Savana | Karakterin yonetim onayi ile kalici olarak kapatildi.");Kick(target);
    return AdminNotice(playerid,"CK kaydedildi. Karakter ve varliklar arsivde kalir.");
}

