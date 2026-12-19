// v0.3 inventory: DB-authoritative, fixed catalogue and persistent per-character stacks.
#define INV_ITEMS (5)
#define INV_CAPACITY (10000)
#define INV_GROUND_COOLDOWN (2000)
#define INV_GROUND_CLUSTER_LIMIT (12)
enum E_INV_STATE { INV_CLOSED, INV_LOADING, INV_OPEN, INV_WRITING }
enum E_INV_ITEM { INV_WATER, INV_FOOD, INV_BANDAGE, INV_PHONE, INV_ID }
new const gInvGrams[] = {500, 250, 100, 180, 20};
new E_INV_STATE:gInvState[MAX_PLAYERS];
new gInvQuantity[MAX_PLAYERS][INV_ITEMS];
new gInvToken[MAX_PLAYERS], gInvTimer[MAX_PLAYERS];
new gInvGroundAt[MAX_PLAYERS], gInvGroundGeneration[MAX_PLAYERS];
new bool:gInvGroundAttempt[MAX_PLAYERS];
forward InvSeeded(playerid, generation, charid, token);
forward InvLoaded(playerid, generation, charid, token);
forward InvTimeout(playerid, generation, token);

// Default-deny: adding a catalogue item does not grant drop/transfer permission.
stock bool:InvCanDrop(item)
{
    return item == _:INV_WATER || item == _:INV_FOOD || item == _:INV_BANDAGE;
}

