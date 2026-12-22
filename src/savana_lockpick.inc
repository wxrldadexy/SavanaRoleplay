// v0.51: fictional RP mini-game. The server controls the target, item spend,
// attempt lifetime and the final property mutation. No keys are created.
new gLockKind[MAX_PLAYERS],gLockSlot[MAX_PLAYERS],gLockId[MAX_PLAYERS],gLockOwner[MAX_PLAYERS];
new gLockToken[MAX_PLAYERS],gLockStarted[MAX_PLAYERS],gLockLastStep[MAX_PLAYERS],gLockSteps[MAX_PLAYERS],gLockMiss[MAX_PLAYERS],gLockCheck[MAX_PLAYERS];
stock LockpickRelease(playerid)
{
    if(gLockStarted[playerid]&&IsPlayerConnected(playerid)&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT)ClearAnimations(playerid,SYNC_ALL);
    gLockKind[playerid]=0;gLockStarted[playerid]=0;gLockSteps[playerid]=0;gLockMiss[playerid]=0;gLockCheck[playerid]=0;return 1;
}
stock bool:LockpickValid(playerid)
{
    if(!InvCanOpen(playerid)||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0||CallMode(playerid)||TransitionActive(playerid))return false;
    new s=gLockSlot[playerid];
    if(gLockKind[playerid]==1)
        return s>=0&&s<gHouseCount&&gHouse[s][H_ID]==gLockId[playerid]&&gHouse[s][H_OWNER]==gLockOwner[playerid]&&gHouse[s][H_OWNER]>0&&gHouse[s][H_LOCK]&&HouseNear(playerid)==s&&!HouseAccess(playerid,s)&&!BillingRestricted(1,gHouse[s][H_ID],gHouse[s][H_OWNER]);
    if(gLockKind[playerid]==2)
        return s>=0&&s<VEH_LIMIT&&gVehicles[s][V_DB]==gLockId[playerid]&&gVehicles[s][V_OWNER]==gLockOwner[playerid]&&gVehicles[s][V_LOCK]&&!gVehicles[s][V_TAX_SEIZED]&&!gVehicles[s][V_CITY_IMPOUND]&&!gVehicles[s][V_ENGINE]&&VehicleNearSlot(playerid,s)&&VehicleStationary(s)&&!VehicleHasKey(playerid,s)&&!BillingRestricted(2,gVehicles[s][V_DB],gVehicles[s][V_OWNER]);
    return false;
}
stock LockpickBegin(playerid)
{
    if(!InvCanOpen(playerid)||CallMode(playerid)||TransitionActive(playerid)||!gCefReady[playerid]||!CEF_PlayerHasPlugin(playerid)||!gInvQuantity[playerid][_:INV_LOCKPICK])return InvNotice(playerid,"Maymuncuk ve uygun konum gerekli.");
    new s=HouseNear(playerid),kind=1,id,owner;
    if(s>=0&&gHouse[s][H_OWNER]&&gHouse[s][H_LOCK]&&!HouseAccess(playerid,s)){id=gHouse[s][H_ID];owner=gHouse[s][H_OWNER];}
    else
    {
        kind=2;s=VehicleNearest(playerid);
        if(s<0||!gVehicles[s][V_LOCK]||VehicleHasKey(playerid,s))return InvNotice(playerid,"Kilitli ev veya araca yaklas.");
        id=gVehicles[s][V_DB];owner=gVehicles[s][V_OWNER];
    }
    gLockKind[playerid]=kind;gLockSlot[playerid]=s;gLockId[playerid]=id;gLockOwner[playerid]=owner;
    if(!LockpickValid(playerid)){LockpickRelease(playerid);return InvNotice(playerid,"Bu kilit icin islem yapilamaz.");}
    InvClose(playerid);gLockStarted[playerid]=0;gLockSteps[playerid]=0;gLockMiss[playerid]=0;gLockToken[playerid]++;
    return SavanaCefOpenMode(playerid,LOCKPICK_MODE);
}
stock LockpickSnapshot(playerid)
{
    if(!LockpickValid(playerid))return SavanaCefClose(playerid);
    if(gLockStarted[playerid])return 1;
    if(!InvSQL("START TRANSACTION"))return SavanaCefClose(playerid);
    if(!InvReadRows(playerid,true)||gInvQuantity[playerid][_:INV_LOCKPICK]<1||!InvAdjust(playerid,_:INV_LOCKPICK,-1)||!InvSQL("COMMIT"))
    {InvSQL("ROLLBACK");SavanaCefClose(playerid);return InvNotice(playerid,"Maymuncuk kullanilamadi.");}
    gInvQuantity[playerid][_:INV_LOCKPICK]--;
    gLockStarted[playerid]=GetTickCount();gLockLastStep[playerid]=gLockStarted[playerid];gLockCheck[playerid]=gLockStarted[playerid];
    RPChatSend(playerid,RP_ME,"kilit uzerinde bir islem yapmaya calisir.",true);
    ApplyAnimation(playerid,"BOMBER","BOM_Plant",4.1,false,false,false,false,1200,SYNC_ALL);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:lockstart",CEF_INT(gLockToken[playerid]));
    return 1;
}
stock LockpickTick(playerid)
{
    if(gCefMode[playerid]!=LOCKPICK_MODE||!gLockStarted[playerid])return 1;
    new now=GetTickCount();
    if(now-gLockCheck[playerid]<500)return 1;
    gLockCheck[playerid]=now;
    if(now-gLockStarted[playerid]>32000||!LockpickValid(playerid))
    {SavanaCefClose(playerid);return InvNotice(playerid,"Kilit islemi sona erdi.");}
    return 1;
}
public SavanaCefLockStep(playerid,browserid,token,step,result)
{
    if(!SavanaCefValid(playerid,browserid)||gCefMode[playerid]!=LOCKPICK_MODE||!gCefPage[playerid]||token!=gLockToken[playerid]||!gLockStarted[playerid])return 1;
    new now=GetTickCount();
    if(now-gLockStarted[playerid]>32000||step!=gLockSteps[playerid]+1||(result!=0&&result!=1))return 1;
    if(!result)
    {
        if(++gLockMiss[playerid]>=3){SavanaCefClose(playerid);return InvNotice(playerid,"Maymuncuk kirildi.");}
        return 1;
    }
    // Each accepted virtual pin requires the configured minimum hold interval.
    if(now-gLockLastStep[playerid]<800)return 1;
    gLockLastStep[playerid]=now;gLockSteps[playerid]++;
    if(gLockSteps[playerid]<5)return 1;
    new s=gLockSlot[playerid],query[220],bool:ok=false;
    if(gLockKind[playerid]==1)
    {
        mysql_format(gDB,query,sizeof query,"UPDATE houses SET locked=0 WHERE id=%d AND owner_id=%d AND locked=1",gLockId[playerid],gLockOwner[playerid]);
        if(InvSQL(query,1)){gHouse[s][H_LOCK]=0;HouseRefreshLabel(s);ok=true;}
    }
    else if(gLockKind[playerid]==2)
    {
        mysql_format(gDB,query,sizeof query,"UPDATE character_vehicles SET locked=0 WHERE id=%d AND owner_character_id=%d AND locked=1",gLockId[playerid],gLockOwner[playerid]);
        if(InvSQL(query,1)){gVehicles[s][V_LOCK]=0;VehicleApply(s);ok=true;}
    }
    SavanaCefClose(playerid);
    return InvNotice(playerid,ok?"Kilit acildi.":"Kilit islemi tamamlanamadi.");
}
