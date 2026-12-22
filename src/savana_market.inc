// Market payments, inventory, stock and business cash share one synchronous DB transaction.
#define MARKET_COUNT PUBLIC_SLOT_LIMIT
#define MARKET_ITEMS (3)
#define MARKET_WORLD (2000)
#define MARKET_INTERIOR (17)
#define MARKET_EXIT_X (-25.9309)
#define MARKET_EXIT_Y (-187.3453)
#define MARKET_ENTRY_Y (MARKET_EXIT_Y+1.30)
#define MARKET_FLOOR_Z (1003.5469)
new Float:gShopExit[2][4]={{-25.9309,-187.3453,1003.5469,2.3430},{207.6698,-110.6303,1005.1328,1.6453}};
new const Float:gShopExitBase[2][3]={{-25.9309,-187.3453,1003.5469},{207.6698,-110.6303,1005.1328}};
stock bool:ShopExitValid(kind,Float:x,Float:y,Float:z,Float:a)
{
    return kind>=0&&kind<2&&floatabs(x-gShopExitBase[kind][0])<=10.0&&floatabs(y-gShopExitBase[kind][1])<=10.0&&floatabs(z-gShopExitBase[kind][2])<=2.0&&a>=0.0&&a<=360.0;
}
stock ShopExitLoad()
{
    if(!DatabaseReady())return 0;
    new Cache:r=mysql_query(gDB,"SELECT kind,x,y,z,angle FROM public_shop_exits");
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return 0;}
    for(new i;i<cache_num_rows();i++)
    {
        new kind,Float:v[4];cache_get_value_name_int(i,"kind",kind);
        cache_get_value_name_float(i,"x",v[0]);cache_get_value_name_float(i,"y",v[1]);cache_get_value_name_float(i,"z",v[2]);cache_get_value_name_float(i,"angle",v[3]);
        if(ShopExitValid(kind,v[0],v[1],v[2],v[3]))for(new j;j<4;j++)gShopExit[kind][j]=v[j];
    }
    cache_delete(r);return 1;
}
stock ShopEntryPose(kind,&Float:x,&Float:y,&Float:z,&Float:a)
{
    a=gShopExit[kind][3];x=gShopExit[kind][0]-floatsin(a,degrees)*1.3;y=gShopExit[kind][1]+floatcos(a,degrees)*1.3;z=gShopExit[kind][2];return 1;
}
#define gMarketPos gPublicPos[0]
new gMarketNames[MARKET_COUNT][48];
new gMarketInside[MAX_PLAYERS], gMarketRevision[MAX_PLAYERS], gMarketSupplyTimer;
forward MarketSupply();

stock MarketSetup()
{
    if(!DatabaseReady())return 0;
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
    if (DatabaseReady()) InvSQL("UPDATE business_stock s JOIN public_service_points p ON p.kind=0 AND p.slot+1=s.business_id SET s.quantity=100 WHERE p.enabled=1 AND s.quantity<100");
    return 1;
}
stock MarketNear(playerid)
{
    if (!InvCanOpen(playerid)) return 0;
    new inside = gMarketInside[playerid];
    if (inside >= 1 && inside <= MARKET_COUNT && PublicPointActive(0,inside-1) && GetPlayerInterior(playerid) == MARKET_INTERIOR && GetPlayerVirtualWorld(playerid) == MARKET_WORLD+inside)
        return inside;
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return 0;
    for (new i; i < MARKET_COUNT; i++)
        if (PublicPointActive(0,i)&&IsPlayerInRangeOfPoint(playerid,2.5,gMarketPos[i][0],gMarketPos[i][1],gMarketPos[i][2])) return i+1;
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
    if (weight > INV_CAPACITY || (payment == 0 ? cash : bank) < total || (owner && businessCash > BANK_MAX-total))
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
    if(!owner){if(!GovernmentPost(playerid,total,"market",biz))return MarketAbort(playerid,"Devlet kasasi kaydedilemedi.");}
    else {mysql_format(gDB,query,sizeof query,"UPDATE businesses SET cash=cash+%d WHERE id=%d AND cash<=%d",total,biz,BANK_MAX-total);if(!InvSQL(query,1))return MarketAbort(playerid,"Kasa kaydedilemedi.");}
    if (!InvSQL("COMMIT")) return MarketAbort(playerid,"Islem tamamlanamadi.");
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
    if (gMarketInside[playerid] && IsPlayerInRangeOfPoint(playerid,1.8,gShopExit[0][0],gShopExit[0][1],gShopExit[0][2]))
    {
        gMarketInside[playerid] = 0;
        SetPlayerInterior(playerid,0);
        SetPlayerVirtualWorld(playerid,0);
        SetPlayerPos(playerid,gMarketPos[biz-1][0],gMarketPos[biz-1][1],gMarketPos[biz-1][2]);
        new Float:a;GetPlayerFacingAngle(playerid,a);
        PositionRemember(playerid,gMarketPos[biz-1][0],gMarketPos[biz-1][1],gMarketPos[biz-1][2],a,0,0);
        SetCameraBehindPlayer(playerid);TransitionBegin(playerid);
        return 1;
    }
    if (!gBankReady[playerid]) return MarketNotice(playerid,"Cuzdan yukleniyor. /para ile yeniden deneyin.");
    if (!gMarketInside[playerid])
    {
        gMarketInside[playerid] = biz;
        SetPlayerVirtualWorld(playerid,MARKET_WORLD+biz);
        SetPlayerInterior(playerid,MARKET_INTERIOR);
        new Float:x,Float:y,Float:z,Float:a;ShopEntryPose(0,x,y,z,a);
        SetPlayerPos(playerid,x,y,z);SetPlayerFacingAngle(playerid,a);
        PositionRemember(playerid,x,y,z,a,MARKET_WORLD+biz,MARKET_INTERIOR);
        SetCameraBehindPlayer(playerid);TransitionBegin(playerid);
        return 1;
    }
    gMarketBiz[playerid] = biz;
    return SavanaCefMarketShow(playerid);
}