stock InvStopTimer(playerid)
{
    if (gInvTimer[playerid]) KillTimer(gInvTimer[playerid]);
    gInvTimer[playerid] = 0;
}
stock InvClose(playerid)
{
    gInvState[playerid] = INV_CLOSED;
    gInvToken[playerid]++;
    InvStopTimer(playerid);
    SavanaCefClose(playerid);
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
    if (gItemAnimTimer[playerid]) return InvNotice(playerid,"Esya hareketi tamamlanana kadar bekleyin.");
    if (!InvCanOpen(playerid))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Envanteri sadece karakterinizle yaya iken acabilirsiniz.");
        return 1;
    }
    if (gInvState[playerid] == INV_OPEN) return InvClose(playerid);
    if (gInvState[playerid] != INV_CLOSED) return 1;
    gInvState[playerid] = INV_LOADING;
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
    new query[256], id = gCharId[playerid];
    mysql_format(gDB, query, sizeof query, "INSERT IGNORE INTO character_inventory(character_id,item_id,quantity) VALUES (%d,1,2),(%d,2,2),(%d,3,2),(%d,4,1),(%d,5,1)", id,id,id,id,id);
    return InvSQL(query);
}
stock bool:InvNearPlayer(playerid, target)
{
    if (target < 0 || target >= MAX_PLAYERS || target == playerid || !IsPlayerConnected(target) || IsPlayerNPC(target) || !InvCanOpen(target)) return false;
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
    SendClientMessage(playerid, COLOR_INFO, "Savana | %s", message);
    SavanaCefNotice(playerid, message);
    return 1;
}
stock bool:InvGroundAllowed(playerid)
{
    new now = GetTickCount();
    if (gInvGroundAttempt[playerid] && gInvGroundGeneration[playerid] == gGeneration[playerid] && now-gInvGroundAt[playerid] < INV_GROUND_COOLDOWN) return false;
    gInvGroundAttempt[playerid] = true;
    gInvGroundGeneration[playerid] = gGeneration[playerid];
    gInvGroundAt[playerid] = now;
    return true;
}
stock bool:InvGroundSpace(world,interior,Float:x,Float:y,Float:z)
{
    new query[480];
    mysql_format(gDB,query,sizeof query,"SELECT id FROM ground_inventory WHERE world_id=%d AND interior_id=%d AND quantity>0 AND x BETWEEN %.5f AND %.5f AND y BETWEEN %.5f AND %.5f AND POW(x-(%.5f),2)+POW(y-(%.5f),2)+POW(z-(%.5f),2)<=9 LIMIT %d",world,interior,x-3.0,x+3.0,y-3.0,y+3.0,x,y,z,INV_GROUND_CLUSTER_LIMIT);
    new Cache:rows = mysql_query(gDB,query);
    new bool:ok = mysql_errno(gDB) == 0 && rows != MYSQL_INVALID_CACHE && cache_num_rows() < INV_GROUND_CLUSTER_LIMIT;
    if (rows != MYSQL_INVALID_CACHE) cache_delete(rows);
    return ok;
}
stock InvEmote(playerid,action,item,amount)
{
    new line[101], itemName[24];
    if (action == 1)
    {
        switch (E_INV_ITEM:item)
        {
            case INV_WATER: return RPChatSend(playerid,RP_ME,"su sisesini agzina goturup birkac yudum icer.",true);
            case INV_FOOD: return RPChatSend(playerid,RP_ME,"elindeki hamburgerden bir isirik alir.",true);
            case INV_BANDAGE: return RPChatSend(playerid,RP_ME,"bandaji yarali bolgesine sarar.",true);
            default: return 1;
        }
    }
    if (action != 2 && action != 4) return 1;
    switch (E_INV_ITEM:item)
    {
        case INV_WATER: format(itemName,sizeof itemName,"su sisesini");
        case INV_FOOD: format(itemName,sizeof itemName,"hamburgeri");
        case INV_BANDAGE: format(itemName,sizeof itemName,"bandaji");
        default: return 1;
    }
    if (amount == 1)
    {
        if (action == 2) format(line,sizeof line,"hafifce egilip elindeki %s yere birakir.",itemName);
        else format(line,sizeof line,"egilerek yerdeki %s eline alir.",itemName);
    }
    else
    {
        if (action == 2) format(line,sizeof line,"hafifce egilip elindeki %d adet %s yere birakir.",amount,itemName);
        else format(line,sizeof line,"egilerek yerdeki %d adet %s alir.",amount,itemName);
    }
    return RPChatSend(playerid,RP_ME,line,true);
}
stock InvFinish(playerid, bool:ok, const message[], target = INVALID_PLAYER_ID, groundChange = 0, animAction = 0, animItem = -1, animAmount = 1)
{
    if (!InvSQL(ok ? "COMMIT" : "ROLLBACK")) ok = false;
    if (!ok) InvSQL("ROLLBACK");
    if (ok && groundChange != 0) GroundChanged(playerid,groundChange);
    if (ok && animAction != 0) InvEmote(playerid,animAction,animItem,animAmount);
    if (!InvReadRows(playerid,false)) { InvClose(playerid); return 1; }
    if (target != INVALID_PLAYER_ID && IsPlayerConnected(target) && CharacterReady(target))
    {
        if (InvReadRows(target,false) && gInvState[target] == INV_OPEN) SavanaCefSnapshot(target);
        if (ok) SendClientMessage(target,COLOR_INFO,"Savana | Yakindaki oyuncudan esya aldiniz.");
    }
    if (ok && animAction != 0)
    {
        InvClose(playerid);
        ItemAnimPlay(playerid,animAction,animItem);
        return InvNotice(playerid,message);
    }
    InvShow(playerid);
    return InvNotice(playerid, ok ? message : "Islem gerceklesmedi. Miktar, mesafe veya kapasiteyi kontrol edin.");
}
// action: 1 use, 2 drop, 3 give, 4 pickup. item is a catalog index except
// pickup, which takes the persistent ground row ID. All positions are server-read.
stock InvAction(playerid, action, item, amount, target)
{
    if (gInvState[playerid] != INV_OPEN || !InvCanOpen(playerid)) return InvClose(playerid);
    if (gItemAnimTimer[playerid]) return InvNotice(playerid,"Esya hareketi tamamlanana kadar bekleyin.");
    if (amount < 1 || amount > 100 || action < 1 || action > 4) return InvNotice(playerid,"Gecersiz islem.");
    if (action != 4 && (item < 0 || item >= INV_ITEMS)) return InvNotice(playerid,"Gecersiz esya.");
    if (action == 1 && (item == _:INV_PHONE || item == _:INV_ID))
    {
        if (gInvQuantity[playerid][item] <= 0) return InvNotice(playerid,"Esya yok.");
        if (item == _:INV_ID)
        {
            new name[25]; CharDisplayName(gCharName[playerid],name,sizeof name);
            return InvNotice(playerid,name);
        }
        return InvNotice(playerid,"Telefon sistemi henuz etkin degil.");
    }
    if ((action == 2 || action == 3) && !InvCanDrop(item)) return InvNotice(playerid,"Bu onemli esya yere birakilamaz veya devredilemez.");
    if (action == 1 && !InvCanDrop(item)) return InvNotice(playerid,"Bu esya kullanilamaz.");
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
    if (action == 3 && (!InvNearPlayer(playerid,target) || (gInvState[target] != INV_CLOSED && gInvState[target] != INV_OPEN))) return InvNotice(playerid,"Oyuncu yakinda degil veya islemde.");
    if ((action == 2 || action == 4) && !InvGroundAllowed(playerid)) return InvNotice(playerid,"Yerdeki esya islemleri arasinda biraz bekleyin.");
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
    new query[512], Float:x,Float:y,Float:z, world = GetPlayerVirtualWorld(playerid), interior = GetPlayerInterior(playerid);
    GetPlayerPos(playerid,x,y,z);
    if (action == 4)
    {
        new ground = item, qty, catalog;
        mysql_format(gDB,query,sizeof query,"SELECT item_id,quantity FROM ground_inventory WHERE id=%d AND world_id=%d AND interior_id=%d AND POW(x-(%.5f),2)+POW(y-(%.5f),2)+POW(z-(%.5f),2)<=9 FOR UPDATE",ground,world,interior,x,y,z);
        new Cache:row = mysql_query(gDB,query);
        ok = mysql_errno(gDB) == 0 && row != MYSQL_INVALID_CACHE && cache_num_rows() == 1;
        if (ok) { cache_get_value_name_int(0,"item_id",catalog); cache_get_value_name_int(0,"quantity",qty); }
        if (row != MYSQL_INVALID_CACHE) cache_delete(row);
        item = catalog-1;
        if (!ok || !InvCanDrop(item) || qty < amount || InvWeight(playerid)+gInvGrams[item]*amount > INV_CAPACITY) return InvFinish(playerid,false,"");
        ok = InvAdjust(playerid,item,amount);
        if (ok)
        {
            if (qty == amount) mysql_format(gDB,query,sizeof query,"DELETE FROM ground_inventory WHERE id=%d AND quantity=%d",ground,qty);
            else mysql_format(gDB,query,sizeof query,"UPDATE ground_inventory SET quantity=%d WHERE id=%d AND quantity=%d",qty-amount,ground,qty);
            ok = InvSQL(query,1);
        }
        return InvFinish(playerid,ok,"Esya yerden alindi.",INVALID_PLAYER_ID,qty == amount ? ground : -1,4,item,amount);
    }
    if (gInvQuantity[playerid][item] < amount) return InvFinish(playerid,false,"",action == 3 ? target : INVALID_PLAYER_ID);
    if (action == 3 && (InvWeight(target)+gInvGrams[item]*amount > INV_CAPACITY || gInvQuantity[target][item]+amount > 100)) return InvFinish(playerid,false,"",target);
    if (action == 2 && !InvGroundSpace(world,interior,x,y,z))
    {
        InvSQL("ROLLBACK");
        return InvNotice(playerid,"Bu noktada esya siniri dolu veya alan kullanilamiyor.");
    }
    ok = InvAdjust(playerid,item,-amount);
    if (ok && action == 2)
    {
        mysql_format(gDB,query,sizeof query,"INSERT INTO ground_inventory(item_id,quantity,world_id,interior_id,x,y,z) VALUES (%d,%d,%d,%d,%.5f,%.5f,%.5f)",item+1,amount,world,interior,x,y,z);
        ok = InvSQL(query,1);
    }
    if (ok && action == 3) ok = InvAdjust(target,item,amount);
    if (action == 1)
    {
        // Food/water and inventory debit share the same atomic SQL transaction.
        new hunger, thirst;
        new bool:needItem = item == _:INV_WATER || item == _:INV_FOOD;
        if (ok && needItem) ok = NeedsStageConsume(playerid,item == _:INV_WATER,hunger,thirst);
        // Effects are only granted after confirmed commit.
        if (!ok || !InvSQL("COMMIT")) return InvFinish(playerid,false,"");
        InvEmote(playerid,1,item,amount);
        if (needItem) NeedsCommitConsume(playerid,hunger,thirst);
        if (item == _:INV_BANDAGE)
        {
            new Float:health; GetPlayerHealth(playerid,health);
            SetPlayerHealth(playerid,health+20.0 > 100.0 ? 100.0 : health+20.0);
        }
        if (!InvReadRows(playerid,false)) return InvClose(playerid);
        InvClose(playerid);
        ItemAnimPlay(playerid,1,item);
        HudSnapshot(playerid);
        return InvNotice(playerid,"Esya kullanildi.");
    }
    return InvFinish(playerid,ok,action == 2 ? "Esya yere birakildi." : "Esya oyuncuya verildi.",action == 3 ? target : INVALID_PLAYER_ID,action == 2 ? -1 : 0,action == 2 ? 2 : 0,item,amount);
}
