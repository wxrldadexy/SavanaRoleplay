#include <open.mp>
#include <a_mysql>
#include <bcrypt>
#include <cef>

#include <savana_config>
#include <savana_database>
#include <savana_sessions>
#include <savana_scene>
#include <savana_auth>
#include <savana_characters>
#include <savana_rpchat>
#include <savana_inventory>
#include <savana_bank>
#include <savana_cef>

main() {}

public OnGameModeInit()
{
    SetGameModeText("Savana Roleplay v0.4.3");
    ShowPlayerMarkers(PLAYER_MARKERS_MODE_OFF);
    EnableStuntBonusForAll(false);
    AddPlayerClass(0, SCENE_X, SCENE_Y+SCENE_GROUP_RADIUS, SCENE_Z, 0.0, WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);
    printf("[SAVANA] NPC ready=%d", SceneNPCSmoke());
    printf("[SAVANA] ATM ready=%d", BankSetup());
    SavanaCefInit();
    DatabaseStart();
    printf("[SAVANA] CORE v0.4.3 | DB ready=%d", DatabaseReady());
    return 1;
}
public OnGameModeExit()
{
    DatabaseStop();
    return 1;
}
public OnPlayerConnect(playerid)
{
    if (IsPlayerNPC(playerid)) return 1;
    SessionStart(playerid);
    RPChatReset(playerid);
    InvClose(playerid);
    SavanaCefReset(playerid);
    BankReset(playerid);
    CharacterReset(playerid);
    SetPlayerVirtualWorld(playerid, SCENE_WORLD_BASE + playerid);
    SetPlayerPos(playerid, SCENE_X, SCENE_Y+SCENE_GROUP_RADIUS, SCENE_Z);
    SetSpawnInfo(playerid, NO_TEAM, 0, SCENE_X, SCENE_Y+SCENE_GROUP_RADIUS, SCENE_Z, 0.0, WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);
    TogglePlayerSpectating(playerid, true);
    CharacterCamera(playerid);
    AuthStart(playerid);
    return 1;
}
public OnPlayerDisconnect(playerid, reason)
{
    if (IsPlayerNPC(playerid)) return 1;
    #pragma unused reason
    InvClose(playerid);
    SavanaCefReset(playerid);
    BankReset(playerid);
    CharacterReset(playerid);
    SessionEnd(playerid);
    return 1;
}
public OnPlayerRequestClass(playerid, classid)
{
    if (IsPlayerNPC(playerid)) return 1;
    #pragma unused classid
    return CharacterReady(playerid);
}
public OnPlayerRequestSpawn(playerid)
{
    if (IsPlayerNPC(playerid)) return 1;
    return CharacterReady(playerid) || (SessionReady(playerid) && gCharPhase[playerid] == CHAR_STAGE);
}
public OnPlayerSpawn(playerid)
{
    if (IsPlayerNPC(playerid)) return 1;
    if (SessionReady(playerid) && gCharPhase[playerid] == CHAR_STAGE) return CharStageSpawn(playerid);
    if (!CharacterReady(playerid))
    {
        TogglePlayerSpectating(playerid, true);
        return 1;
    }
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerInterior(playerid, 0);
    SetPlayerTime(playerid, 12, 0);
    SetPlayerPos(playerid, SAVANA_SPAWN_X, SAVANA_SPAWN_Y, SAVANA_SPAWN_Z);
    SetPlayerFacingAngle(playerid, 0.0);
    ResetPlayerWeapons(playerid);
    SetPlayerSkin(playerid, gActiveSkin[playerid]);
    SetCameraBehindPlayer(playerid);
    TogglePlayerControllable(playerid, true);
    SendClientMessage(playerid, COLOR_INFO, "Savana | Karakteriniz ile Los Santos'a hos geldiniz.");
    BankReset(playerid);
    ResetPlayerMoney(playerid);
    BankLoad(playerid, false);
    return 1;
}
public OnPlayerDeath(playerid, killerid, WEAPON:reason)
{
    if (IsPlayerNPC(playerid)) return 1;
    #pragma unused killerid, reason
    InvClose(playerid);
    BankReset(playerid);
    if (SessionReady(playerid) && !CharacterReady(playerid))
        return AuthClose(playerid, "Sahne oturumu sonlandi. Tekrar baglanin.");
    return 1;
}
public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    if (AuthDialog(playerid, dialogid, response, inputtext)) return 1;
    if (InvDialog(playerid, dialogid, response)) return 1;
    if (BankDialog(playerid, dialogid, response, listitem, inputtext)) return 1;
    return CharDialog(playerid, dialogid, response, listitem, inputtext);
}
public OnPlayerText(playerid, text[])
{
    if (CharacterReady(playerid)) RPChatSend(playerid, RP_IC, text);
    return 0;
}
public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!SessionReady(playerid)) return 1;
    if (!strcmp(cmdtext, "/envanter", true) || !strcmp(cmdtext, "/i", true) || !strcmp(cmdtext, "/iklasik", true))
    {
        if (gBankPhase[playerid] != BANK_CLOSED)
        {
            SendClientMessage(playerid, COLOR_ERROR, "Savana | Banka islemi devam ediyor.");
            return 1;
        }
        new bool:classic = !strcmp(cmdtext, "/iklasik", true);
        if (gInvState[playerid] == INV_CLOSED) gCefClassic[playerid] = classic;
        return InvOpen(playerid);
    }
    if (!strcmp(cmdtext, "/cefkontrol", true))
    {
        SendClientMessage(playerid, COLOR_INFO, "Savana | CEF init=%d ready=%d open=%d browser=%d page=%d fail=%d", gCefInitState[playerid], gCefReady[playerid], gCefOpen[playerid], gCefCreated[playerid], gCefPage[playerid], gCefFailure[playerid]);
        return 1;
    }
    if (BankCommand(playerid, cmdtext)) return 1;
    if (RPChatCommand(playerid, cmdtext)) return 1;
    if (!strcmp(cmdtext, "/sahnetest", true) && !CharacterReady(playerid))
    {
        if (gSceneStarted[playerid])
        {
            new missing = SceneReport(playerid);
            new msg[96];
            format(msg, sizeof msg, "Savana | Sahne tanisi: gorunurluk bekleyen NPC=%d. Konsol logunu kontrol edin.", missing);
            SendClientMessage(playerid, COLOR_INFO, msg);
        }
        return 1;
    }
    if (!strcmp(cmdtext, "/sahnekontrol", true) && !CharacterReady(playerid))
    {
        if (gCharPhase[playerid] == CHAR_MENU || gCharPhase[playerid] == CHAR_PREVIEW)
        {
            SceneReset(playerid);
            gSceneControl[playerid] = !gSceneControl[playerid];
            SendClientMessage(playerid, COLOR_INFO, gSceneControl[playerid] ? "Savana | Alternatif eski cati - kontrol." : "Savana | Varsayilan gece terasi.");
            if (gCharPhase[playerid] == CHAR_MENU) return CharMenu(playerid);
            return CharPreview(playerid);
        }
        return 1;
    }
    if (!strcmp(cmdtext, "/sahneyenile", true) && !CharacterReady(playerid))
    {
        if (gCharPhase[playerid] == CHAR_MENU || gCharPhase[playerid] == CHAR_PREVIEW)
        {
            SceneReset(playerid);
            if (gCharPhase[playerid] == CHAR_MENU) return CharMenu(playerid);
            return CharPreview(playerid);
        }
        return 1;
    }
    if (!strcmp(cmdtext, "/karakter", true) && !CharacterReady(playerid))
    {
        if (gCharPhase[playerid] == CHAR_MENU) CharMenu(playerid);
        else if (gCharPhase[playerid] == CHAR_PREVIEW) CharPreview(playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/durum", true))
    {
        SendClientMessage(playerid, COLOR_INFO, "Savana v0.4.3 | Oturum ve whitelist dogrulandi.");
        if (CharacterReady(playerid)) SendClientMessage(playerid, COLOR_INFO, gCharName[playerid]);
        return 1;
    }
    SendClientMessage(playerid, COLOR_INFO, "Bu komut v0.4.3'da kullanilamiyor.");
    return 1;
}

public OnPlayerClickTextDraw(playerid, Text:clickedid)
{
    if (clickedid == Text:INVALID_TEXT_DRAW)
    {
        if (gInvState[playerid] == INV_OPEN && gCharUIVisible[playerid]) return InvClose(playerid);
        return CharCursorCancelled(playerid);
    }
    return 0;
}
public OnPlayerClickPlayerTextDraw(playerid, PlayerText:playertextid)
{
    if (InvClick(playerid, playertextid)) return 1;
    return CharClick(playerid, playertextid);
}

public OnPlayerStreamIn(playerid, forplayerid)
{
    if (IsPlayerNPC(playerid)) ShowPlayerNameTagForPlayer(forplayerid, playerid, false);
    return 1;
}

public OnPlayerStateChange(playerid, PLAYER_STATE:newstate, PLAYER_STATE:oldstate)
{
    #pragma unused oldstate
    if (newstate != PLAYER_STATE_ONFOOT && gInvState[playerid] != INV_CLOSED) InvClose(playerid);
    if (newstate != PLAYER_STATE_ONFOOT && (gBankPhase[playerid] == BANK_MENU || gBankPhase[playerid] == BANK_AMOUNT)) BankClose(playerid);
    return 1;
}
