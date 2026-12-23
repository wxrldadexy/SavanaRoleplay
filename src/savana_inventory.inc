// v0.3 inventory: DB-authoritative, fixed catalogue and persistent per-character stacks.
#define INV_ITEMS (12)
#define INV_CAPACITY (10000)
enum E_INV_STATE { INV_CLOSED, INV_LOADING, INV_OPEN }
enum E_INV_ITEM { INV_WATER, INV_FOOD, INV_BANDAGE, INV_PHONE, INV_ID, INV_LICENSE, INV_DRIVER, INV_WEAPON, INV_AMMO, INV_LOCKPICK, INV_MEDBAG, INV_PEPPER }
new const gInvGrams[] = {500, 250, 100, 180, 20, 20, 20, 1500, 15, 150, 400, 120};
new E_INV_STATE:gInvState[MAX_PLAYERS];
new gInvQuantity[MAX_PLAYERS][INV_ITEMS];
new gInvToken[MAX_PLAYERS], gInvTimer[MAX_PLAYERS], gPepperTimer[MAX_PLAYERS];
new gInvStorageKind[MAX_PLAYERS],gInvStorageId[MAX_PLAYERS];
forward PepperRecover(playerid);
forward InvSeeded(playerid, generation, charid, token);
forward InvLoaded(playerid, generation, charid, token);
forward InvTimeout(playerid, generation, token);

// Default-deny: adding a catalogue item does not grant transfer permission.
stock bool:InvCanTransfer(item)
{
    return item == _:INV_WATER || item == _:INV_FOOD || item == _:INV_BANDAGE || item == _:INV_MEDBAG || item == _:INV_PEPPER;
}

