// Market payments, inventory, stock and business cash share one synchronous DB transaction.
#define MARKET_COUNT (2)
#define MARKET_ITEMS (3)
#define MARKET_WORLD (2000)
#define MARKET_INTERIOR (17)
new const Float:gMarketPos[MARKET_COUNT][3] = {{1492.5,-1769.0,18.3},{1928.5,-1776.0,13.4}};
new const gMarketNames[MARKET_COUNT][] = {"Pershing Market","Idlewood Market"};
new gMarketInside[MAX_PLAYERS], gMarketRevision[MAX_PLAYERS];

stock MarketSetup()
{
    for (new i; i < MARKET_COUNT; i++)
    {
        Create3DTextLabel(gMarketNames[i],0xD2B578FF,gMarketPos[i][0],gMarketPos[i][1],gMarketPos[i][2]+0.5,20.0,0);
        Create3DTextLabel("/market | /gir | /isletme",0xE5DCCAFF,gMarketPos[i][0],gMarketPos[i][1],gMarketPos[i][2]+0.2,15.0,0);
        Create3DTextLabel("/market | /cik",0xD2B578FF,-25.7220,-187.8216,1004.2,15.0,MARKET_WORLD+i+1);
    }
    return 1;
}
stock MarketNear(playerid)
{
    if (!InvCanOpen(playerid)) return 0;
    new inside = gMarketInside[playerid];
    if (inside >= 1 && inside <= MARKET_COUNT && GetPlayerInterior(playerid) == MARKET_INTERIOR && GetPlayerVirtualWorld(playerid) == MARKET_WORLD+inside)
        return inside;
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return 0;
    for (new i; i < MARKET_COUNT; i++)
        if (IsPlayerInRangeOfPoint(playerid,4.0,gMarketPos[i][0],gMarketPos[i][1],gMarketPos[i][2])) return i+1;
    return 0;
}
stock bool:MarketValid(playerid)
{
    return gMarketBiz[playerid] != 0 && MarketNear(playerid) == gMarketBiz[playerid] && gBankReady[playerid] && gBankPhase[playerid] == BANK_CLOSED && gInvState[playerid] == INV_CLOSED;
}
stock MarketClose(playerid)
{
    gMarketBiz[playerid] = 0;
    gMarketRevision[playerid]++;
    return SavanaCefMarketClose(playerid);
}
stock MarketReset(playerid)
{
    MarketClose(playerid);
    gMarketInside[playerid] = 0;
    return 1;
}
stock bool:MarketStock(biz, prices[], quantities[], bool:lockRows)
{
    new query[192];
    mysql_format(gDB,query,sizeof query,"SELECT item_id,price,quantity FROM business_stock WHERE business_id=%d ORDER BY item_id%s",biz,lockRows ? " FOR UPDATE" : "");
    new Cache:result = mysql_query(gDB,query);
    new bool:ok = result != MYSQL_INVALID_CACHE && mysql_errno(gDB) == 0 && cache_num_rows() == MARKET_ITEMS;
    if (ok) for (new i; i < MARKET_ITEMS; i++)
    {
        new item;
        cache_get_value_name_int(i,"item_id",item);
        cache_get_value_name_int(i,"price",prices[i]);
        cache_get_value_name_int(i,"quantity",quantities[i]);
        if (item != i+1 || prices[i] < 1 || prices[i] > 10000 || quantities[i] < 0 || quantities[i] > 1000) ok = false;
    }
    if (result != MYSQL_INVALID_CACHE) cache_delete(result);
    return ok;
}
stock bool:MarketBusiness(biz, &owner, &cash, &price, bool:lockRows)
{
    new query[192];
    mysql_format(gDB,query,sizeof query,"SELECT COALESCE(owner_character_id,0) AS owner,cash,sale_price FROM businesses WHERE id=%d%s",biz,lockRows ? " FOR UPDATE" : "");
    new Cache:result = mysql_query(gDB,query);
    new bool:ok = result != MYSQL_INVALID_CACHE && mysql_errno(gDB) == 0 && cache_num_rows() == 1;
    if (ok)
    {
        cache_get_value_name_int(0,"owner",owner);
        cache_get_value_name_int(0,"cash",cash);
        cache_get_value_name_int(0,"sale_price",price);
    }
    if (result != MYSQL_INVALID_CACHE) cache_delete(result);
    return ok;
}
stock MarketSnapshot(playerid)
{
    if (!MarketValid(playerid)) return MarketClose(playerid);
    new biz = gMarketBiz[playerid], prices[MARKET_ITEMS], quantities[MARKET_ITEMS], data[256];
    if (!MarketStock(biz,prices,quantities,false)) return MarketClose(playerid);
    gMarketRevision[playerid]++;
    format(data,sizeof data,"{\"name\":\"%s\",\"cash\":%d,\"bank\":%d,\"p\":[%d,%d,%d],\"q\":[%d,%d,%d],\"revision\":%d}",
        gMarketNames[biz-1],gBankCash[playerid],gBankBalance[playerid],prices[0],prices[1],prices[2],quantities[0],quantities[1],quantities[2],gMarketRevision[playerid]);
    return SavanaCefMarketSend(playerid,data);
}
stock bool:MarketWallet(playerid,&cash,&bank)
{
    new query[128];
    mysql_format(gDB,query,sizeof query,"SELECT cash,bank FROM character_wallets WHERE character_id=%d FOR UPDATE",gCharId[playerid]);
    new Cache:result = mysql_query(gDB,query);
    new bool:ok = result != MYSQL_INVALID_CACHE && mysql_errno(gDB) == 0 && cache_num_rows() == 1;
    if (ok)
    {
        cache_get_value_name_int(0,"cash",cash);
        cache_get_value_name_int(0,"bank",bank);
        ok = cash >= 0 && cash <= BANK_MAX && bank >= 0 && bank <= BANK_MAX;
    }
    if (result != MYSQL_INVALID_CACHE) cache_delete(result);
    return ok;
}
stock bool:MarketWriteWallet(playerid,cash,bank)
{
    new query[160];
    mysql_format(gDB,query,sizeof query,"UPDATE character_wallets SET cash=%d,bank=%d WHERE character_id=%d",cash,bank,gCharId[playerid]);
    return InvSQL(query,1);
}
stock MarketWalletHUD(playerid,cash,bank)
{
    gBankCash[playerid] = cash;
    gBankBalance[playerid] = bank;
    BankHUD(playerid);
}
stock MarketNotice(playerid,const message[])
{
    SendClientMessage(playerid,COLOR_INFO,"Savana | %s",message);
    SavanaCefNotice(playerid,message);
    return 1;
}
stock MarketAbort(playerid,const message[])
{
    InvSQL("ROLLBACK");
    if (gMarketBiz[playerid]) MarketSnapshot(playerid);
    return MarketNotice(playerid,message);
}
stock MarketBuy(playerid,payment,water,food,bandage,revision)
{
    if (!MarketValid(playerid)) return MarketClose(playerid);
    if (revision != gMarketRevision[playerid]) return 1;
    gMarketRevision[playerid]++;
    new amounts[MARKET_ITEMS]; amounts[0]=water; amounts[1]=food; amounts[2]=bandage;
    if (payment < 0 || payment > 1 || water < 0 || water > 100 || food < 0 || food > 100 || bandage < 0 || bandage > 100 || water+food+bandage < 1 || water+food+bandage > 100)
    {
        MarketSnapshot(playerid);
        return MarketNotice(playerid,"Gecersiz sepet.");
    }
    if (!InvSQL("START TRANSACTION")) { MarketSnapshot(playerid); return MarketNotice(playerid,"Veritabani mesgul."); }
    new biz = gMarketBiz[playerid], prices[MARKET_ITEMS], quantities[MARKET_ITEMS], owner, businessCash, salePrice, cash, bank, total, weight;
    if (!MarketBusiness(biz,owner,businessCash,salePrice,true) || !MarketStock(biz,prices,quantities,true) || !MarketWallet(playerid,cash,bank) || !InvSeedSync(playerid) || !InvReadRows(playerid,true))
        return MarketAbort(playerid,"Veriler okunamadi.");
    weight = InvWeight(playerid);
    for (new i; i < MARKET_ITEMS; i++)
    {
        if (amounts[i] > quantities[i] || gInvQuantity[playerid][i]+amounts[i] > 100) return MarketAbort(playerid,"Stok veya esya limiti yetersiz.");
        total += prices[i]*amounts[i];
        weight += gInvGrams[i]*amounts[i];
    }
    if (weight > INV_CAPACITY || (payment == 0 ? cash : bank) < total || businessCash > BANK_MAX-total)
        return MarketAbort(playerid,"Bakiye, envanter veya kasa kapasitesi yetersiz.");
    if (payment == 0) cash -= total; else bank -= total;
    if (!MarketWriteWallet(playerid,cash,bank)) return MarketAbort(playerid,"Odeme basarisiz.");
    new query[256];
    for (new i; i < MARKET_ITEMS; i++)
    {
        if (!amounts[i]) continue;
        mysql_format(gDB,query,sizeof query,"UPDATE business_stock SET quantity=quantity-%d WHERE business_id=%d AND item_id=%d AND quantity>=%d",amounts[i],biz,i+1,amounts[i]);
        if (!InvSQL(query,1) || !InvAdjust(playerid,i,amounts[i])) return MarketAbort(playerid,"Stok veya envanter guncellenemedi.");
    }
    mysql_format(gDB,query,sizeof query,"UPDATE businesses SET cash=cash+%d WHERE id=%d AND cash<=%d",total,biz,BANK_MAX-total);
    if (!InvSQL(query,1) || !InvSQL("COMMIT")) return MarketAbort(playerid,"Islem tamamlanamadi.");
    MarketWalletHUD(playerid,cash,bank);
    RPChatSend(playerid,RP_ME,"alışverişini tamamlayıp aldıklarını yanına alır.",true);
    if (gMarketBiz[playerid]) MarketSnapshot(playerid);
    return MarketNotice(playerid,"Alisveris tamamlandi.");
}
stock MarketOwnerAction(playerid,biz,action)
{
    new owner, businessCash, price, cash, bank, query[256];
    if (!InvSQL("START TRANSACTION")) return MarketNotice(playerid,"Veritabani mesgul.");
    if (!MarketBusiness(biz,owner,businessCash,price,true) || !MarketWallet(playerid,cash,bank)) return MarketAbort(playerid,"Veriler okunamadi.");
    if (action == 1)
    {
        if (owner || bank < price) return MarketAbort(playerid,"Isletme satilik degil veya banka bakiyesi yetersiz.");
        bank -= price;
        mysql_format(gDB,query,sizeof query,"UPDATE businesses SET owner_character_id=%d WHERE id=%d AND owner_character_id IS NULL",gCharId[playerid],biz);
        if (!InvSQL(query,1) || !MarketWriteWallet(playerid,cash,bank)) return MarketAbort(playerid,"Satin alma basarisiz.");
    }
    else
    {
        if (owner != gCharId[playerid]) return MarketAbort(playerid,"Bu isletmenin sahibi degilsiniz.");
        if (action == 2)
        {
            if (businessCash <= 0 || bank > BANK_MAX-businessCash) return MarketAbort(playerid,"Kasa bos veya banka limiti yetersiz.");
            bank += businessCash;
            mysql_format(gDB,query,sizeof query,"UPDATE businesses SET cash=0 WHERE id=%d AND owner_character_id=%d",biz,owner);
            if (!InvSQL(query,1) || !MarketWriteWallet(playerid,cash,bank)) return MarketAbort(playerid,"Kasa islemi basarisiz.");
        }
        else
        {
            new prices[MARKET_ITEMS], quantities[MARKET_ITEMS];
            if (businessCash < 90 || !MarketStock(biz,prices,quantities,true)) return MarketAbort(playerid,"Stok icin kasada $90 olmali.");
            for (new i; i < MARKET_ITEMS; i++) if (quantities[i] > 990) return MarketAbort(playerid,"Stok kapasitesi dolu.");
            mysql_format(gDB,query,sizeof query,"UPDATE business_stock SET quantity=quantity+10 WHERE business_id=%d",biz);
            if (!InvSQL(query,MARKET_ITEMS)) return MarketAbort(playerid,"Stok yenilenemedi.");
            mysql_format(gDB,query,sizeof query,"UPDATE businesses SET cash=cash-90 WHERE id=%d AND owner_character_id=%d AND cash>=90",biz,owner);
            if (!InvSQL(query,1)) return MarketAbort(playerid,"Kasa islemi basarisiz.");
        }
    }
    if (!InvSQL("COMMIT")) return MarketAbort(playerid,"Islem tamamlanamadi.");
    MarketWalletHUD(playerid,cash,bank);
    return MarketNotice(playerid,"Isletme islemi tamamlandi.");
}
stock MarketCommand(playerid,const cmdtext[])
{
    new action;
    if (!strcmp(cmdtext,"/market",true)) action=1;
    else if (!strcmp(cmdtext,"/gir",true)) action=2;
    else if (!strcmp(cmdtext,"/cik",true)) action=3;
    else if (!strcmp(cmdtext,"/isletme",true)) action=4;
    else if (!strcmp(cmdtext,"/isletmeal",true)) action=5;
    else if (!strcmp(cmdtext,"/isletmekasa",true)) action=6;
    else if (!strcmp(cmdtext,"/isletmestok",true)) action=7;
    else return 0;
    if (!CharacterReady(playerid)) return 1;
    if (gMarketBiz[playerid])
    {
        if (action == 1) return MarketClose(playerid);
        return MarketNotice(playerid,"Once marketi kapatin.");
    }
    if (gInvState[playerid] != INV_CLOSED || gBankPhase[playerid] != BANK_CLOSED || gItemAnimTimer[playerid]) return MarketNotice(playerid,"Once mevcut islemi tamamlayin.");
    new biz = MarketNear(playerid);
    if (!biz) return MarketNotice(playerid,"Market noktasina yaklasin (Pershing Square veya Idlewood).");
    if (action == 2 && !gMarketInside[playerid])
    {
        gMarketInside[playerid] = biz;
        SetPlayerVirtualWorld(playerid,MARKET_WORLD+biz);
        SetPlayerInterior(playerid,MARKET_INTERIOR);
        SetPlayerPos(playerid,-25.7220,-187.8216,1003.5469);
        SetCameraBehindPlayer(playerid);
        return 1;
    }
    if (action == 3 && gMarketInside[playerid])
    {
        gMarketInside[playerid] = 0;
        SetPlayerVirtualWorld(playerid,0);
        SetPlayerInterior(playerid,0);
        SetPlayerPos(playerid,gMarketPos[biz-1][0],gMarketPos[biz-1][1],gMarketPos[biz-1][2]);
        SetCameraBehindPlayer(playerid);
        return 1;
    }
    if (action == 2 || action == 3) return MarketNotice(playerid,"Bu komut burada kullanilamaz.");
    if (action == 4)
    {
        new owner, cash, price, prices[MARKET_ITEMS], quantities[MARKET_ITEMS];
        if (!MarketBusiness(biz,owner,cash,price,false) || !MarketStock(biz,prices,quantities,false)) return MarketNotice(playerid,"Isletme verisi okunamadi.");
        SendClientMessage(playerid,COLOR_INFO,"Savana | %s | Fiyat: $%d | Sahip: %s",gMarketNames[biz-1],price,owner ? (owner == gCharId[playerid] ? "Siz" : "Dolu") : "Satilik");
        if (owner == gCharId[playerid]) SendClientMessage(playerid,COLOR_INFO,"Kasa: $%d | Su: %d, Hamburger: %d, Bandaj: %d | /isletmekasa /isletmestok",cash,quantities[0],quantities[1],quantities[2]);
        return 1;
    }
    if (!gBankReady[playerid]) return MarketNotice(playerid,"Cuzdan yukleniyor. /para ile yeniden deneyin.");
    if (action >= 5) return MarketOwnerAction(playerid,biz,action-4);
    gMarketBiz[playerid] = biz;
    return SavanaCefMarketShow(playerid);
}
