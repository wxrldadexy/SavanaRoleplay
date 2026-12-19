// v0.3 inventory: DB-authoritative, fixed catalogue and persistent per-character stacks.
#define INV_ITEMS (5)
#define INV_CAPACITY (10000)
#define INV_DIALOG_DROP (1140)
enum E_INV_STATE { INV_CLOSED, INV_LOADING, INV_OPEN, INV_CONFIRM, INV_WRITING }
enum E_INV_ITEM { INV_WATER, INV_FOOD, INV_BANDAGE, INV_PHONE, INV_ID }
new const gInvName[][] = {"Su", "Sandvic", "Bandaj", "Telefon", "Kimlik"};
new const gInvGrams[] = {500, 250, 100, 180, 20};
new E_INV_STATE:gInvState[MAX_PLAYERS];
new gInvQuantity[MAX_PLAYERS][INV_ITEMS], gInvSelect[MAX_PLAYERS];
new gInvToken[MAX_PLAYERS], gInvTimer[MAX_PLAYERS];
forward InvSeeded(playerid, generation, charid, token);
forward InvLoaded(playerid, generation, charid, token);
forward InvDebited(playerid, generation, charid, token, item, used);
forward InvTimeout(playerid, generation, token);

stock InvStopTimer(playerid)
{
    if (gInvTimer[playerid]) KillTimer(gInvTimer[playerid]);
    gInvTimer[playerid] = 0;
}
stock InvClose(playerid)
{
    new E_INV_STATE:previous = gInvState[playerid];
    gInvState[playerid] = INV_CLOSED;
    gInvToken[playerid]++;
    InvStopTimer(playerid);
    SavanaCefClose(playerid);
    if (previous == INV_OPEN) CharHideUI(playerid);
    if (previous == INV_CONFIRM) HidePlayerDialog(playerid);
    return 1;
}
stock bool:InvCanOpen(playerid)
{
    return CharacterReady(playerid) && GetPlayerState(playerid) == PLAYER_STATE_ONFOOT;
}
stock bool:InvMatches(playerid, generation, charid, token, E_INV_STATE:expected)
{
    return SessionMatches(playerid, generation, AUTH_READY) && CharacterReady(playerid) &&
        gCharId[playerid] == charid && gInvToken[playerid] == token && gInvState[playerid] == expected;
}
stock InvWeight(playerid)
{
    new weight;
    for (new i = 0; i < INV_ITEMS; i++) weight += gInvQuantity[playerid][i]*gInvGrams[i];
    return weight;
}
stock InvShow(playerid)
{
    if (!InvCanOpen(playerid)) return InvClose(playerid);
    gInvState[playerid] = INV_OPEN;
    if (SavanaCefShow(playerid)) return 1;
    CharBeginUI(playerid);
    CharRect(playerid, 0, 207.0, 91.0, 226.0, 259.0, UI_PANEL);
    CharRect(playerid, 1, 207.0, 91.0, 226.0, 1.0, UI_GOLD);
    CharText(playerid, 2, 218.0, 101.0, "ENVANTER", 0.30, 1.5, UI_GOLD);
    new line[72], used, weight = InvWeight(playerid);
    for (new i = 0; i < INV_ITEMS; i++) if (gInvQuantity[playerid][i] > 0) used++;
    format(line, sizeof line, "%.2f / 10.00 kg  |  %d / %d tur", float(weight)/1000.0, used, INV_ITEMS);
    CharText(playerid, 3, 218.0, 121.0, line, 0.19, 1.0, UI_LIGHT);
    CharRect(playerid, 4, 218.0, 138.0, 204.0, 3.0, UI_ROW);
    if (weight > 0) CharRect(playerid, 5, 218.0, 138.0, 204.0*float(weight)/float(INV_CAPACITY), 3.0, UI_GOLD);
    for (new i = 0; i < INV_ITEMS; i++)
    {
        new n = 10+i*3;
        new Float:y = 151.0+float(i)*29.0;
        CharRect(playerid, n, 218.0, y, 204.0, 24.0, gInvSelect[playerid] == i ? 0x62523AFF : UI_ROW, true);
        CharText(playerid, n+1, 225.0, y+6.0, gInvName[i], 0.21, 0.95, gInvQuantity[playerid][i] ? UI_LIGHT : UI_MUTED);
        format(line, sizeof line, "%d adet  |  %.2f kg", gInvQuantity[playerid][i], float(gInvQuantity[playerid][i]*gInvGrams[i])/1000.0);
        CharText(playerid, n+2, 345.0, y+7.0, line, 0.16, 0.85, UI_MUTED);
    }
    CharCompactButton(playerid, 30, 218.0, 305.0, 76.0, 24.0, "Kullan", true);
    CharCompactButton(playerid, 32, 300.0, 305.0, 56.0, 24.0, "At");
    CharCompactButton(playerid, 34, 362.0, 305.0, 60.0, 24.0, "Kapat");
    CharCenteredLabel(playerid, 36, 320.0, 334.0, "ESC - Kapat", 0.16, 0.85, UI_MUTED);
    SelectTextDraw(playerid, UI_HOVER);
    return 1;
}
stock InvWait(playerid)
{
    InvStopTimer(playerid);
    gInvTimer[playerid] = SetTimerEx("InvTimeout", 10000, false, "iii", playerid, gGeneration[playerid], gInvToken[playerid]);
}
public InvTimeout(playerid, generation, token)
{
    if (!SessionMatches(playerid, generation, AUTH_READY) || gInvToken[playerid] != token) return 1;
    gInvTimer[playerid] = 0;
    InvClose(playerid);
    SendClientMessage(playerid, COLOR_ERROR, "Savana | Envanter yanit vermedi. Tekrar acarak kaydi kontrol edin.");
    return 1;
}
stock InvOpen(playerid)
{
    if (!InvCanOpen(playerid))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Envanteri sadece karakterinizle yaya iken acabilirsiniz.");
        return 1;
    }
    if (gInvState[playerid] == INV_OPEN) return InvClose(playerid);
    if (gInvState[playerid] != INV_CLOSED) return 1;
    gInvState[playerid] = INV_LOADING;
    gInvSelect[playerid] = 0;
    gInvToken[playerid]++;
    InvWait(playerid);
    new query[256], id = gCharId[playerid];
    // Idempotent starter kit; zero-quantity rows are never deleted or replenished.
    mysql_format(gDB, query, sizeof query, "INSERT IGNORE INTO character_inventory(character_id,item_id,quantity) VALUES (%d,1,2),(%d,2,2),(%d,3,2),(%d,4,1),(%d,5,1)", id,id,id,id,id);
    mysql_tquery(gDB, query, "InvSeeded", "iiii", playerid, gGeneration[playerid], id, gInvToken[playerid]);
    return 1;
}
public InvSeeded(playerid, generation, charid, token)
{
    if (!InvMatches(playerid, generation, charid, token, INV_LOADING)) return 1;
    new query[144];
    mysql_format(gDB, query, sizeof query, "SELECT item_id,quantity FROM character_inventory WHERE character_id=%d ORDER BY item_id", charid);
    mysql_tquery(gDB, query, "InvLoaded", "iiii", playerid, generation, charid, token);
    return 1;
}
public InvLoaded(playerid, generation, charid, token)
{
    if (!InvMatches(playerid, generation, charid, token, INV_LOADING)) return 1;
    InvStopTimer(playerid);
    if (cache_num_rows() != INV_ITEMS) return InvClose(playerid);
    for (new i = 0; i < INV_ITEMS; i++)
    {
        new item, quantity;
        cache_get_value_name_int(i, "item_id", item);
        cache_get_value_name_int(i, "quantity", quantity);
        if (item != i+1 || quantity < 0 || quantity > 100) return InvClose(playerid);
        gInvQuantity[playerid][i] = quantity;
    }
    if (InvWeight(playerid) > INV_CAPACITY)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Envanter veri siniri asildi.");
        return InvClose(playerid);
    }
    return InvShow(playerid);
}
stock InvDebit(playerid, bool:used)
{
    new item = gInvSelect[playerid];
    if (!InvCanOpen(playerid) || item < 0 || item >= _:INV_PHONE || gInvQuantity[playerid][item] <= 0) return InvClose(playerid);
    gInvState[playerid] = INV_WRITING;
    CharHideUI(playerid);
    InvWait(playerid);
    new query[200], charid = gCharId[playerid];
    // Conditional atomic debit: callbacks never grant effects without a committed row.
    mysql_format(gDB, query, sizeof query, "UPDATE character_inventory SET quantity=quantity-1 WHERE character_id=%d AND item_id=%d AND quantity=%d AND quantity>0", charid,item+1,gInvQuantity[playerid][item]);
    mysql_tquery(gDB, query, "InvDebited", "iiiiii", playerid,gGeneration[playerid],charid,gInvToken[playerid],item,_:used);
    return 1;
}
public InvDebited(playerid, generation, charid, token, item, used)
{
    if (!InvMatches(playerid, generation, charid, token, INV_WRITING)) return 1;
    InvStopTimer(playerid);
    if (cache_affected_rows() != 1)
    {
        InvClose(playerid);
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Esya degismedi. Envanteri yeniden acin.");
        return 1;
    }
    gInvQuantity[playerid][item]--;
    if (used && InvCanOpen(playerid))
    {
        if (item == _:INV_BANDAGE)
        {
            new Float:health;
            GetPlayerHealth(playerid, health);
            if (health > 0.0 && health < 100.0) SetPlayerHealth(playerid, health+20.0 > 100.0 ? 100.0 : health+20.0);
        }
        SendClientMessage(playerid, COLOR_INFO, "Savana | %s kullanildi.", gInvName[item]);
    }
    else SendClientMessage(playerid, COLOR_INFO, "Savana | %s envanterden cikarildi.", gInvName[item]);
    return InvShow(playerid);
}
stock InvClick(playerid, PlayerText:clicked)
{
    if (gInvState[playerid] != INV_OPEN || !gCharUIVisible[playerid]) return 0;
    if (!InvCanOpen(playerid)) return InvClose(playerid);
    for (new i = 0; i < INV_ITEMS; i++)
        if (clicked == gCharUI[playerid][10+i*3])
        {
            gInvSelect[playerid] = i;
            return InvShow(playerid);
        }
    if (clicked == gCharUI[playerid][34]) return InvClose(playerid);
    new item = gInvSelect[playerid];
    if (clicked != gCharUI[playerid][30] && clicked != gCharUI[playerid][32]) return 1;
    if (gInvQuantity[playerid][item] <= 0)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Bu esya envanterinizde yok.");
        return 1;
    }
    if (clicked == gCharUI[playerid][32])
    {
        if (item >= _:INV_PHONE)
        {
            SendClientMessage(playerid, COLOR_ERROR, "Savana | Kimlik ve telefon atilamaz.");
            return 1;
        }
        gInvState[playerid] = INV_CONFIRM;
        CharHideUI(playerid);
        return ShowPlayerDialog(playerid, INV_DIALOG_DROP, DIALOG_STYLE_MSGBOX, "Savana | Esyayi at", "Bir adet esya kalici olarak silinecek. Onayliyor musunuz?", "At", "Vazgec");
    }
    return InvUse(playerid);
}
stock InvUse(playerid)
{
    new item = gInvSelect[playerid];
    if (item < 0 || item >= INV_ITEMS || gInvQuantity[playerid][item] <= 0) return 1;
    if (item == _:INV_ID)
    {
        new name[25];
        CharDisplayName(gCharName[playerid], name, sizeof name);
        SendClientMessage(playerid, COLOR_INFO, "Savana | Kimlik: %s", name);
        return 1;
    }
    if (item == _:INV_PHONE)
    {
        SendClientMessage(playerid, COLOR_INFO, "Savana | Telefon sistemi henuz etkin degil.");
        return 1;
    }
    if (item == _:INV_BANDAGE)
    {
        new Float:health;
        GetPlayerHealth(playerid, health);
        if (health >= 100.0 || health <= 0.0)
        {
            SendClientMessage(playerid, COLOR_ERROR, "Savana | Bandaj icin yarali olmaniz gerekir.");
            return 1;
        }
    }
    return InvDebit(playerid, true);
}
stock InvDialog(playerid, dialogid, response)
{
    if (dialogid != INV_DIALOG_DROP || gInvState[playerid] != INV_CONFIRM) return 0;
    if (!InvCanOpen(playerid)) return InvClose(playerid);
    if (!response) return InvShow(playerid);
    return InvDebit(playerid, false);
}
