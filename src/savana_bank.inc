// Fictional in-game money only. Database balance is authoritative; HUD is a mirror.
#define BANK_MAX (1000000)
#define BANK_ATM_X (1485.5)
#define BANK_ATM_Y (-1769.0)
#define BANK_ATM_Z (18.3)
enum E_BANK_PHASE { BANK_CLOSED, BANK_LOADING, BANK_MENU, BANK_WRITING }
new E_BANK_PHASE:gBankPhase[MAX_PLAYERS];
new gBankCash[MAX_PLAYERS], gBankBalance[MAX_PLAYERS], gBankToken[MAX_PLAYERS], gBankTimer[MAX_PLAYERS];
new bool:gBankReady[MAX_PLAYERS], bool:gBankShow[MAX_PLAYERS], bool:gBankDeposit[MAX_PLAYERS];
forward BankSeeded(playerid, generation, charid, token);
forward BankLoaded(playerid, generation, charid, token);
forward BankChanged(playerid, generation, charid, token, amount, deposit);
forward BankTimeout(playerid, generation, token);

#define BANK_ATM_LIMIT (64)
enum E_ATM { ATM_ID,Float:ATM_X,Float:ATM_Y,Float:ATM_Z,Float:ATM_A,ATM_OBJECT,Text3D:ATM_LABEL }
new gBankAtm[BANK_ATM_LIMIT][E_ATM],bool:gBankAtmReady;
stock BankAtmFree()
{
    for(new i;i<BANK_ATM_LIMIT;i++)if(!gBankAtm[i][ATM_ID])return i;
    return -1;
}
stock bool:BankAtmCreate(slot,id,Float:x,Float:y,Float:z,Float:a)
{
    new objectid=CreateObject(19324,x,y,z,0.0,0.0,a,80.0);
    if(objectid==INVALID_OBJECT_ID)return false;
    new Text3D:label=Create3DTextLabel("Savana Bank\n/atm - /banka",0xD8B474FF,x,y,z+1.6,15.0,0,false);
    if(label==Text3D:INVALID_3DTEXT_ID){DestroyObject(objectid);return false;}
    gBankAtm[slot][ATM_ID]=id;gBankAtm[slot][ATM_X]=x;gBankAtm[slot][ATM_Y]=y;gBankAtm[slot][ATM_Z]=z;gBankAtm[slot][ATM_A]=a;gBankAtm[slot][ATM_OBJECT]=objectid;gBankAtm[slot][ATM_LABEL]=label;
    return true;
}
stock BankAtmDestroy(slot)
{
    if(!gBankAtm[slot][ATM_ID])return 1;
    DestroyObject(gBankAtm[slot][ATM_OBJECT]);Delete3DTextLabel(gBankAtm[slot][ATM_LABEL]);gBankAtm[slot][ATM_ID]=0;
    return 1;
}
stock BankSetup()
{
    gBankAtmReady=false;
    if(!DatabaseReady())return 0;
    new Cache:r=mysql_query(gDB,"SELECT id,x,y,z,angle FROM map_atms ORDER BY id LIMIT 65");
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return 0;}
    new rows=cache_num_rows(),bool:ok=rows<=BANK_ATM_LIMIT;
    if(ok)for(new i;i<rows;i++)
    {
        new id,Float:x,Float:y,Float:z,Float:a;
        cache_get_value_name_int(i,"id",id);cache_get_value_name_float(i,"x",x);cache_get_value_name_float(i,"y",y);cache_get_value_name_float(i,"z",z);cache_get_value_name_float(i,"angle",a);
        if(!BankAtmCreate(i,id,x,y,z,a)){ok=false;break;}
    }
    cache_delete(r);
    if(!ok){for(new i;i<BANK_ATM_LIMIT;i++)BankAtmDestroy(i);return 0;}
    gBankAtmReady=true;
    return 1;
}
stock BankAtmNearest(playerid,Float:radius)
{
    if(!gBankAtmReady||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return -1;
    new best=-1;new Float:distance=radius,Float:d;
    for(new i;i<BANK_ATM_LIMIT;i++)
    {
        if(!gBankAtm[i][ATM_ID])continue;
        d=GetPlayerDistanceFromPoint(playerid,gBankAtm[i][ATM_X],gBankAtm[i][ATM_Y],gBankAtm[i][ATM_Z]);
        if(d<=distance){best=i;distance=d;}
    }
    return best;
}
stock bool:BankNear(playerid)
{
    return CharacterReady(playerid) && GetPlayerState(playerid) == PLAYER_STATE_ONFOOT &&
        GetPlayerVirtualWorld(playerid) == 0 && GetPlayerInterior(playerid) == 0 &&
        BankAtmNearest(playerid,3.0)>=0;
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
    SavanaCefBankClose(playerid);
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
    if (!BankNear(playerid) || gInvState[playerid] != INV_CLOSED || (SavanaCefMenuBusy(playerid,2))) return BankClose(playerid);
    gBankPhase[playerid] = BANK_MENU;
    return SavanaCefBankShow(playerid);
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
    // Wallet synchronization is silent; GTA money HUD and /para show cash.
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
    if (SavanaCefMenuBusy(playerid,2)) return InvNotice(playerid,"Once acik menuyu kapatin.");
    if (gVehicleMode[playerid]) return VehicleNotice(playerid,"Once arac menusunu kapatin.");
    if (gMarketBiz[playerid]) return MarketNotice(playerid,"Once marketi kapatin.");
    if (!BankNear(playerid))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Savana | En yakin ATM'ye yaklasin.");
        return 1;
    }
    if (gInvState[playerid] != INV_CLOSED)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Once envanteri kapatin.");
        return 1;
    }
    if (gBankPhase[playerid] == BANK_MENU) return BankClose(playerid);
    if (gBankPhase[playerid] != BANK_CLOSED) return 1;
    return BankLoad(playerid, true);
}
stock BankWrite(playerid, amount)
{
    if (gBankPhase[playerid] != BANK_MENU || !BankNear(playerid) || !gBankReady[playerid] || amount <= 0 || amount > BANK_MAX) return BankClose(playerid);
    new cash = gBankCash[playerid], bank = gBankBalance[playerid], bool:deposit = gBankDeposit[playerid];
    if ((deposit && (cash < amount || bank > BANK_MAX-amount)) ||
        (!deposit && (bank < amount || cash > BANK_MAX-amount)))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Yetersiz bakiye veya hesap limiti.");
        BankMenu(playerid);
        return SavanaCefNotice(playerid,"Yetersiz bakiye veya hesap limiti.");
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
    return BankClose(playerid);
}


