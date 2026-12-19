// Fictional in-game money only. Database balance is authoritative; HUD is a mirror.
#define BANK_MAX (1000000)
#define BANK_ATM_X (1485.5)
#define BANK_ATM_Y (-1769.0)
#define BANK_ATM_Z (18.3)
#define BANK_MENU_DIALOG (1150)
#define BANK_DEPOSIT_DIALOG (1151)
#define BANK_WITHDRAW_DIALOG (1152)
enum E_BANK_PHASE { BANK_CLOSED, BANK_LOADING, BANK_MENU, BANK_AMOUNT, BANK_WRITING }
new E_BANK_PHASE:gBankPhase[MAX_PLAYERS];
new gBankCash[MAX_PLAYERS], gBankBalance[MAX_PLAYERS], gBankToken[MAX_PLAYERS], gBankTimer[MAX_PLAYERS];
new bool:gBankReady[MAX_PLAYERS], bool:gBankShow[MAX_PLAYERS], bool:gBankDeposit[MAX_PLAYERS];
forward BankSeeded(playerid, generation, charid, token);
forward BankLoaded(playerid, generation, charid, token);
forward BankChanged(playerid, generation, charid, token, amount, deposit);
forward BankTimeout(playerid, generation, token);
forward BankAmountDialog(playerid, generation, token);

