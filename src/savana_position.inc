// Save last playable location only. Never save the character selection scene.
new bool:gPositionArmed[MAX_PLAYERS], bool:gPositionCached[MAX_PLAYERS], bool:gPositionDirty[MAX_PLAYERS];
new Float:gPositionXYZ[MAX_PLAYERS][4];
#define POSITION_SAVE_SECONDS (60)
new gPositionWorld[MAX_PLAYERS], gPositionInterior[MAX_PLAYERS], gPositionLast[MAX_PLAYERS], gPositionTimer,gPositionSavePhase;
forward PositionAutosave();
stock PositionReset(playerid)
{
    gPositionArmed[playerid] = false;
    gPositionCached[playerid] = false;
    gPositionDirty[playerid] = false;
    gPositionLast[playerid] = 0;
}
stock bool:PositionValid(Float:x,Float:y,Float:z,Float:a,world,interior)
{
    if (!(x >= -3000.0 && x <= 3000.0 && y >= -3000.0 && y <= 3000.0 && z >= -100.0 && z <= 2000.0 && a >= 0.0 && a <= 360.0)) return false;
    if (world == 0 && interior == 0) return true;
    if (HospitalPosition(world,interior,x,y,z)) return true;
    if (LawPosition(world,interior,x,y,z)) return true;
    if (BincoPosition(world,interior,x,y,z)) return true;
    if (AmmuPosition(world,interior,x,y,z)) return true;
    if (EcoBusinessPosition(world,interior,x,y,z)) return true;
    if (HousePositionValid(world,interior)) return HousePositionCoordinates(world,x,y,z)!=0;
    return world > MARKET_WORLD && world <= MARKET_WORLD+MARKET_COUNT && PublicPointActive(0,world-MARKET_WORLD-1) && interior == MARKET_INTERIOR && z > 990.0 && z < 1020.0 && x > -60.0 && x < 10.0 && y > -220.0 && y < -140.0;
}
// Server-approved transitions update the cache immediately, even before the next client update.
stock PositionRemember(playerid,Float:x,Float:y,Float:z,Float:a,world,interior)
{
    if (world==JAIL_WORLD || !gPositionArmed[playerid] || !CharacterReady(playerid) || !PositionValid(x,y,z,a,world,interior)) return 0;
    if(!gPositionCached[playerid]||gPositionXYZ[playerid][0]!=x||gPositionXYZ[playerid][1]!=y||gPositionXYZ[playerid][2]!=z||gPositionXYZ[playerid][3]!=a||gPositionWorld[playerid]!=world||gPositionInterior[playerid]!=interior)gPositionDirty[playerid]=true;
    gPositionXYZ[playerid][0]=x;
    gPositionXYZ[playerid][1]=y;
    gPositionXYZ[playerid][2]=z;
    gPositionXYZ[playerid][3]=a;
    gPositionWorld[playerid]=world;
    gPositionInterior[playerid]=interior;
    gPositionCached[playerid]=true;
    gPositionLast[playerid]=GetTickCount();
    return 1;
}
stock PositionCapture(playerid,bool:force=false)
{
    if (!gPositionArmed[playerid] || AdminFlyActive(playerid) || ExamActive(playerid) || VehicleTesting(playerid) || gVehicleMode[playerid]==4 || SavanaCefIsMode(playerid,BINCO_MODE)) return 1;
    new now=GetTickCount();
    if (!force && now-gPositionLast[playerid] < 1000) return 1;
    // Rate-limit failed captures as well: an invalid/private world must not trigger
    // position natives on every incoming sync packet. Explicit transitions can force.
    gPositionLast[playerid]=now;
    if (!CharacterReady(playerid)) return 1;
    new PLAYER_STATE:playerState = GetPlayerState(playerid);
    if (playerState != PLAYER_STATE_ONFOOT && playerState != PLAYER_STATE_DRIVER && playerState != PLAYER_STATE_PASSENGER) return 1;
    new Float:x,Float:y,Float:z,Float:a,world=GetPlayerVirtualWorld(playerid),interior=GetPlayerInterior(playerid);
    GetPlayerPos(playerid,x,y,z);
    GetPlayerFacingAngle(playerid,a);
    PositionRemember(playerid,x,y,z,a,world,interior);
    return 1;
}
stock PositionSave(playerid)
{
    if (!DatabaseReady() || !gPositionCached[playerid] || !gPositionDirty[playerid] || gCharId[playerid] <= 0) return 1;
    new query[512];
    mysql_format(gDB,query,sizeof query,"INSERT INTO character_positions(character_id,x,y,z,angle,world_id,interior_id) VALUES(%d,%f,%f,%f,%f,%d,%d) ON DUPLICATE KEY UPDATE x=VALUES(x),y=VALUES(y),z=VALUES(z),angle=VALUES(angle),world_id=VALUES(world_id),interior_id=VALUES(interior_id)",
        gCharId[playerid],gPositionXYZ[playerid][0],gPositionXYZ[playerid][1],gPositionXYZ[playerid][2],gPositionXYZ[playerid][3],gPositionWorld[playerid],gPositionInterior[playerid]);
    if(!InvSQL(query))return 0;
    gPositionDirty[playerid]=false;
    return 1;
}
stock PositionDefault(playerid)
{
    gPositionDirty[playerid]=true;
    gPositionXYZ[playerid][0]=SAVANA_SPAWN_X;
    gPositionXYZ[playerid][1]=SAVANA_SPAWN_Y;
    gPositionXYZ[playerid][2]=SAVANA_SPAWN_Z;
    gPositionXYZ[playerid][3]=0.0;
    gPositionWorld[playerid]=0;
    gPositionInterior[playerid]=0;
    gPositionCached[playerid]=true;
}
stock PositionSpawn(playerid)
{
    PositionDefault(playerid);
    if (!gPositionArmed[playerid])
    {
        new query[192];
        mysql_format(gDB,query,sizeof query,"SELECT x,y,z,angle,world_id,interior_id FROM character_positions WHERE character_id=%d",gCharId[playerid]);
        new Cache:result = mysql_query(gDB,query);
        if (result != MYSQL_INVALID_CACHE && mysql_errno(gDB)==0 && cache_num_rows()==1)
        {
            new Float:x,Float:y,Float:z,Float:a,world,interior;
            cache_get_value_name_float(0,"x",x);
            cache_get_value_name_float(0,"y",y);
            cache_get_value_name_float(0,"z",z);
            cache_get_value_name_float(0,"angle",a);
            cache_get_value_name_int(0,"world_id",world);
            cache_get_value_name_int(0,"interior_id",interior);
            if(world==HOSPITAL_WORLD&&(!HospitalPosition(world,interior,x,y,z)||!HospitalEnsurePlayerMap(playerid))){HospitalExteriorPosition(x,y,z,a);world=0;interior=0;}
            if (world!=JAIL_WORLD && PositionValid(x,y,z,a,world,interior) && (HouseWorldSlot(world)<0 || HouseRestore(playerid,world)))
            {
                gPositionXYZ[playerid][0]=x;
                gPositionXYZ[playerid][1]=y;
                gPositionXYZ[playerid][2]=z;
                gPositionXYZ[playerid][3]=a;
                gPositionWorld[playerid]=world;
                gPositionInterior[playerid]=interior;
                gPositionDirty[playerid]=false;
            }
        }
        if (result != MYSQL_INVALID_CACHE) cache_delete(result);
    }
    gMarketInside[playerid]=gPositionWorld[playerid]>MARKET_WORLD && gPositionWorld[playerid]<=MARKET_WORLD+MARKET_COUNT ? gPositionWorld[playerid]-MARKET_WORLD : 0;
    SetPlayerVirtualWorld(playerid,gPositionWorld[playerid]);
    SetPlayerInterior(playerid,gPositionInterior[playerid]);
    SetPlayerPos(playerid,gPositionXYZ[playerid][0],gPositionXYZ[playerid][1],gPositionXYZ[playerid][2]);
    SetPlayerFacingAngle(playerid,gPositionXYZ[playerid][3]);
    gPositionArmed[playerid]=true;
    gPositionLast[playerid]=GetTickCount();
    return 1;
}
stock PositionStart()
{
    gPositionSavePhase=0;
    gPositionTimer=SetTimer("PositionAutosave",1000,true);
    return gPositionTimer != 0;
}
public PositionAutosave()
{
    // One slot bucket per second; each player still saves at most once per minute.
    for (new i=gPositionSavePhase, slotLimit = PlayerSlotLimit(); i < slotLimit; i+=POSITION_SAVE_SECONDS)
        if (gPositionArmed[i] && IsPlayerConnected(i) && !IsPlayerNPC(i)) { PositionCapture(i);PositionSave(i); }
    gPositionSavePhase=(gPositionSavePhase+1)%POSITION_SAVE_SECONDS;
    return 1;
}
stock PositionStop()
{
    if (gPositionTimer) KillTimer(gPositionTimer);
    gPositionTimer=0;
    // Shutdown must flush every bucket, not only the current timer phase.
    for (new i, slotLimit = PlayerSlotLimit(); i < slotLimit; i++)
        if (gPositionArmed[i] && IsPlayerConnected(i) && !IsPlayerNPC(i)) { PositionCapture(i,true);PositionSave(i); }
}