stock InvStopTimer(playerid)
{
    if (gInvTimer[playerid]) KillTimer(gInvTimer[playerid]);
    gInvTimer[playerid] = 0;
}
stock InvClose(playerid)
{
    gInvState[playerid] = INV_CLOSED;
    gInvStorageKind[playerid]=0;gInvStorageId[playerid]=0;
    gInvToken[playerid]++;
    InvStopTimer(playerid);
    if (SavanaCefIsMode(playerid,1)) SavanaCefClose(playerid);
    return 1;
}
stock bool:InvCanOpen(playerid)
{
    return CharacterReady(playerid) && !MedicalBlocked(playerid) && !LawRestricted(playerid) && !ExamActive(playerid) && GetPlayerState(playerid) == PLAYER_STATE_ONFOOT;
}
stock bool:InvCanOpenPersonal(playerid)
{
    new PLAYER_STATE:playerState=GetPlayerState(playerid);
    return CharacterReady(playerid)&&!MedicalBlocked(playerid)&&!LawRestricted(playerid)&&!ExamActive(playerid)&&
        (playerState==PLAYER_STATE_ONFOOT||playerState==PLAYER_STATE_DRIVER||playerState==PLAYER_STATE_PASSENGER);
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
    if (!InvCanOpenPersonal(playerid) || (SavanaCefMenuBusy(playerid,1))) return InvClose(playerid);
    gInvState[playerid] = INV_OPEN;
    return SavanaCefShow(playerid);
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
    if (SavanaCefMenuBusy(playerid,1)) return InvNotice(playerid,"Once acik menuyu kapatin.");
    if (gItemAnimTimer[playerid]) return InvNotice(playerid,"Esya hareketi tamamlanana kadar bekleyin.");
    if (!InvCanOpenPersonal(playerid)) return 1;
    if (gInvState[playerid] == INV_OPEN) return InvClose(playerid);
    if (gInvState[playerid] != INV_CLOSED) return 1;
    gInvState[playerid] = INV_LOADING;
    gInvToken[playerid]++;
    InvWait(playerid);
    new query[520], id = gCharId[playerid];
    // Idempotent starter kit; zero-quantity rows are never deleted or replenished.
    mysql_format(gDB, query, sizeof query, "INSERT IGNORE INTO character_inventory(character_id,item_id,quantity) VALUES (%d,1,2),(%d,2,2),(%d,3,2),(%d,4,0),(%d,5,1),(%d,6,0),(%d,7,0),(%d,8,0),(%d,9,0),(%d,10,0),(%d,11,0),(%d,12,0)", id,id,id,id,id,id,id,id,id,id,id,id);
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
// Synchronous local DB changes for multi-row transactions. No game callbacks
// interleave these short statements; the MySQL plugin's sync connection is
// separate from its threaded queries. Re-read rows instead of trusting UI data.
stock bool:InvSQL(const query[], expected = -1)
{
    new Cache:result = mysql_query(gDB, query);
    new bool:ok = mysql_errno(gDB) == 0;
    if (expected >= 0) ok = ok && cache_affected_rows() == expected;
    if (result != MYSQL_INVALID_CACHE) cache_delete(result);
    return ok;
}
stock bool:InvReadRows(playerid, bool:lockRows)
{
    new query[160];
    mysql_format(gDB, query, sizeof query, "SELECT item_id,quantity FROM character_inventory WHERE character_id=%d ORDER BY item_id%s", gCharId[playerid], lockRows ? " FOR UPDATE" : "");
    new Cache:result = mysql_query(gDB, query);
    new values[INV_ITEMS], bool:ok = mysql_errno(gDB) == 0 && result != MYSQL_INVALID_CACHE && cache_num_rows() == INV_ITEMS;
    if (ok)
    {
        for (new i; i < INV_ITEMS; i++)
        {
            new item, qty;
            cache_get_value_name_int(i, "item_id", item);
            cache_get_value_name_int(i, "quantity", qty);
            if (item != i+1 || qty < 0 || qty > 100) { ok = false; break; }
            values[i] = qty;
        }
    }
    if (result != MYSQL_INVALID_CACHE) cache_delete(result);
    if (ok) for (new i; i < INV_ITEMS; i++) gInvQuantity[playerid][i] = values[i];
    return ok;
}
stock bool:InvSeedSync(playerid)
{
    new query[520], id = gCharId[playerid];
    mysql_format(gDB, query, sizeof query, "INSERT IGNORE INTO character_inventory(character_id,item_id,quantity) VALUES (%d,1,2),(%d,2,2),(%d,3,2),(%d,4,0),(%d,5,1),(%d,6,0),(%d,7,0),(%d,8,0),(%d,9,0),(%d,10,0),(%d,11,0),(%d,12,0)", id,id,id,id,id,id,id,id,id,id,id,id);
    return InvSQL(query);
}
stock bool:InvNearPlayer(playerid, target)
{
    if (target < 0 || target >= MAX_PLAYERS || target == playerid || !SessionReady(target) || !IsPlayerConnected(target) || IsPlayerNPC(target) || !InvCanOpen(target)) return false;
    if (GetPlayerVirtualWorld(playerid) != GetPlayerVirtualWorld(target) || GetPlayerInterior(playerid) != GetPlayerInterior(target)) return false;
    new Float:x,Float:y,Float:z;
    GetPlayerPos(target,x,y,z);
    return IsPlayerInRangeOfPoint(playerid, 3.0, x,y,z);
}
stock bool:InvAdjust(playerid, item, delta)
{
    new query[256], old = gInvQuantity[playerid][item];
    if (old+delta < 0 || old+delta > 100) return false;
    mysql_format(gDB, query, sizeof query, "UPDATE character_inventory SET quantity=%d WHERE character_id=%d AND item_id=%d AND quantity=%d", old+delta,gCharId[playerid],item+1,old);
    return InvSQL(query,1);
}
stock InvNotice(playerid, const message[])
{
    new custom[180];SavanaText(message,message,custom,sizeof custom);
    SendClientMessage(playerid, COLOR_INFO, "Savana | %s", custom);
    SavanaCefNotice(playerid, custom);
    return 1;
}
stock InvEmote(playerid,item)
{
    switch (E_INV_ITEM:item)
    {
        case INV_WATER: return RPChatSend(playerid,RP_ME,"su \xFE;i\xFE;esini a\xF0;z\xFD;na g\xF6;t\xFC;r\xFC;p birka\xE7; yudum i\xE7;er.",true);
        case INV_FOOD: return RPChatSend(playerid,RP_ME,"elindeki hamburgerden bir \xFD;s\xFD;r\xFD;k al\xFD;r.",true);
        case INV_BANDAGE: return RPChatSend(playerid,RP_ME,"bandaj\xFD; yaral\xFD; b\xF6;lgesine sarar.",true);
        case INV_MEDBAG: return RPChatSend(playerid,RP_ME,"tibbi cantasini acip yaraya mudahale eder.",true);
        case INV_PEPPER: return RPChatSend(playerid,RP_ME,"biber gazini cevresine sikar.",true);
        default: return 1;
    }
}
public PepperRecover(playerid)
{
    gPepperTimer[playerid]=0;
    if(IsPlayerConnected(playerid)&&!IsPlayerNPC(playerid))SetPlayerDrunkLevel(playerid,0);
    return 1;
}
stock PepperSprayApply(playerid)
{
    new Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
    for(new i,limit=PlayerSlotLimit();i<limit;i++)
    {
        if(i==playerid||!IsPlayerConnected(i)||IsPlayerNPC(i)||!CharacterReady(i))continue;
        if(GetPlayerVirtualWorld(i)!=GetPlayerVirtualWorld(playerid)||GetPlayerInterior(i)!=GetPlayerInterior(playerid))continue;
        if(!IsPlayerInRangeOfPoint(i,3.5,x,y,z))continue;
        if(gPepperTimer[i])KillTimer(gPepperTimer[i]);
        SetPlayerDrunkLevel(i,4000);
        gPepperTimer[i]=SetTimerEx("PepperRecover",10000,false,"i",i);
        SendClientMessage(i,COLOR_ERROR,"Savana | Biber gazi gozlerini yakti.");
    }
    return 1;
}
stock InvFinish(playerid, bool:ok, const message[], target = INVALID_PLAYER_ID)
{
    if (ok) ok = InvSQL("COMMIT");
    if (!ok) InvSQL("ROLLBACK");
    if (!InvReadRows(playerid,false)) { InvClose(playerid); return 1; }
    if (target != INVALID_PLAYER_ID && IsPlayerConnected(target) && CharacterReady(target))
    {
        if (gInvState[target] == INV_OPEN && InvReadRows(target,false)) SavanaCefSnapshot(target);
        if (ok) SendClientMessage(target,COLOR_INFO,"Savana | Yakindaki oyuncudan esya aldiniz.");
    }
    InvShow(playerid);
    return InvNotice(playerid, ok ? message : "Islem gerceklesmedi. Miktar, mesafe veya kapasiteyi kontrol edin.");
}
// Active actions: 1 use, 3 give. Legacy ground actions are rejected before SQL.
stock InvAction(playerid, action, item, amount, target)
{
    if (gInvState[playerid] != INV_OPEN || !InvCanOpenPersonal(playerid)) return InvClose(playerid);
    if(GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT && !(action==1&&item==_:INV_PHONE))return 1;
    if (gItemAnimTimer[playerid]) return InvNotice(playerid,"Esya hareketi tamamlanana kadar bekleyin.");
    if (action != 1 && action != 3) return InvNotice(playerid,"Yere esya birakma ve alma devre disi.");
    if (amount < 1 || amount > 100) return InvNotice(playerid,"Gecersiz islem.");
    if (item < 0 || item >= INV_ITEMS) return InvNotice(playerid,"Gecersiz esya.");
    if(action==1&&item==_:INV_LOCKPICK)return LockpickBegin(playerid);
    if(item==_:INV_WEAPON||item==_:INV_AMMO)return InvNotice(playerid,"Silahlar GTA silah sisteminden kullanilir.");
    if(action==1&&(item==_:INV_LICENSE||item==_:INV_DRIVER))return InvNotice(playerid,"Belgeyi yakindaki oyuncuya goster.");
    if (action == 1 && (item == _:INV_PHONE || item == _:INV_ID))
    {
        if (gInvQuantity[playerid][item] <= 0) return InvNotice(playerid,"Esya yok.");
        if (item == _:INV_ID)
            return InvNotice(playerid,"Kimligini gormek yerine yakindaki oyuncuya goster.");
        return PhoneOpen(playerid);
    }
    if(action==3&&ArmoryCanMove(item))return ArmoryGive(playerid,target,item,amount);
    if (action == 3 && !InvCanTransfer(item)) return InvNotice(playerid,"Bu onemli esya devredilemez.");
    if (action == 1 && !InvCanTransfer(item)) return InvNotice(playerid,"Bu esya kullanilamaz.");
    if (action == 1 && CallMode(playerid)==3) return InvNotice(playerid,"Once telefon gorusmesini bitir.");
    if(action==1)WeaponHolster(playerid);
    if (action == 1 && (item == _:INV_WATER || item == _:INV_FOOD))
    {
        if (amount != 1) return InvNotice(playerid,"Yiyecek ve icecek birer adet kullanilir.");
        if (!NeedsActive(playerid)) return InvNotice(playerid,"Ihtiyac verisi henuz hazir degil.");
        if (!NeedsCanConsume(playerid,item == _:INV_WATER)) return InvNotice(playerid,"Ihtiyacin zaten dolu.");
    }
    if (action == 1 && item == _:INV_BANDAGE)
    {
        new Float:health; GetPlayerHealth(playerid,health);
        if (amount != 1 || health <= 0.0 || health >= 100.0) return InvNotice(playerid,"Bandaj birer adet ve yaraliyken kullanilir.");
    }
    if (action == 1 && item == _:INV_MEDBAG)
    {
        new Float:health; GetPlayerHealth(playerid,health);
        if (amount != 1 || health <= 0.0 || health >= 100.0) return InvNotice(playerid,"Tibbi canta birer adet ve yaraliyken kullanilir.");
    }
    if (action == 1 && item == _:INV_PEPPER && amount != 1) return InvNotice(playerid,"Biber gazi birer adet kullanilir.");
    if (action == 3)
    {
        if (!InvNearPlayer(playerid,target))
        {
            printf("[SAVANA][INV] give player=%d target=%d rejected=near",playerid,target);
            return InvNotice(playerid,"Oyuncu 3 metre icinde degil veya uygun durumda degil.");
        }
        if (gInvState[target] != INV_CLOSED && gInvState[target] != INV_OPEN)
            return InvNotice(playerid,"Alicinin envanter islemi devam ediyor.");
    }
    if (!InvSQL("START TRANSACTION")) return InvNotice(playerid,"Veritabani mesgul.");
    // Lock both inventories in deterministic character order for transfers.
    new bool:ok = true;
    if (action == 3)
    {
        ok = InvSeedSync(target);
        if (ok && gCharId[playerid] < gCharId[target]) ok = InvReadRows(playerid,true) && InvReadRows(target,true);
        else if (ok) ok = InvReadRows(target,true) && InvReadRows(playerid,true);
    }
    else ok = InvReadRows(playerid,true);
    if (!ok) return InvFinish(playerid,false,"",action == 3 ? target : INVALID_PLAYER_ID);
    if (gInvQuantity[playerid][item] < amount) return InvFinish(playerid,false,"",action == 3 ? target : INVALID_PLAYER_ID);
    if (action == 3 && (InvWeight(target)+gInvGrams[item]*amount > INV_CAPACITY || gInvQuantity[target][item]+amount > 100)) return InvFinish(playerid,false,"",target);
    ok = InvAdjust(playerid,item,-amount);
    if (ok && action == 3) ok = InvAdjust(target,item,amount);
    if (action == 1)
    {
        // Food/water and inventory debit share the same atomic SQL transaction.
        new hunger, thirst;
        new bool:needItem = item == _:INV_WATER || item == _:INV_FOOD;
        if (ok && needItem) ok = NeedsStageConsume(playerid,item == _:INV_WATER,hunger,thirst);
        // Effects are only granted after confirmed commit.
        if (!ok || !InvSQL("COMMIT")) return InvFinish(playerid,false,"");
        InvEmote(playerid,item);
        if (needItem) NeedsCommitConsume(playerid,hunger,thirst);
        if (item == _:INV_BANDAGE)
        {
            new Float:health; GetPlayerHealth(playerid,health);
            SetPlayerHealth(playerid,health+20.0 > 100.0 ? 100.0 : health+20.0);
        }
        if (item == _:INV_MEDBAG)
        {
            new Float:health; GetPlayerHealth(playerid,health);
            SetPlayerHealth(playerid,health+35.0 > 100.0 ? 100.0 : health+35.0);
        }
        if (item == _:INV_PEPPER) PepperSprayApply(playerid);
        // The locked rows were read before the debit. Reopening always reloads from SQL.
        gInvQuantity[playerid][item] -= amount;
        InvClose(playerid);
        ItemAnimPlay(playerid,item);
        HudSnapshot(playerid);
        return InvNotice(playerid,"Esya kullanildi.");
    }
    printf("[SAVANA][INV] give player=%d target=%d item=%d amount=%d staged=%d",playerid,target,item,amount,_:ok);
    return InvFinish(playerid,ok,"Esya oyuncuya verildi.",target);
}


stock InvStorageResult(playerid,bool:ok,const message[])
{
    if(!ok)InvSQL("ROLLBACK");
    if(!InvReadRows(playerid,false))return InvClose(playerid);
    SavanaCefSnapshot(playerid);
    return InvNotice(playerid,message);
}

