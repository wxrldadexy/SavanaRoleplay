// CEF-only inventory / ATM; no classic UI fallback.
#define SAVANA_CEF_FIRST_BROWSER (410)
#define SAVANA_CEF_TIMEOUT_MS (30000)
new bool:gCefReady[MAX_PLAYERS], bool:gCefOpen[MAX_PLAYERS], bool:gCefPage[MAX_PLAYERS], bool:gCefCreated[MAX_PLAYERS], bool:gCefRequested[MAX_PLAYERS];
new gCefTimer[MAX_PLAYERS], gCefBrowser[MAX_PLAYERS], gCefFailure[MAX_PLAYERS], gCefMode[MAX_PLAYERS], gCefInitState[MAX_PLAYERS], gCefInitReason[MAX_PLAYERS];
forward SavanaCefTimeout(playerid, generation, browserid);
forward SavanaCefReadyEvent(playerid, browserid, version);
forward SavanaCefCloseEvent(playerid, browserid, version);
forward SavanaCefActionEvent(playerid, browserid, action, item, amount, target);
forward SavanaCefRefreshEvent(playerid, browserid, version);
forward SavanaCefBankEvent(playerid, browserid, operation, amount);

stock SavanaCefInit()
{
    CEF_AddResource("savana052");
    CEF_RegisterEvent("savana:hudready","SavanaHudReadyEvent",Argument_Integer);
    CEF_RegisterEvent("savana:ready","SavanaCefReadyEvent",Argument_Integer);
    CEF_RegisterEvent("savana:close","SavanaCefCloseEvent",Argument_Integer);
    CEF_RegisterEvent("savana:action","SavanaCefActionEvent",Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:refresh","SavanaCefRefreshEvent",Argument_Integer);
    CEF_RegisterEvent("savana:bank","SavanaCefBankEvent",Argument_Integer,Argument_Integer);
}
stock SavanaCefClose(playerid)
{
    if (gCefTimer[playerid]) KillTimer(gCefTimer[playerid]);
    gCefTimer[playerid] = 0;
    new bool:wasRequested = gCefRequested[playerid], bool:wasOpen = gCefOpen[playerid];
    gCefRequested[playerid] = false;
    gCefOpen[playerid] = false;
    gCefPage[playerid] = false;
    gCefCreated[playerid] = false;
    gCefMode[playerid] = 0;
    if (wasRequested && IsPlayerConnected(playerid) && CEF_PlayerHasPlugin(playerid))
    {
        CEF_SetEscapeMenuMode(playerid, CEF_ESCAPE_MENU_GTA);
        CEF_FocusBrowser(playerid,gCefBrowser[playerid],false);
        CEF_DestroyBrowser(playerid,gCefBrowser[playerid]);
    }
    if (wasOpen) HudModalState(playerid,false);
    return 1;
}
stock SavanaCefBankClose(playerid)
{
    if (gCefMode[playerid] == 2) SavanaCefClose(playerid);
    return 1;
}
stock SavanaCefReset(playerid)
{
    SavanaCefClose(playerid);
    gCefReady[playerid] = false;
    gCefInitState[playerid] = 0;
    gCefInitReason[playerid] = -1;
    gCefFailure[playerid] = 0;
}
stock SavanaCefNotice(playerid,const message[])
{
    if (gCefOpen[playerid] && gCefPage[playerid]) CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:notice",CEF_STR(message));
    return 1;
}
stock SavanaCefSnapshot(playerid)
{
    if (!gCefOpen[playerid] || !gCefPage[playerid] || gCefMode[playerid] != 1) return 1;
    new data[1024], entry[64], query[512], Float:x,Float:y,Float:z;
    GetPlayerPos(playerid,x,y,z);
    format(data,sizeof data,"{\"id\":%d,\"q\":[%d,%d,%d,%d,%d],\"weight\":%d,\"cash\":%d,\"ground\":[",gCharId[playerid],
        gInvQuantity[playerid][0],gInvQuantity[playerid][1],gInvQuantity[playerid][2],gInvQuantity[playerid][3],gInvQuantity[playerid][4],InvWeight(playerid),gBankCash[playerid]);
    mysql_format(gDB,query,sizeof query,"SELECT id,item_id,quantity FROM ground_inventory WHERE world_id=%d AND interior_id=%d AND item_id IN (1,2,3) AND quantity>0 AND x BETWEEN %.5f AND %.5f AND y BETWEEN %.5f AND %.5f AND POW(x-(%.5f),2)+POW(y-(%.5f),2)+POW(z-(%.5f),2)<=9 ORDER BY POW(x-(%.5f),2)+POW(y-(%.5f),2)+POW(z-(%.5f),2),id LIMIT 12",GetPlayerVirtualWorld(playerid),GetPlayerInterior(playerid),x-3.0,x+3.0,y-3.0,y+3.0,x,y,z,x,y,z);
    new Cache:result = mysql_query(gDB,query);
    if (result != MYSQL_INVALID_CACHE)
    {
        new count = cache_num_rows();
        for (new i; i < count && i < 12; i++)
        {
            new id,item,qty;
            cache_get_value_name_int(i,"id",id);
            cache_get_value_name_int(i,"item_id",item);
            cache_get_value_name_int(i,"quantity",qty);
            format(entry,sizeof entry,"%s[%d,%d,%d]",i ? "," : "",id,item-1,qty);
            strcat(data,entry,sizeof data);
        }
        cache_delete(result);
    }
    strcat(data,"],\"near\":[",sizeof data);
    new count;
    for (new i; i < MAX_PLAYERS && count < 12; i++)
    {
        if (!InvNearPlayer(playerid,i)) continue;
        format(entry,sizeof entry,"%s%d",count ? "," : "",i);
        strcat(data,entry,sizeof data);
        count++;
    }
    strcat(data,"]}",sizeof data);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:inventory",CEF_STR(data));
    return 1;
}
stock SavanaCefBankSnapshot(playerid)
{
    if (!gCefOpen[playerid] || !gCefPage[playerid] || gCefMode[playerid] != 2) return 1;
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:wallet",CEF_INT(gBankCash[playerid]),CEF_INT(gBankBalance[playerid]));
    return 1;
}
stock SavanaCefOpenMode(playerid,mode)
{
    if (gCefOpen[playerid] && gCefMode[playerid] == mode)
    {
        if (gCefPage[playerid])
        {
            if (mode == 1) SavanaCefSnapshot(playerid);
            else SavanaCefBankSnapshot(playerid);
        }
        return 1;
    }
    SavanaCefClose(playerid);
    gCefOpen[playerid] = true;
    HudModalState(playerid,true);
    gCefMode[playerid] = mode;
    gCefFailure[playerid] = 0;
    if (gCefBrowser[playerid] < SAVANA_CEF_FIRST_BROWSER || gCefBrowser[playerid] >= 1000000) gCefBrowser[playerid] = SAVANA_CEF_FIRST_BROWSER;
    else gCefBrowser[playerid]++;
    printf("[SAVANA][CEF] player=%d mode=%d browser=%d",playerid,mode,gCefBrowser[playerid]);
    SendClientMessage(playerid,COLOR_INFO,"Savana | CEF yukleniyor...");
    gCefTimer[playerid] = SetTimerEx("SavanaCefTimeout",SAVANA_CEF_TIMEOUT_MS,false,"iii",playerid,gGeneration[playerid],gCefBrowser[playerid]);
    return SavanaCefTryCreate(playerid);
}
stock bool:SavanaCefValid(playerid,browserid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !gCefOpen[playerid] || browserid != gCefBrowser[playerid] || !CharacterReady(playerid)) return false;
    if (gCefMode[playerid] == 1) return gInvState[playerid] == INV_OPEN && InvCanOpen(playerid);
    return gCefMode[playerid] == 2 && gBankPhase[playerid] == BANK_MENU && BankNear(playerid);
}
stock SavanaCefTryCreate(playerid)
{
    if (!gCefOpen[playerid] || gCefRequested[playerid]) return 1;
    if (gCefInitState[playerid] == -1) return SavanaCefFail(playerid,1);
    if (!gCefReady[playerid] || !CEF_PlayerHasPlugin(playerid)) return 1;
    if (!SavanaCefValid(playerid,gCefBrowser[playerid])) return SavanaCefEnd(playerid);
    gCefRequested[playerid] = true;
    printf("[SAVANA][CEF] player=%d request browser=%d",playerid,gCefBrowser[playerid]);
    CEF_CreateBrowser(playerid,gCefBrowser[playerid],gCefMode[playerid] == 1 ? "http://cef/savana052/index.html" : "http://cef/savana052/bank.html",true,true);
    return 1;
}
stock SavanaCefShow(playerid) { return SavanaCefOpenMode(playerid,1); }
stock SavanaCefBankShow(playerid) { return SavanaCefOpenMode(playerid,2); }
stock SavanaCefEnd(playerid)
{
    if (gCefMode[playerid] == 2) return BankClose(playerid);
    return InvClose(playerid);
}
stock SavanaCefFail(playerid,failure)
{
    gCefFailure[playerid] = failure;
    printf("[SAVANA][CEF] player=%d fail=%d",playerid,failure);
    SendClientMessage(playerid,COLOR_ERROR,"Savana | CEF yuklenemedi (kod %d). Istemciyi kontrol edip yeniden deneyin.",failure);
    return SavanaCefEnd(playerid);
}
public SavanaCefTimeout(playerid,generation,browserid)
{
    if (!SessionMatches(playerid,generation,AUTH_READY) || !gCefOpen[playerid] || gCefBrowser[playerid] != browserid) return 1;
    gCefTimer[playerid] = 0;
    if (!gCefPage[playerid]) return SavanaCefFail(playerid,!gCefRequested[playerid] ? 1 : (gCefCreated[playerid] ? 4 : 3));
    return 1;
}
public OnCefInitialize(playerid,bool:success,E_CEF_INIT_REASON:reason,const message[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    gCefInitState[playerid] = success ? 1 : -1;
    gCefInitReason[playerid] = _:reason;
    printf("[SAVANA][CEF] player=%d initialize=%d reason=%d message=%s",playerid,gCefInitState[playerid],_:reason,message);
    if (!success)
    {
        gCefReady[playerid] = false;
        HudStop(playerid);
        if (gCefOpen[playerid]) return SavanaCefFail(playerid,1);
    }
    return 1;
}
public OnCefReady(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    gCefReady[playerid] = true;
    gCefInitState[playerid] = 1;
    gCefInitReason[playerid] = _:CEF_INIT_OK;
    printf("[SAVANA][CEF] player=%d resources ready",playerid);
    SavanaCefTryCreate(playerid);
    return HudTick(playerid);
}
public OnCefBrowserCreated(playerid,browserid,bool:success,E_CEF_CREATE_STATUS:code,const reason[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    if (HudBrowserCreated(playerid,browserid,success)) return 1;
    if (!gCefOpen[playerid] || !gCefRequested[playerid] || gCefBrowser[playerid] != browserid) return 1;
    printf("[SAVANA][CEF] player=%d browser=%d created=%d status=%d reason=%s",playerid,browserid,success,_:code,reason);
    if (!success) return SavanaCefFail(playerid,2);
    gCefCreated[playerid] = true;
    return 1;
}
public SavanaCefReadyEvent(playerid,browserid,version)
{
    if (!SavanaCefValid(playerid,browserid) || !gCefRequested[playerid] || version != 1) return 1;
    if (!gCefPage[playerid])
    {
        CEF_SetEscapeMenuMode(playerid, CEF_ESCAPE_MENU_CUSTOM);
        CEF_FocusBrowser(playerid,browserid,true);
        printf("[SAVANA][CEF] player=%d page ready browser=%d",playerid,browserid);
    }
    gCefPage[playerid] = true;
    gCefReady[playerid] = true;
    gCefCreated[playerid] = true;
    if (gCefTimer[playerid]) KillTimer(gCefTimer[playerid]);
    gCefTimer[playerid] = 0;
    if (gCefMode[playerid] == 1) return SavanaCefSnapshot(playerid);
    return SavanaCefBankSnapshot(playerid);
}
public SavanaCefCloseEvent(playerid,browserid,version)
{
    if (version != 1 || playerid < 0 || playerid >= MAX_PLAYERS || !gCefOpen[playerid] || gCefBrowser[playerid] != browserid) return 1;
    if (gBankPhase[playerid] != BANK_WRITING) SavanaCefEnd(playerid);
    return 1;
}
public SavanaCefActionEvent(playerid,browserid,action,item,amount,target)
{
    if (!SavanaCefValid(playerid,browserid) || !gCefPage[playerid] || gCefMode[playerid] != 1) return 1;
    return InvAction(playerid,action,item,amount,target);
}
public SavanaCefRefreshEvent(playerid,browserid,version)
{
    if (version != 1 || !SavanaCefValid(playerid,browserid) || !gCefPage[playerid] || gCefMode[playerid] != 1) return 1;
    if (!InvReadRows(playerid,false)) return InvClose(playerid);
    return SavanaCefSnapshot(playerid);
}
public SavanaCefBankEvent(playerid,browserid,operation,amount)
{
    if (!SavanaCefValid(playerid,browserid) || !gCefPage[playerid] || gCefMode[playerid] != 2) return 1;
    if ((operation != 1 && operation != 2) || amount < 1 || amount > BANK_MAX)
    {
        SavanaCefBankSnapshot(playerid);
        return SavanaCefNotice(playerid,"Gecersiz tutar.");
    }
    gBankDeposit[playerid] = operation == 1;
    return BankWrite(playerid,amount);
}
