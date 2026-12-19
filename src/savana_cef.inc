// Optional CEF overlay; gameplay inventory remains server-authoritative.
#define SAVANA_CEF_FIRST_BROWSER (410)
#define SAVANA_CEF_TIMEOUT_MS (30000)
new bool:gCefReady[MAX_PLAYERS], bool:gCefOpen[MAX_PLAYERS], bool:gCefPage[MAX_PLAYERS];
new gCefTimer[MAX_PLAYERS], gCefBrowser[MAX_PLAYERS], gCefFailure[MAX_PLAYERS];
new bool:gCefClassic[MAX_PLAYERS], bool:gCefCreated[MAX_PLAYERS];
new gCefInitState[MAX_PLAYERS];
forward SavanaCefTimeout(playerid, generation, token);
forward SavanaCefReadyEvent(playerid, browserid, version);
forward SavanaCefCloseEvent(playerid, browserid, version);
forward SavanaCefUseEvent(playerid, browserid, item);

stock SavanaCefInit()
{
    new result = CEF_AddResource("savana042");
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
    gCefCreated[playerid] = false;
    gCefClassic[playerid] = false;
    if (wasOpen && IsPlayerConnected(playerid)) CEF_DestroyBrowser(playerid, gCefBrowser[playerid]);
    return 1;
}
stock SavanaCefReset(playerid)
{
    SavanaCefClose(playerid);
    gCefReady[playerid] = false;
    gCefInitState[playerid] = 0;
    gCefFailure[playerid] = 0;
}
stock SavanaCefSnapshot(playerid)
{
    new data[256];
    format(data, sizeof data, "{\"id\":%d,\"q\":[%d,%d,%d,%d,%d],\"weight\":%d,\"cash\":%d}", gCharId[playerid],
        gInvQuantity[playerid][0], gInvQuantity[playerid][1], gInvQuantity[playerid][2],
        gInvQuantity[playerid][3], gInvQuantity[playerid][4], InvWeight(playerid), gBankCash[playerid]);
    CEF_EmitEvent(playerid, gCefBrowser[playerid], "savana:inventory", CEF_STR(data));
}
stock SavanaCefShow(playerid)
{
    if (gCefClassic[playerid]) return 0;
    // v1.0.3 can miss OnCefReady if the handshake occurs after OnPlayerClientInit.
    // Its bool native also returned a non-boolean cell on a real client. Do not gate
    // browser creation on either. The component safely ignores sends without a session.
    // Only browser/page callbacks confirm successful delivery; timeout keeps classic UI.
    if (gCefOpen[playerid])
    {
        if (gCefPage[playerid]) SavanaCefSnapshot(playerid);
        return 1;
    }
    gCefOpen[playerid] = true;
    gCefPage[playerid] = false;
    gCefFailure[playerid] = 0;
    if (gCefBrowser[playerid] < SAVANA_CEF_FIRST_BROWSER || gCefBrowser[playerid] >= 1000000) gCefBrowser[playerid] = SAVANA_CEF_FIRST_BROWSER;
    else gCefBrowser[playerid]++;
    printf("[SAVANA][CEF] player=%d creating browser=%d init=%d ready=%d", playerid, gCefBrowser[playerid], gCefInitState[playerid], gCefReady[playerid]);
    SendClientMessage(playerid, COLOR_INFO, "Savana | CEF envanteri yukleniyor...");
    gCefTimer[playerid] = SetTimerEx("SavanaCefTimeout", SAVANA_CEF_TIMEOUT_MS, false, "iii", playerid, gGeneration[playerid], gInvToken[playerid]);
    CEF_CreateBrowser(playerid, gCefBrowser[playerid], "http://cef/savana042/index.html", true, true);
    return 1;
}
stock SavanaCefFallback(playerid, failure)
{
    printf("[SAVANA][CEF] player=%d browser=%d fallback=%d", playerid, gCefBrowser[playerid], failure);
    SavanaCefClose(playerid);
    gCefFailure[playerid] = failure;
    gCefClassic[playerid] = true;
    SendClientMessage(playerid, COLOR_ERROR, "Savana | CEF yuklenemedi (kod %d). Klasik envanter; kapatip /i ile tekrar deneyin.", failure);
    if (gInvState[playerid] == INV_OPEN) InvShow(playerid);
    return 1;
}
public SavanaCefTimeout(playerid, generation, token)
{
    if (!SessionMatches(playerid, generation, AUTH_READY) || gInvToken[playerid] != token || !gCefOpen[playerid]) return 1;
    gCefTimer[playerid] = 0;
    if (!gCefPage[playerid]) return SavanaCefFallback(playerid, gCefCreated[playerid] ? 4 : 3);
    return 1;
}
public OnCefInitialize(playerid, bool:success)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    gCefInitState[playerid] = success ? 1 : -1;
    printf("[SAVANA][CEF] player=%d initialize=%d", playerid, gCefInitState[playerid]);
    if (!success) gCefReady[playerid] = false;
    return 1;
}
public OnCefReady(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    gCefReady[playerid] = true;
    printf("[SAVANA][CEF] player=%d component ready", playerid);
    return 1;
}
public OnCefBrowserCreated(playerid, browserid, bool:success, E_CEF_CREATE_STATUS:code, const reason[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || browserid != gCefBrowser[playerid] || !gCefOpen[playerid]) return 1;
    printf("[SAVANA][CEF] player=%d browser=%d created=%d status=%d reason=%s", playerid, browserid, success, _:code, reason);
    if (!success) return SavanaCefFallback(playerid, 2);
    gCefCreated[playerid] = true;
    return 1;
}
stock bool:SavanaCefValid(playerid, browserid)
{
    return playerid >= 0 && playerid < MAX_PLAYERS && browserid == gCefBrowser[playerid] && gCefOpen[playerid] && gInvState[playerid] == INV_OPEN && InvCanOpen(playerid);
}
public SavanaCefReadyEvent(playerid, browserid, version)
{
    if (!SavanaCefValid(playerid, browserid) || version != 1) return 1;
    if (!gCefPage[playerid]) printf("[SAVANA][CEF] player=%d browser=%d page ready", playerid, browserid);
    gCefPage[playerid] = true;
    gCefReady[playerid] = true;
    gCefCreated[playerid] = true;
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
        CEF_EmitEvent(playerid, gCefBrowser[playerid], "savana:notice", CEF_STR("Islem sonucu oyun sohbetinde."));
    }
    return 1;
}
