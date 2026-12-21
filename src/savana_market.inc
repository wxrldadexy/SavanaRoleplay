// Market payments, inventory, stock and business cash share one synchronous DB transaction.
#define MARKET_COUNT (14)
#define MARKET_ITEMS (3)
#define MARKET_WORLD (2000)
#define MARKET_INTERIOR (17)
// Door coordinates: CIT Tools GTA SA interior listing; +1 Z for player center.
new Float:gMarketPos[MARKET_COUNT][3] = {
    {1492.50,-1769.00,18.30},
    {1833.54,-1843.38,13.56},
    {1352.31,-1758.30,13.51},
    {1315.49,-897.84,39.57},
    {1000.33,-919.92,42.24},
    {-181.00,1034.83,19.83},
    {-1562.63,-2732.98,48.74},
    {2452.47,2065.15,10.85},
    {1937.25,2307.17,10.82},
    {2247.66,2396.26,10.82},
    {2194.38,1991.02,12.30},
    {2097.76,2224.20,11.06},
    {2884.83,2453.28,11.06},
    {2546.71,1972.28,10.82}
};
new const gMarketNames[MARKET_COUNT][] = {
    "Pershing Square Market",
    "Idlewood Market",
    "Commerce Market",
    "Mulholland South Market",
    "Mulholland North Market",
    "Fort Carson Market",
    "Whetstone Market",
    "Old Venturas Strip Market",
    "Redsands East Market",
    "Roca Escalante Market",
    "Starfish West Market",
    "Emerald Isle Market",
    "Creek Market",
    "Starfish East Market"
};
new gMarketPickup[MARKET_COUNT],Text3D:gMarketNameLabel[MARKET_COUNT],Text3D:gMarketActionLabel[MARKET_COUNT];
new gMarketInside[MAX_PLAYERS], gMarketRevision[MAX_PLAYERS], gMarketSupplyTimer;
forward MarketSupply();

stock MarketSetup()
{
    for (new i; i < MARKET_COUNT; i++)
    {
        gMarketPickup[i]=CreatePickup(1239,1,gMarketPos[i][0],gMarketPos[i][1],gMarketPos[i][2]-0.5,0);
        gMarketNameLabel[i]=Create3DTextLabel(gMarketNames[i],0xD2B578FF,gMarketPos[i][0],gMarketPos[i][1],gMarketPos[i][2]+0.5,20.0,0);
        gMarketActionLabel[i]=Create3DTextLabel("Devlet Marketi | Y",0xE5DCCAFF,gMarketPos[i][0],gMarketPos[i][1],gMarketPos[i][2]+0.2,15.0,0);
        CreatePickup(1239,1,-25.7220,-187.8216,1003.0,MARKET_WORLD+i+1);
        Create3DTextLabel("Y - Cikis",0xD2B578FF,-25.7220,-187.8216,1004.2,15.0,MARKET_WORLD+i+1);
    }
    gMarketSupplyTimer = SetTimer("MarketSupply",900000,true);
    return gMarketSupplyTimer != 0;
}
stock MarketStop()
{
    if (gMarketSupplyTimer) KillTimer(gMarketSupplyTimer);
    gMarketSupplyTimer = 0;
}
public MarketSupply()
{
    if (DatabaseReady()) InvSQL("UPDATE business_stock SET quantity=100 WHERE quantity<100");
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
        if (IsPlayerInRangeOfPoint(playerid,2.5,gMarketPos[i][0],gMarketPos[i][1],gMarketPos[i][2])) return i+1;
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
    new biz = gMarketBiz[playerid], prices[MARKET_ITEMS], quantities[MARKET_ITEMS], data[512];
    if (!MarketStock(biz,prices,quantities,false)) return MarketClose(playerid);
    new owned,number;if(!PhoneShopState(playerid,owned,number))return MarketClose(playerid);
    gMarketRevision[playerid]++;
    format(data,sizeof data,"{\"name\":\"%s\",\"cash\":%d,\"bank\":%d,\"p\":[%d,%d,%d],\"q\":[%d,%d,%d],\"revision\":%d,\"phone\":%d,\"line\":%d}",
        gMarketNames[biz-1],gBankCash[playerid],gBankBalance[playerid],prices[0],prices[1],prices[2],quantities[0],quantities[1],quantities[2],gMarketRevision[playerid],owned,number);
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
    RPChatSend(playerid,RP_ME,"al\xFD;\xFE;veri\xFE;ini tamamlay\xFD;p ald\xFD;klar\xFD;n\xFD; yan\xFD;na al\xFD;r.",true);
    if (gMarketBiz[playerid]) MarketSnapshot(playerid);
    return MarketNotice(playerid,"Alisveris tamamlandi.");
}
// Entrance and exit only through the Y interaction. No player-owned market commands.
stock MarketInteract(playerid)
{
    if (!CharacterReady(playerid) || SavanaCefMenuBusy(playerid) || gVehicleMode[playerid] || gMarketBiz[playerid] || gInvState[playerid] != INV_CLOSED || gBankPhase[playerid] != BANK_CLOSED || gItemAnimTimer[playerid]) return 1;
    new biz = MarketNear(playerid);
    if (!biz) return 1;
    if (gMarketInside[playerid] && IsPlayerInRangeOfPoint(playerid,2.5,-25.7220,-187.8216,1003.5469))
    {
        gMarketInside[playerid] = 0;
        SetPlayerInterior(playerid,0);
        SetPlayerVirtualWorld(playerid,0);
        SetPlayerPos(playerid,gMarketPos[biz-1][0],gMarketPos[biz-1][1],gMarketPos[biz-1][2]);
        new Float:a;GetPlayerFacingAngle(playerid,a);
        PositionRemember(playerid,gMarketPos[biz-1][0],gMarketPos[biz-1][1],gMarketPos[biz-1][2],a,0,0);
        SetCameraBehindPlayer(playerid);
        return 1;
    }
    if (!gBankReady[playerid]) return MarketNotice(playerid,"Cuzdan yukleniyor. /para ile yeniden deneyin.");
    if (!gMarketInside[playerid])
    {
        gMarketInside[playerid] = biz;
        SetPlayerVirtualWorld(playerid,MARKET_WORLD+biz);
        SetPlayerInterior(playerid,MARKET_INTERIOR);
        SetPlayerPos(playerid,-25.7220,-187.8216,1003.5469);
        new Float:a;GetPlayerFacingAngle(playerid,a);
        PositionRemember(playerid,-25.7220,-187.8216,1003.5469,a,MARKET_WORLD+biz,MARKET_INTERIOR);
        SetCameraBehindPlayer(playerid);
    }
    gMarketBiz[playerid] = biz;
    return SavanaCefMarketShow(playerid);
}