stock BankSetup()
{
    new obj = CreateObject(19324, BANK_ATM_X, BANK_ATM_Y, BANK_ATM_Z, 0.0, 0.0, 0.0, 80.0);
    new Text3D:label = Create3DTextLabel("Savana Bank\n/atm", 0xD8B474FF, BANK_ATM_X, BANK_ATM_Y, BANK_ATM_Z+1.6, 15.0, 0, false);
    return (obj != INVALID_OBJECT_ID && label != Text3D:INVALID_3DTEXT_ID);
}
stock bool:BankNear(playerid)
{
    return CharacterReady(playerid) && GetPlayerState(playerid) == PLAYER_STATE_ONFOOT &&
        GetPlayerVirtualWorld(playerid) == 0 && GetPlayerInterior(playerid) == 0 &&
        IsPlayerInRangeOfPoint(playerid, 3.0, BANK_ATM_X, BANK_ATM_Y, BANK_ATM_Z);
}
stock BankStopTimer(playerid)
{
    if (gBankTimer[playerid]) KillTimer(gBankTimer[playerid]);
    gBankTimer[playerid] = 0;
}
stock BankClose(playerid)
{
    new E_BANK_PHASE:previous = gBankPhase[playerid];
    gBankPhase[playerid] = BANK_CLOSED;
    gBankToken[playerid]++;
    BankStopTimer(playerid);
    if (previous == BANK_MENU || previous == BANK_AMOUNT) HidePlayerDialog(playerid);
    if (previous == BANK_LOADING || previous == BANK_WRITING) gBankReady[playerid] = false;
    return 1;
}
stock BankReset(playerid)
{
    BankClose(playerid);
    gBankReady[playerid] = false;
    gBankCash[playerid] = 0;
    gBankBalance[playerid] = 0;
    return 1;
}
stock bool:BankMatches(playerid, generation, charid, token, E_BANK_PHASE:expected)
{
    return SessionMatches(playerid, generation, AUTH_READY) && CharacterReady(playerid) &&
        gCharId[playerid] == charid && gBankToken[playerid] == token && gBankPhase[playerid] == expected;
}
stock BankWait(playerid)
{
    BankStopTimer(playerid);
    gBankTimer[playerid] = SetTimerEx("BankTimeout", 10000, false, "iii", playerid, gGeneration[playerid], gBankToken[playerid]);
}
public BankTimeout(playerid, generation, token)
{
    if (!SessionMatches(playerid, generation, AUTH_READY) || token != gBankToken[playerid]) return 1;
    gBankTimer[playerid] = 0;
    BankClose(playerid);
    SendClientMessage(playerid, COLOR_ERROR, "Savana | Bakiye yanit vermedi. /para veya /atm ile yeniden sorgulayin.");
    return 1;
}
stock BankHUD(playerid)
{
    ResetPlayerMoney(playerid);
    GivePlayerMoney(playerid, gBankCash[playerid]);
}
stock BankMenu(playerid)
{
    if (!BankNear(playerid) || gInvState[playerid] != INV_CLOSED) return BankClose(playerid);
    gBankPhase[playerid] = BANK_MENU;
    new title[64];
    format(title, sizeof title, "Savana Bank | Nakit $%d | Banka $%d", gBankCash[playerid], gBankBalance[playerid]);
    return ShowPlayerDialog(playerid, BANK_MENU_DIALOG, DIALOG_STYLE_LIST, title, "Para yatir\nPara cek", "Sec", "Kapat");
}
stock BankLoad(playerid, bool:show)
{
    if (!CharacterReady(playerid) || gBankPhase[playerid] != BANK_CLOSED) return 1;
    gBankPhase[playerid] = BANK_LOADING;
    gBankShow[playerid] = show;
    gBankReady[playerid] = false;
    gBankToken[playerid]++;
    BankWait(playerid);
    new query[128], charid = gCharId[playerid];
    mysql_format(gDB, query, sizeof query, "INSERT IGNORE INTO character_wallets(character_id) VALUES (%d)", charid);
    mysql_tquery(gDB, query, "BankSeeded", "iiii", playerid,gGeneration[playerid],charid,gBankToken[playerid]);
    return 1;
}
public BankSeeded(playerid, generation, charid, token)
{
    if (!BankMatches(playerid, generation, charid, token, BANK_LOADING)) return 1;
    new query[144];
    mysql_format(gDB, query, sizeof query, "SELECT cash,bank FROM character_wallets WHERE character_id=%d", charid);
    mysql_tquery(gDB, query, "BankLoaded", "iiii", playerid,generation,charid,token);
    return 1;
}
public BankLoaded(playerid, generation, charid, token)
{
    if (!BankMatches(playerid, generation, charid, token, BANK_LOADING)) return 1;
    BankStopTimer(playerid);
    if (cache_num_rows() != 1)
    {
        BankClose(playerid);
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Cuzdan yuklenemedi.");
        return 1;
    }
    new cash, bank;
    cache_get_value_name_int(0, "cash", cash);
    cache_get_value_name_int(0, "bank", bank);
    if (cash < 0 || cash > BANK_MAX || bank < 0 || bank > BANK_MAX) return BankClose(playerid);
    gBankCash[playerid] = cash;
    gBankBalance[playerid] = bank;
    gBankReady[playerid] = true;
    BankHUD(playerid);
    if (gBankShow[playerid] && BankNear(playerid) && gInvState[playerid] == INV_CLOSED) return BankMenu(playerid);
    gBankPhase[playerid] = BANK_CLOSED;
    SendClientMessage(playerid, COLOR_INFO, "Savana | Nakit: $%d. Banka bakiyesi icin ATM kullanin.", cash);
    return 1;
}
stock BankCommand(playerid, const cmdtext[])
{
    if (!CharacterReady(playerid)) return 0;
    if (!strcmp(cmdtext, "/para", true))
    {
        if (gBankPhase[playerid] != BANK_CLOSED) return 1;
        if (!gBankReady[playerid]) return BankLoad(playerid, false);
        BankHUD(playerid);
        SendClientMessage(playerid, COLOR_INFO, "Savana | Nakit: $%d", gBankCash[playerid]);
        return 1;
    }
    if (strcmp(cmdtext, "/atm", true) && strcmp(cmdtext, "/banka", true)) return 0;
    if (!BankNear(playerid))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Savana | ATM'ye yaklasin (ilk ATM: Pershing Square, dogma noktasinin yani).");
        return 1;
    }
    if (gInvState[playerid] != INV_CLOSED)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Once envanteri kapatin.");
        return 1;
    }
    if (gBankPhase[playerid] != BANK_CLOSED) return 1;
    return BankLoad(playerid, true);
}
stock BankReadAmount(const value[])
{
    new len = strlen(value);
    if (len < 1 || len > 7) return 0;
    for (new i = 0; i < len; i++) if (value[i] < '0' || value[i] > '9') return 0;
    new amount = strval(value);
    return (amount >= 1 && amount <= BANK_MAX) ? amount : 0;
}
stock BankWrite(playerid, amount)
{
    if (!BankNear(playerid) || !gBankReady[playerid] || amount <= 0 || amount > BANK_MAX) return BankClose(playerid);
    new cash = gBankCash[playerid], bank = gBankBalance[playerid], bool:deposit = gBankDeposit[playerid];
    if ((deposit && (cash < amount || bank > BANK_MAX-amount)) ||
        (!deposit && (bank < amount || cash > BANK_MAX-amount)))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Yetersiz bakiye veya hesap limiti.");
        return BankMenu(playerid);
    }
    gBankPhase[playerid] = BANK_WRITING;
    BankWait(playerid);
    new query[256], charid = gCharId[playerid];
    // Both sides of the exchange are changed atomically; compare expected balances.
    mysql_format(gDB, query, sizeof query, "UPDATE character_wallets SET cash=%d,bank=%d WHERE character_id=%d AND cash=%d AND bank=%d",
        deposit ? cash-amount : cash+amount, deposit ? bank+amount : bank-amount, charid,cash,bank);
    mysql_tquery(gDB, query, "BankChanged", "iiiiii", playerid,gGeneration[playerid],charid,gBankToken[playerid],amount,_:deposit);
    return 1;
}
public BankChanged(playerid, generation, charid, token, amount, deposit)
{
    if (!BankMatches(playerid, generation, charid, token, BANK_WRITING)) return 1;
    BankStopTimer(playerid);
    if (cache_affected_rows() != 1)
    {
        BankClose(playerid);
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Islem onaylanmadi. Bakiyeyi yeniden sorgulayin.");
        return 1;
    }
    gBankCash[playerid] += deposit ? -amount : amount;
    gBankBalance[playerid] += deposit ? amount : -amount;
    BankHUD(playerid);
    SendClientMessage(playerid, COLOR_INFO, "Savana Bank | $%d %s. Nakit $%d | Banka $%d", amount, deposit ? ("yatirildi") : ("cekildi"), gBankCash[playerid], gBankBalance[playerid]);
    gBankPhase[playerid] = BANK_CLOSED;
    if (BankNear(playerid) && gInvState[playerid] == INV_CLOSED) return BankMenu(playerid);
    return 1;
}
public BankAmountDialog(playerid, generation, token)
{
    if (!SessionMatches(playerid, generation, AUTH_READY) || token != gBankToken[playerid] || gBankPhase[playerid] != BANK_AMOUNT) return 1;
    gBankTimer[playerid] = 0;
    if (!BankNear(playerid)) return BankClose(playerid);
    return ShowPlayerDialog(playerid, gBankDeposit[playerid] ? BANK_DEPOSIT_DIALOG : BANK_WITHDRAW_DIALOG,
        DIALOG_STYLE_INPUT, gBankDeposit[playerid] ? ("Savana Bank | Para yatir") : ("Savana Bank | Para cek"), "Islem tutarini rakamla girin ($).", "Onayla", "Geri");
}
stock BankDialog(playerid, dialogid, response, listitem, const inputtext[])
{
    if (dialogid < BANK_MENU_DIALOG || dialogid > BANK_WITHDRAW_DIALOG) return 0;
    if (!BankNear(playerid)) return BankClose(playerid);
    if (dialogid == BANK_MENU_DIALOG && gBankPhase[playerid] == BANK_MENU)
    {
        if (!response) return BankClose(playerid);
        if (listitem != 0 && listitem != 1) return BankClose(playerid);
        gBankDeposit[playerid] = (listitem == 0);
        gBankPhase[playerid] = BANK_AMOUNT;
        HidePlayerDialog(playerid);
        gBankTimer[playerid] = SetTimerEx("BankAmountDialog", 180, false, "iii", playerid, gGeneration[playerid], gBankToken[playerid]);
        return 1;
    }
    if (gBankPhase[playerid] != BANK_AMOUNT || gBankTimer[playerid] ||
        dialogid != (gBankDeposit[playerid] ? BANK_DEPOSIT_DIALOG : BANK_WITHDRAW_DIALOG)) return 1;
    if (!response) return BankMenu(playerid);
    new amount = BankReadAmount(inputtext);
    if (!amount)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Gecersiz tutar.");
        return BankMenu(playerid);
    }
    return BankWrite(playerid, amount);
}
