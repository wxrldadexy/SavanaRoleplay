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
#define MED_IN_X (1256.1700)
#define MED_IN_Y (-1284.5033)
#define MED_IN_Z (1061.1492)
#define MED_IN_A (267.0381)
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
#define MED_WOUND_PARTS (8)
#define MED_WOUND_DIALOG (4972)
new const gMedBodyParts[MED_WOUND_PARTS][]={"Diger / belirsiz","Govde","Karin / kasik","Sol kol","Sag kol","Sol bacak","Sag bacak","Bas"};
new gMedWoundDamage[MAX_PLAYERS][MED_WOUND_PARTS],gMedWoundWeapon[MAX_PLAYERS][MED_WOUND_PARTS];
new gMedCarryTarget[MAX_PLAYERS],gMedCarriedBy[MAX_PLAYERS],gMedCarryTimer;
new gMedCarryGeneration[MAX_PLAYERS],gMedCarryWorld[MAX_PLAYERS],gMedCarryInterior[MAX_PLAYERS],gMedCarrySave[MAX_PLAYERS];
new Float:gMedCarryLast[MAX_PLAYERS][3];
forward MedicalCarryTick();
forward MedicalCarryDetach(playerid,bool:save=true);
stock MedicalWoundClear(playerid)
{
    gEmsInterventions[playerid]=0;
    for(new i;i<MED_WOUND_PARTS;i++){gMedWoundDamage[playerid][i]=0;gMedWoundWeapon[playerid][i]=0;}
    return 1;
}
stock MedicalWoundEncode(playerid,output[],size)
{
    output[0]=EOS;
    new row[26];
    for(new i;i<MED_WOUND_PARTS;i++)
    {
        format(row,sizeof row,"%d,%d;",gMedWoundDamage[playerid][i],gMedWoundWeapon[playerid][i]);
        strcat(output,row,size);
    }
    return 1;
}
stock MedicalWoundDecode(playerid,const input[])
{
    MedicalWoundClear(playerid);
    new value,part,phase;
    for(new i;input[i]&&part<MED_WOUND_PARTS;i++)
    {
        if(input[i]>='0'&&input[i]<='9'){value=value*10+input[i]-'0';if(value>9999){MedicalWoundClear(playerid);return 0;}}
        else if(input[i]==','&&!phase){gMedWoundDamage[playerid][part]=value;value=0;phase=1;}
        else if(input[i]==';'&&phase){gMedWoundWeapon[playerid][part++]=value;value=0;phase=0;}
        else {MedicalWoundClear(playerid);return 0;}
    }
    return 1;
}
stock MedicalWoundRecord(playerid,Float:amount,weapon,bodypart)
{
    if(!CharacterReady(playerid)||!gMedLoaded[playerid]||gMedCode[playerid]||amount<=0.0)return 1;
    new part=(bodypart>=3&&bodypart<=9)?bodypart-2:0;
    new value=floatround(amount,floatround_ceil);if(value>1000)value=1000;
    gMedWoundDamage[playerid][part]+=value;
    if(gMedWoundDamage[playerid][part]>9999)gMedWoundDamage[playerid][part]=9999;
    gMedWoundWeapon[playerid][part]=weapon>=0&&weapon<=255?weapon:0;
    return 1;
}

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
    if(gMedCarryTarget[playerid]||gMedCarriedBy[playerid])return 0;
    if(TransitionActive(playerid)||(hittype==BULLET_HIT_TYPE_PLAYER&&TransitionActive(hitid)))return 0;
    if(LawRestricted(playerid)||!WeaponSpendShot(playerid,weaponid))return 0;
    if(hittype==BULLET_HIT_TYPE_PLAYER && hitid>=0 && hitid<MAX_PLAYERS && MedicalIsDown(hitid))return 0;
    if(_:weaponid>=22&&_:weaponid<=34)DispatchShot(playerid);
    return 1;
}
public OnPlayerTakeDamage(playerid,issuerid,Float:amount,WEAPON:weaponid,bodypart)
{
    if(TransitionDamage(playerid,issuerid,amount))return 1;
    if(gMedCarryTarget[playerid])MedicalCarryDetach(playerid);
    MedicalWoundRecord(playerid,amount,_:weaponid,bodypart);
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
    EmsTransportDetach(playerid,false);MedicalCarryDetach(playerid);MedicalWoundClear(playerid);
    MedicalGhost(playerid,false);
    MedicalCancelRespawn(playerid);
    gMedCode[playerid]=0;gMedUntil[playerid]=0;gMedHP[playerid]=100;gMedCause[playerid]=0;
    gMedLoaded[playerid]=false;gMedPose[playerid]=false;gMedCKTarget[playerid]=INVALID_PLAYER_ID;gMedCKExpiry[playerid]=0;
    return 1;
}
stock MedicalWrite(playerid,code,expiry,hp,cause)
{
    new query[1024],wounds[180];
    if(code==MED_DOWN)MedicalWoundEncode(playerid,wounds,sizeof wounds);
    mysql_format(gDB,query,sizeof query,"INSERT INTO character_medical(character_id,condition_code,until_at,health,x,y,z,angle,world_id,interior_id,cause,wound_data) VALUES(%d,%d,%d,%d,%f,%f,%f,%f,%d,%d,%d,'%e') ON DUPLICATE KEY UPDATE condition_code=VALUES(condition_code),until_at=VALUES(until_at),health=VALUES(health),x=VALUES(x),y=VALUES(y),z=VALUES(z),angle=VALUES(angle),world_id=VALUES(world_id),interior_id=VALUES(interior_id),cause=VALUES(cause),wound_data=VALUES(wound_data)",gCharId[playerid],code,expiry,hp,gMedPos[playerid][0],gMedPos[playerid][1],gMedPos[playerid][2],gMedPos[playerid][3],gMedWorld[playerid],gMedInterior[playerid],cause,wounds);
    return InvSQL(query)?1:0;
}
stock bool:MedicalCarryActive(playerid)
{
    return gMedCarryTarget[playerid]!=0;
}
stock bool:MedicalCarryReady(carrier,target)
{
    return carrier>=0&&carrier<MAX_PLAYERS&&target>=0&&target<MAX_PLAYERS&&carrier!=target
        &&IsPlayerConnected(carrier)&&IsPlayerConnected(target)&&CharacterReady(carrier)&&CharacterReady(target)
        &&AdminIdle(carrier)&&!LawRestricted(target)&&GetPlayerState(carrier)==PLAYER_STATE_ONFOOT
        &&MedicalIsDown(target)&&gMedPose[target]&&!gMedRespawnPending[target]&&GetPlayerState(target)==PLAYER_STATE_ONFOOT
        &&!TransitionActive(carrier)&&!TransitionActive(target)&&!AdminFlyActive(carrier)
        &&GetPlayerVirtualWorld(carrier)==GetPlayerVirtualWorld(target)&&GetPlayerInterior(carrier)==GetPlayerInterior(target);
}
stock MedicalCarryDetach(playerid,bool:save=true)
{
    new carrier=playerid,target=gMedCarryTarget[playerid]-1;
    if(target<0){carrier=gMedCarriedBy[playerid]-1;target=playerid;}
    if(carrier<0||carrier>=MAX_PLAYERS||target<0||target>=MAX_PLAYERS)return 1;
    if(gMedCarryTarget[carrier]!=target+1||gMedCarriedBy[target]!=carrier+1)
    {gMedCarryTarget[playerid]=0;gMedCarriedBy[playerid]=0;return 1;}
    gMedCarryTarget[carrier]=0;gMedCarriedBy[target]=0;EmsStretcherRelease(carrier);
    if(IsPlayerConnected(carrier))
    {
        if(GetPlayerSpecialAction(carrier)==SPECIAL_ACTION_CARRY)SetPlayerSpecialAction(carrier,SPECIAL_ACTION_NONE);
        SendClientMessage(carrier,COLOR_INFO,"Savana | Yarali tasima sona erdi.");
    }
    // gMedPos is always the last safe ground location, not the lifted visual position.
    if(gCharId[target]>0&&gMedLoaded[target]&&MedicalIsDown(target))
    {
        if(save)MedicalWrite(target,MED_DOWN,gMedUntil[target],gMedHP[target],gMedCause[target]);
        if(IsPlayerConnected(target)&&GetPlayerState(target)==PLAYER_STATE_ONFOOT)
        {
            SetPlayerPos(target,gMedPos[target][0],gMedPos[target][1],gMedPos[target][2]);
            SetPlayerFacingAngle(target,gMedPos[target][3]);TogglePlayerControllable(target,false);
            ApplyAnimation(target,"PED","KO_skid_front",4.1,false,false,false,true,0,SYNC_ALL);
            PositionRemember(target,gMedPos[target][0],gMedPos[target][1],gMedPos[target][2],gMedPos[target][3],gMedWorld[target],gMedInterior[target]);
            if(save)PositionSave(target);
            SendClientMessage(target,COLOR_INFO,"Savana | Yere birakildin.");
        }
    }
    return 1;
}
stock MedicalCarryStart(playerid,target)
{
    if(!MedicalCarryReady(playerid,target)||gMedCarryTarget[playerid]||gMedCarriedBy[playerid]||gMedCarriedBy[target]||gMedCarryTarget[target]||GetPlayerSpecialAction(playerid)!=SPECIAL_ACTION_NONE||GetPlayerSkin(playerid)==0||CallMode(playerid))
        return AdminNotice(playerid,"Yakin, uygun ve yerde yarali oyuncu gerekli. CJ skin tasima desteklemiyor.");
    new Float:x,Float:y,Float:z,aWorld=GetPlayerVirtualWorld(playerid),aInt=GetPlayerInterior(playerid);
    GetPlayerPos(playerid,x,y,z);
    if(!IsPlayerInRangeOfPoint(target,2.5,x,y,z))return AdminNotice(playerid,"Yaraliya yaklasin.");
    AnimInterrupt(playerid,true);WeaponHolster(playerid);
    SetPlayerArmedWeapon(playerid,WEAPON_FIST);
    gMedCarryTarget[playerid]=target+1;gMedCarriedBy[target]=playerid+1;
    gMedCarryGeneration[playerid]=gGeneration[target];gMedCarryWorld[playerid]=aWorld;gMedCarryInterior[playerid]=aInt;
    gMedCarryLast[playerid][0]=x;gMedCarryLast[playerid][1]=y;gMedCarryLast[playerid][2]=z;gMedCarrySave[playerid]=gettime();
    SetPlayerSpecialAction(playerid,SPECIAL_ACTION_CARRY);
    TogglePlayerControllable(target,false);
    ApplyAnimation(target,"PED","KO_skid_front",4.1,false,false,false,true,0,SYNC_ALL);
    SendClientMessage(target,COLOR_INFO,"Savana | Bir oyuncu seni tasiyor.");
    RPChatSend(playerid,RP_ME,"Yerdeki yaralının yanına eğilerek onu dikkatlice kollarına alır.",true);
    return AdminNotice(playerid,"Yarali tasiyorsun. Birakmak icin /yaralibirak.");
}
public MedicalCarryTick()
{
    for(new carrier,limit=PlayerSlotLimit();carrier<limit;carrier++)
    {
        new target=gMedCarryTarget[carrier]-1;if(target<0)continue;
        if(!MedicalCarryReady(carrier,target)||gMedCarryGeneration[carrier]!=gGeneration[target]||GetPlayerVirtualWorld(carrier)!=gMedCarryWorld[carrier]||GetPlayerInterior(carrier)!=gMedCarryInterior[carrier]||GetPlayerSpecialAction(carrier)!=SPECIAL_ACTION_CARRY)
        {MedicalCarryDetach(carrier);continue;}
        new Float:x,Float:y,Float:z,Float:a;GetPlayerPos(carrier,x,y,z);GetPlayerFacingAngle(carrier,a);
        new Float:dx=x-gMedCarryLast[carrier][0],Float:dy=y-gMedCarryLast[carrier][1],Float:dz=z-gMedCarryLast[carrier][2];
        if(dx*dx+dy*dy+dz*dz>4.0||floatabs(dz)>0.8||!PositionValid(x,y,z,a,gMedCarryWorld[carrier],gMedCarryInterior[carrier]))
        {MedicalCarryDetach(carrier);continue;}
        gMedCarryLast[carrier][0]=x;gMedCarryLast[carrier][1]=y;gMedCarryLast[carrier][2]=z;
        new Float:offset=gEmsStretcher[carrier]?1.2:0.55;
        new Float:px=x-floatsin(a,degrees)*offset,Float:py=y+floatcos(a,degrees)*offset;
        gMedPos[target][0]=x;gMedPos[target][1]=y;gMedPos[target][2]=z;gMedPos[target][3]=a;
        gMedWorld[target]=gMedCarryWorld[carrier];gMedInterior[target]=gMedCarryInterior[carrier];
        SetPlayerPos(target,px,py,z+0.55);SetPlayerFacingAngle(target,a);
        if(!GetPlayerAnimationIndex(target))ApplyAnimation(target,"PED","KO_skid_front",4.1,false,false,false,true,0,SYNC_ALL);
        if(gettime()-gMedCarrySave[carrier]>=5)
        {MedicalWrite(target,MED_DOWN,gMedUntil[target],gMedHP[target],gMedCause[target]);gMedCarrySave[carrier]=gettime();}
    }
    return 1;
}
stock MedicalCarryKeys(playerid,KEY:newkeys)
{
    if(!MedicalCarryActive(playerid))return 0;
    if((newkeys&KEY_SPRINT)||(newkeys&KEY_JUMP)||(newkeys&KEY_FIRE)||(newkeys&KEY_SECONDARY_ATTACK))
    {
        SetPlayerVelocity(playerid,0.0,0.0,0.0);
        SetPlayerArmedWeapon(playerid,WEAPON_FIST);
        return 1;
    }
    return 1; // Do not let Y open a door, vehicle or interaction while carrying.
}
stock MedicalInspect(playerid,target)
{
    if(target<0||target>=MAX_PLAYERS||!IsPlayerConnected(target)||!CharacterReady(target)||!MedicalIsDown(target)||!gMedPose[target])
        return AdminNotice(playerid,"Yerdeki yarali oyuncuyu secin.");
    new Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
    if(GetPlayerVirtualWorld(playerid)!=GetPlayerVirtualWorld(target)||GetPlayerInterior(playerid)!=GetPlayerInterior(target)||!IsPlayerInRangeOfPoint(target,3.0,x,y,z))
        return AdminNotice(playerid,"Yaraliya yaklasin.");
    new body[1024],row[100],name[25],weapon[32],count;
    CharDisplayName(gCharName[target],name,sizeof name);
    format(body,sizeof body,"Yarali: %s (ID %d)\nKalan sure: %d saniye\n\nBolge | Alinan hasar | Son neden\n",name,target,gMedUntil[target]>gettime()?gMedUntil[target]-gettime():0);
    for(new i;i<MED_WOUND_PARTS;i++)if(gMedWoundDamage[target][i]>0)
    {
        weapon[0]=EOS;if(gMedWoundWeapon[target][i]<=46)GetWeaponName(WEAPON:gMedWoundWeapon[target][i],weapon,sizeof weapon);
        if(!weapon[0])format(weapon,sizeof weapon,"Neden kodu %d",gMedWoundWeapon[target][i]);
        format(row,sizeof row,"%s | %d | %s\n",gMedBodyParts[i],gMedWoundDamage[target][i],weapon);strcat(body,row,sizeof body);count++;
    }
    if(!count){format(row,sizeof row,"Bolgesel kayit bulunamadi. Yaralanma neden kodu: %d.",gMedCause[target]);strcat(body,row,sizeof body);}
    ShowPlayerDialog(playerid,MED_WOUND_DIALOG,DIALOG_STYLE_MSGBOX,"Savana | Hasarlar",body,"Kapat","");
    return 1;
}
stock MedicalPlayerCommand(playerid,const cmdtext[])
{
    new cursor,cmd[24],arg[12];
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/yaralibirak",true))
    {
        if(!MedicalCarryActive(playerid))return AdminNotice(playerid,"Kimseyi tasimiyorsun.");
        RPChatSend(playerid,RP_ME,"Taşıdığı yaralıyı dikkatlice yere bırakır.",true);
        return MedicalCarryDetach(playerid);
    }
    new bool:inspect=!strcmp(cmd,"/hasarlar",true);
    if(!inspect&&strcmp(cmd,"/yaralitasi",true))return 0;
    if(!CharacterReady(playerid)||(!AdminIdle(playerid)&&!(inspect&&MedicalIsDown(playerid))))return AdminNotice(playerid,"Once diger islemleri kapatin.");
    if(!AdminArg(cmdtext,cursor,arg,sizeof arg)||!AdminEnd(cmdtext,cursor))
    {
        if(inspect&&MedicalIsDown(playerid)&&AdminEnd(cmdtext,cursor))return MedicalInspect(playerid,playerid);
        return SendClientMessage(playerid,COLOR_INFO,"Kullanim: %s [oyuncu ID]",cmd);
    }
    new target=AdminNumber(arg,MAX_PLAYERS-1);if(target<0)return AdminNotice(playerid,"Gecersiz oyuncu ID.");
    if(inspect){if(MedicalIsDown(playerid)&&target!=playerid)return AdminNotice(playerid,"Yaraliyken sadece kendi hasarlarini gorebilirsin.");return MedicalInspect(playerid,target);}
    return MedicalCarryStart(playerid,target);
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
    if(HospitalEnsurePlayerMap(playerid))
    {
        gMedPos[playerid][0]=MED_IN_X;gMedPos[playerid][1]=MED_IN_Y;gMedPos[playerid][2]=MED_IN_Z;gMedPos[playerid][3]=MED_IN_A;gMedWorld[playerid]=HOSPITAL_WORLD;gMedInterior[playerid]=0;
    }
    else {gMedPos[playerid][0]=MED_X;gMedPos[playerid][1]=MED_Y;gMedPos[playerid][2]=MED_Z;gMedPos[playerid][3]=90.0;gMedWorld[playerid]=0;gMedInterior[playerid]=0;}
    return 1;
}
stock MedicalMove(playerid)
{
    if(gMedWorld[playerid]==HOSPITAL_WORLD&&!HospitalEnsurePlayerMap(playerid))
    {
        HospitalExteriorPosition(gMedPos[playerid][0],gMedPos[playerid][1],gMedPos[playerid][2],gMedPos[playerid][3]);
        gMedWorld[playerid]=0;gMedInterior[playerid]=0;
    }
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
    MedicalCarryDetach(playerid);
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
    EmsTransportDetach(playerid);
    MedicalCarryDetach(playerid);
    if(persist&&!MedicalWrite(playerid,0,0,hp,gMedCause[playerid]))return 0;
    if(gMedCode[playerid]==MED_TREAT)EmsTreatmentClosed(playerid);
    BetaPatientClear(playerid);MedicalGhost(playerid,false);
    gMedCode[playerid]=0;gMedUntil[playerid]=0;gMedHP[playerid]=hp;MedicalWoundClear(playerid);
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
    new query[256];mysql_format(gDB,query,sizeof query,"SELECT condition_code,until_at,health,x,y,z,angle,world_id,interior_id,cause,wound_data FROM character_medical WHERE character_id=%d",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,query);
    if(mysql_errno(gDB)!=0 || r==MYSQL_INVALID_CACHE){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return 0;}
    new rows=cache_num_rows();
    if(rows==1)
    {
        cache_get_value_name_int(0,"condition_code",gMedCode[playerid]);cache_get_value_name_int(0,"until_at",gMedUntil[playerid]);cache_get_value_name_int(0,"health",gMedHP[playerid]);
        cache_get_value_name_float(0,"x",gMedPos[playerid][0]);cache_get_value_name_float(0,"y",gMedPos[playerid][1]);cache_get_value_name_float(0,"z",gMedPos[playerid][2]);cache_get_value_name_float(0,"angle",gMedPos[playerid][3]);
        cache_get_value_name_int(0,"world_id",gMedWorld[playerid]);cache_get_value_name_int(0,"interior_id",gMedInterior[playerid]);cache_get_value_name_int(0,"cause",gMedCause[playerid]);
        new wounds[180];cache_get_value_name(0,"wound_data",wounds,sizeof wounds);if(gMedCode[playerid]==MED_DOWN)MedicalWoundDecode(playerid,wounds);
    }
    cache_delete(r);
    if(!rows){gMedCode[playerid]=0;gMedUntil[playerid]=0;gMedHP[playerid]=100;MedicalCapture(playerid);if(!MedicalWrite(playerid,0,0,100,0))return 0;}
    if(gMedCode[playerid]==MED_CK)return 0;
    gMedLoaded[playerid]=true;gMedPose[playerid]=false;
    if(gMedCode[playerid])
    {
        if(gMedUntil[playerid]<=gettime())return MedicalFinish(playerid,gMedCode[playerid]==MED_DOWN?20:gMedCause[playerid]==EMS_EXAM_CAUSE?gMedHP[playerid]:100);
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
    if(!CharacterReady(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerInterior(playerid)!=0)return 0;
    if(HospitalClientReady(playerid))return GetPlayerVirtualWorld(playerid)==HOSPITAL_WORLD&&IsPlayerInRangeOfPoint(playerid,1.6,MED_IN_X,MED_IN_Y,MED_IN_Z);
    return GetPlayerVirtualWorld(playerid)==0&&IsPlayerInRangeOfPoint(playerid,3.5,gMedMarker[0],gMedMarker[1],gMedMarker[2]);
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
    gMedCarryTimer=SetTimer("MedicalCarryTick",160,true);
    return gMedTimer!=0&&gMedCarryTimer!=0;
}
stock MedicalMarkerInterior()
{
    DestroyPickup(gMedPickup);Delete3DTextLabel(gMedLabel);
    gMedPickup=CreatePickup(1240,1,MED_IN_X,MED_IN_Y,MED_IN_Z,HOSPITAL_WORLD);
    gMedLabel=Create3DTextLabel("All Saints - Tedavi\nY - Tedavi ($3000 / 5 dk)",0xD8B474FF,MED_IN_X,MED_IN_Y,MED_IN_Z+0.6,6.0,HOSPITAL_WORLD,true);
    return 1;
}
stock MedicalStop()
{
    if(gMedTimer)KillTimer(gMedTimer);
    if(gMedCarryTimer)KillTimer(gMedCarryTimer);gMedCarryTimer=0;
    for(new i,limit=PlayerSlotLimit();i<limit;i++)MedicalCarryDetach(i);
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
            new hp=gMedCode[i]==MED_DOWN?20:gMedCause[i]==EMS_EXAM_CAUSE?gMedHP[i]:100;
            new bool:down=MedicalIsDown(i)!=0;
            if(MedicalFinish(i,hp))SendClientMessage(i,COLOR_INFO,down?"Savana | Ayaga kalktin. Canin 20.":"Savana | Tedavi tamamlandi.");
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
    MedicalCarryDetach(target);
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
        gMedCode[target]=0;gMedUntil[target]=0;gMedHP[target]=hp;MedicalWoundClear(target);
        if(gMedPose[target])ClearAnimations(target,SYNC_ALL);
        gMedPose[target]=false;TogglePlayerControllable(target,true);SetPlayerHealth(target,float(hp));HudSnapshot(target);
        SendClientMessage(target,COLOR_INFO,"Savana | Yetkili saglik durumunu guncelledi.");
    }
    return AdminNotice(playerid,"Saglik islemi kaydedildi.");
}
stock MedicalDialog(playerid,dialogid,response)
{
    if(dialogid==MED_WOUND_DIALOG)return 1;
    if(dialogid!=MED_DIALOG)return 0;
    new target=gMedCKTarget[playerid],generation=gMedCKGeneration[playerid],cid=gMedCKChar[playerid],expiry=gMedCKExpiry[playerid];
    gMedCKTarget[playerid]=INVALID_PLAYER_ID;gMedCKExpiry[playerid]=0;
    if(!response)return 1;
    if(expiry<gettime()||AdminLevel(playerid)<ADMIN_OWNER||!CharacterReady(playerid)||!AdminTarget(target)||gGeneration[target]!=generation||gCharId[target]!=cid||(target!=playerid&&AdminLevel(target)>=ADMIN_OWNER)||gMedCode[target]==MED_CK)return AdminNotice(playerid,"CK onayi gecersiz veya hedef degisti.");
    MedicalCarryDetach(target);
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"DB mesgul.");
    MedicalCapture(target);
    if(!MedicalWrite(target,MED_CK,0,1,0)||!AdminAudit(playerid,target,"ck",0,0,"confirmed")||!InvSQL("COMMIT"))return AdminRollback(playerid,"CK kaydedilemedi.");
    MedicalGhost(target,false);
    gMedCode[target]=MED_CK;MedicalClose(target);
    SendClientMessage(target,COLOR_ERROR,"Savana | Karakterin yonetim onayi ile kalici olarak kapatildi.");Kick(target);
    return AdminNotice(playerid,"CK kaydedildi. Karakter ve varliklar arsivde kalir.");
}

