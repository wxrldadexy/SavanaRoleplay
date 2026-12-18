#include <open.mp>
#include <a_mysql>
#include <bcrypt>

#include <savana_config>
#include <savana_database>
#include <savana_sessions>
#include <savana_auth>

main() {}

public OnGameModeInit()
{
    SetGameModeText("Savana Roleplay v0.1.0");
    ShowPlayerMarkers(PLAYER_MARKERS_MODE_OFF);
    EnableStuntBonusForAll(false);
    AddPlayerClass(0, 1481.0, -1771.0, 18.8, 0.0, WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);
    DatabaseStart();
    printf("[SAVANA] CORE v0.1.0 | DB ready=%d", DatabaseReady());
    return 1;
}
public OnGameModeExit()
{
    DatabaseStop();
    return 1;
}
public OnPlayerConnect(playerid)
{
    SessionStart(playerid);
    TogglePlayerSpectating(playerid, true);
    SetPlayerVirtualWorld(playerid, 1000 + playerid);
    AuthStart(playerid);
    return 1;
}
public OnPlayerDisconnect(playerid, reason)
{
    #pragma unused reason
    SessionEnd(playerid);
    return 1;
}
public OnPlayerRequestClass(playerid, classid)
{
    #pragma unused classid
    return SessionReady(playerid);
}
public OnPlayerRequestSpawn(playerid)
{
    return SessionReady(playerid);
}
public OnPlayerSpawn(playerid)
{
    if (!SessionReady(playerid))
    {
        TogglePlayerSpectating(playerid, true);
        return 1;
    }
    SetPlayerVirtualWorld(playerid, 1000 + playerid);
    SetPlayerPos(playerid, 1481.0, -1771.0, 18.8);
    SetPlayerFacingAngle(playerid, 0.0);
    ResetPlayerWeapons(playerid);
    TogglePlayerControllable(playerid, false);
    SendClientMessage(playerid, COLOR_INFO, "Savana | Whitelist onaylandi. Karakter modulu v0.2'de.");
    return 1;
}
public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    #pragma unused listitem
    return AuthDialog(playerid, dialogid, response, inputtext);
}
public OnPlayerText(playerid, text[])
{
    #pragma unused playerid, text
    // No global chat in the pre-character core.
    return 0;
}
public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!SessionReady(playerid)) return 1;
    if (!strcmp(cmdtext, "/durum", true))
    {
        SendClientMessage(playerid, COLOR_INFO, "Savana v0.1.0 | Oturum ve whitelist dogrulandi.");
        return 1;
    }
    SendClientMessage(playerid, COLOR_INFO, "Bu komut v0.1.0'da kullanilamiyor.");
    return 1;
}
