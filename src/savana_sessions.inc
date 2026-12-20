enum E_AUTH_STATE
{
    AUTH_NONE,
    AUTH_LOOKUP,
    AUTH_REGISTER,
    AUTH_HASHING,
    AUTH_INSERTING,
    AUTH_LOGIN,
    AUTH_VERIFYING,
    AUTH_APPROVAL,
    AUTH_APPLICATION,
    AUTH_APPLICATION_WAIT,
    AUTH_READY,
    AUTH_CLOSING
}
new E_AUTH_STATE:gAuthState[MAX_PLAYERS];
new gGeneration[MAX_PLAYERS];
new gAccountId[MAX_PLAYERS];
new gMuteUntil[MAX_PLAYERS];
new gAttempts[MAX_PLAYERS];
new gAuthTimer[MAX_PLAYERS];
new gAccountName[MAX_PLAYERS][MAX_PLAYER_NAME + 1];
new gPasswordHash[MAX_PLAYERS][BCRYPT_HASH_LENGTH];

stock SessionStart(playerid)
{
    gGeneration[playerid]++;
    gAuthState[playerid] = AUTH_LOOKUP;
    gAccountId[playerid] = 0;
    gMuteUntil[playerid] = 0;
    gAttempts[playerid] = 0;
    gPasswordHash[playerid][0] = EOS;
    GetPlayerName(playerid, gAccountName[playerid], MAX_PLAYER_NAME + 1);
    return 1;
}
stock SessionEnd(playerid)
{
    if (gAuthTimer[playerid] != 0) KillTimer(gAuthTimer[playerid]);
    gAuthTimer[playerid] = 0;
    gGeneration[playerid]++;
    gAuthState[playerid] = AUTH_NONE;
    gAccountId[playerid] = 0;
    gMuteUntil[playerid] = 0;
    gAttempts[playerid] = 0;
    gAccountName[playerid][0] = EOS;
    gPasswordHash[playerid][0] = EOS;
    return 1;
}
stock bool:SessionMatches(playerid, generation, E_AUTH_STATE:expected)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return false;
    return IsPlayerConnected(playerid) && gGeneration[playerid] == generation &&
           gAuthState[playerid] == expected;
}
stock bool:SessionReady(playerid)
{
    return gAuthState[playerid] == AUTH_READY;
}
