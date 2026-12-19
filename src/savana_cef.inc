// Optional CEF overlay; gameplay inventory remains server-authoritative.
#define SAVANA_CEF_BROWSER (410)
new bool:gCefReady[MAX_PLAYERS], bool:gCefOpen[MAX_PLAYERS], bool:gCefPage[MAX_PLAYERS];
new gCefTimer[MAX_PLAYERS];
forward SavanaCefTimeout(playerid, generation, token);
forward SavanaCefReadyEvent(playerid, browserid, version);
forward SavanaCefCloseEvent(playerid, browserid, version);
forward SavanaCefUseEvent(playerid, browserid, item);

stock SavanaCefInit()
{
    new result = CEF_AddResource("savana");
    printf("[SAVANA] CEF resource=%d", result);
    CEF_RegisterEvent("savana:ready", "SavanaCefReadyEvent", Argument_Integer);
    CEF_RegisterEvent("savana:close", "SavanaCefCloseEvent", Argument_Integer);
    CEF_RegisterEvent("savana:use", "SavanaCefUseEvent", Argument_Integer);
}
stock SavanaCefClose(playerid)
{
    if (gCefTimer[playerid]) KillTimer(gCefTimer[playerid]);
    gCefTimer[playerid] = 0;
    new bool:wasOpen = gCefOpen[playerid];
    gCefOpen[playerid] = false;
    gCefPage[playerid] = false;
    if (wasOpen && IsPlayerConnected(playerid)) CEF_DestroyBrowser(playerid, SAVANA_CEF_BROWSER);
    return 1;
}
stock SavanaCefReset(playerid)
{
    SavanaCefClose(playerid);
    gCefReady[playerid] = false;
}
stock SavanaCefSnapshot(playerid)
{
    new data[256];
    format(data, sizeof data, "{\"id\":%d,\"q\":[%d,%d,%d,%d,%d],\"weight\":%d,\"cash\":%d}", gCharId[playerid],
        gInvQuantity[playerid][0], gInvQuantity[playerid][1], gInvQuantity[playerid][2],
        gInvQuantity[playerid][3], gInvQuantity[playerid][4], InvWeight(playerid), gBankCash[playerid]);
    CEF_EmitEvent(playerid, SAVANA_CEF_BROWSER, "savana:inventory", CEF_STR(data));
}
stock bool:SavanaCefShow(playerid)
{
    if (!gCefReady[playerid] || !CEF_PlayerHasPlugin(playerid)) return false;
    if (gCefOpen[playerid])
    {
        if (gCefPage[playerid]) SavanaCefSnapshot(playerid);
        return true;
    }
    gCefOpen[playerid] = true;
    gCefPage[playerid] = false;
    gCefTimer[playerid] = SetTimerEx("SavanaCefTimeout", 8000, false, "iii", playerid, gGeneration[playerid], gInvToken[playerid]);
    CEF_CreateBrowser(playerid, SAVANA_CEF_BROWSER, "http://cef/savana/index.html", true, false);
    return true;
}
stock SavanaCefFallback(playerid)
{
    SavanaCefClose(playerid);
    gCefReady[playerid] = false;
    if (gInvState[playerid] == INV_OPEN) InvShow(playerid);
    return 1;
}
public SavanaCefTimeout(playerid, generation, token)
{
    if (!SessionMatches(playerid, generation, AUTH_READY) || gInvToken[playerid] != token || !gCefOpen[playerid]) return 1;
    gCefTimer[playerid] = 0;
    if (!gCefPage[playerid]) return SavanaCefFallback(playerid);
    return 1;
}
public OnCefInitialize(playerid, bool:success)
{
    if (!success) gCefReady[playerid] = false;
    return 1;
}
public OnCefReady(playerid)
{
    gCefReady[playerid] = true;
    return 1;
}
public OnCefBrowserCreated(playerid, browserid, bool:success, E_CEF_CREATE_STATUS:code, const reason[])
{
    #pragma unused code, reason
    if (browserid == SAVANA_CEF_BROWSER && gCefOpen[playerid] && !success) return SavanaCefFallback(playerid);
    return 1;
}
stock bool:SavanaCefValid(playerid, browserid)
{
    return browserid == SAVANA_CEF_BROWSER && gCefOpen[playerid] && gInvState[playerid] == INV_OPEN && InvCanOpen(playerid);
}
public SavanaCefReadyEvent(playerid, browserid, version)
{
    if (!SavanaCefValid(playerid, browserid) || version != 1) return 1;
    gCefPage[playerid] = true;
    if (gCefTimer[playerid]) KillTimer(gCefTimer[playerid]);
    gCefTimer[playerid] = 0;
    SavanaCefSnapshot(playerid);
    return 1;
}
public SavanaCefCloseEvent(playerid, browserid, version)
{
    if (version == 1 && SavanaCefValid(playerid, browserid)) InvClose(playerid);
    return 1;
}
public SavanaCefUseEvent(playerid, browserid, item)
{
    if (!SavanaCefValid(playerid, browserid) || !gCefPage[playerid] || item < 0 || item >= INV_ITEMS) return 1;
    gInvSelect[playerid] = item;
    InvUse(playerid);
    if (gInvState[playerid] == INV_OPEN && gCefOpen[playerid])
    {
        SavanaCefSnapshot(playerid);
        CEF_EmitEvent(playerid, SAVANA_CEF_BROWSER, "savana:notice", CEF_STR("Islem sonucu oyun sohbetinde."));
    }
    return 1;
}
