// v0.9: persistent property IDs, separate virtual worlds, authoritative transactions.
#define HOUSE_MAX (128)
#define HOUSE_WORLD (100000)
enum E_HOUSE { H_ID,H_PRICE,H_RENT,H_OWNER,H_TENANT,H_UNTIL,H_LOCK,H_PRESET,Float:H_X,Float:H_Y,Float:H_Z,Float:H_A,H_PICKUP,Text3D:H_LABEL }
new gHouse[HOUSE_MAX][E_HOUSE],gHouseCount,gHouseOpen[MAX_PLAYERS];
new const Float:gHouseInterior[3][3]={{224.2880,1289.1907,1082.1406},{239.2819,1114.1991,1080.9922},{295.1391,1473.3719,1080.2578}};
new const gHouseInteriorId[3]={1,5,15};
stock HouseFind(id)
{
    for(new i;i<gHouseCount;i++) if(gHouse[i][H_ID]==id) return i;
    return -1;
}
stock HouseWorldSlot(world) { return world>HOUSE_WORLD ? HouseFind(world-HOUSE_WORLD) : -1; }
stock HousePositionValid(world,interior)
{
    new s=HouseWorldSlot(world);
    return (s>=0 && interior==gHouseInteriorId[gHouse[s][H_PRESET]-1]) ? 1 : 0;
}
stock bool:HouseKey(playerid,s)
{
    new query[192];
    mysql_format(gDB,query,sizeof query,"SELECT character_id FROM house_keys WHERE house_id=%d AND character_id=%d",gHouse[s][H_ID],gCharId[playerid]);
    new Cache:r=mysql_query(gDB,query);
    new bool:ok=r!=MYSQL_INVALID_CACHE && mysql_errno(gDB)==0 && cache_num_rows()==1;
    if(r!=MYSQL_INVALID_CACHE) cache_delete(r);
    return ok;
}
stock bool:HouseOwner(playerid,s) { return gHouse[s][H_OWNER]==gCharId[playerid] && gCharId[playerid]>0; }
stock bool:HouseTenant(playerid,s) { return gHouse[s][H_TENANT]==gCharId[playerid] && gHouse[s][H_UNTIL]>gettime(); }
stock bool:HouseAccess(playerid,s)
{
    return HouseOwner(playerid,s) || HouseTenant(playerid,s) || (gHouse[s][H_OWNER]>0 && HouseKey(playerid,s));
}
stock HouseRestore(playerid,world)
{
    new s=HouseWorldSlot(world);
    return (s>=0 && HouseAccess(playerid,s)) ? 1 : 0;
}
stock HouseMarkers(s)
{
    new label[96];
    format(label,sizeof label,"Savana Emlak | Ev #%d\n%s | Y",gHouse[s][H_ID],gHouse[s][H_OWNER] ? "Konut" : "Satilik");
    gHouse[s][H_PICKUP]=CreatePickup(1273,1,gHouse[s][H_X],gHouse[s][H_Y],gHouse[s][H_Z],0);
    gHouse[s][H_LABEL]=Create3DTextLabel(label,0xD0B16EFF,gHouse[s][H_X],gHouse[s][H_Y],gHouse[s][H_Z]+0.8,15.0,0,false);
}
stock HouseStart()
{
    for(new i;i<gHouseCount;i++){DestroyPickup(gHouse[i][H_PICKUP]);Delete3DTextLabel(gHouse[i][H_LABEL]);}
    gHouseCount=0;
    if(!DatabaseReady()) return 0;
    new Cache:r=mysql_query(gDB,"SELECT id,x,y,z,angle,price,rent,COALESCE(owner_id,0) AS owner,COALESCE(tenant_id,0) AS tenant,rent_until,locked,preset FROM houses WHERE enabled=1 ORDER BY id LIMIT 128");
    if(r==MYSQL_INVALID_CACHE || mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return 0;}
    new rows=cache_num_rows();
    for(new i;i<rows;i++)
    {
        new s=gHouseCount;
        cache_get_value_name_int(i,"id",gHouse[s][H_ID]);
        cache_get_value_name_int(i,"price",gHouse[s][H_PRICE]);cache_get_value_name_int(i,"rent",gHouse[s][H_RENT]);
        cache_get_value_name_int(i,"owner",gHouse[s][H_OWNER]);cache_get_value_name_int(i,"tenant",gHouse[s][H_TENANT]);
        cache_get_value_name_int(i,"rent_until",gHouse[s][H_UNTIL]);cache_get_value_name_int(i,"locked",gHouse[s][H_LOCK]);cache_get_value_name_int(i,"preset",gHouse[s][H_PRESET]);
        cache_get_value_name_float(i,"x",gHouse[s][H_X]);cache_get_value_name_float(i,"y",gHouse[s][H_Y]);cache_get_value_name_float(i,"z",gHouse[s][H_Z]);cache_get_value_name_float(i,"angle",gHouse[s][H_A]);
        if(gHouse[s][H_PRESET]<1 || gHouse[s][H_PRESET]>3 || gHouse[s][H_ID]<1 || gHouse[s][H_ID]>1000000) continue;
        gHouseCount++;HouseMarkers(s);
    }
    cache_delete(r);return 1;
}
stock HouseNear(playerid)
{
    if(GetPlayerVirtualWorld(playerid)!=0 || GetPlayerInterior(playerid)!=0) return -1;
    for(new i;i<gHouseCount;i++) if(IsPlayerInRangeOfPoint(playerid,2.5,gHouse[i][H_X],gHouse[i][H_Y],gHouse[i][H_Z])) return i;
    return -1;
}
stock HouseLocation(playerid)
{
    new s=HouseWorldSlot(GetPlayerVirtualWorld(playerid));
    if(s>=0 && GetPlayerInterior(playerid)==gHouseInteriorId[gHouse[s][H_PRESET]-1]) return s;
    return HouseNear(playerid);
}
stock HouseModalValid(playerid)
{
    new s=HouseLocation(playerid);
    return (CharacterReady(playerid) && GetPlayerState(playerid)==PLAYER_STATE_ONFOOT && s>=0 && gHouse[s][H_ID]==gHouseOpen[playerid] && !gMarketBiz[playerid] && !gVehicleMode[playerid] && !gVehTest[playerid]) ? 1 : 0;
}
stock HouseOpen(playerid)
{
    if(!CharacterReady(playerid) || GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT || gCefOpen[playerid] || gItemAnimTimer[playerid] || gMarketBiz[playerid] || gVehicleMode[playerid] || gVehTest[playerid] || gInvState[playerid]!=INV_CLOSED || gBankPhase[playerid]!=BANK_CLOSED) return 0;
    new s=HouseLocation(playerid);
    if(s<0) return 0;
    gHouseOpen[playerid]=gHouse[s][H_ID];
    SavanaCefOpenMode(playerid,7);return 1;
}
stock HouseSnapshot(playerid)
{
    if(!HouseModalValid(playerid)) return SavanaCefClose(playerid);
    new s=HouseLocation(playerid),data[384],qty[3];
    if(HouseOwner(playerid,s)) HouseStorageRead(s,qty);
    format(data,sizeof data,"{\"id\":%d,\"price\":%d,\"rent\":%d,\"owned\":%d,\"owner\":%d,\"tenant\":%d,\"access\":%d,\"locked\":%d,\"inside\":%d,\"rented\":%d,\"storage\":[%d,%d,%d]}",gHouse[s][H_ID],gHouse[s][H_PRICE],gHouse[s][H_RENT],gHouse[s][H_OWNER]!=0,HouseOwner(playerid,s),HouseTenant(playerid,s),HouseAccess(playerid,s),gHouse[s][H_LOCK],GetPlayerVirtualWorld(playerid)==HOUSE_WORLD+gHouse[s][H_ID],gHouse[s][H_UNTIL]>gettime(),qty[0],qty[1],qty[2]);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:house",CEF_STR(data));return 1;
}
stock HouseNotice(playerid,const msg[]) { SavanaCefNotice(playerid,msg);return 1; }
stock HouseMove(playerid,s,bool:inside)
{
    new Float:x,Float:y,Float:z,Float:a,world,interior;
    if(inside){new p=gHouse[s][H_PRESET]-1;x=gHouseInterior[p][0];y=gHouseInterior[p][1];z=gHouseInterior[p][2];world=HOUSE_WORLD+gHouse[s][H_ID];interior=gHouseInteriorId[p];}
    else{x=gHouse[s][H_X];y=gHouse[s][H_Y];z=gHouse[s][H_Z];a=gHouse[s][H_A];}
    SavanaCefClose(playerid);SetPlayerVirtualWorld(playerid,world);SetPlayerInterior(playerid,interior);SetPlayerPos(playerid,x,y,z);SetPlayerFacingAngle(playerid,a);SetCameraBehindPlayer(playerid);
    PositionRemember(playerid,x,y,z,a,world,interior);PositionSave(playerid);return 1;
}
stock HouseRollback(playerid) { InvSQL("ROLLBACK");return HouseNotice(playerid,"Islem basarisiz."); }
stock HouseBuy(playerid,s)
{
    if(gHouse[s][H_OWNER] || HouseNear(playerid)!=s || !gBankReady[playerid]) return HouseNotice(playerid,"Ev satilik degil.");
    if(!InvSQL("START TRANSACTION"))return HouseNotice(playerid,"Veritabani mesgul.");
    new cash,bank,query[256],price=gHouse[s][H_PRICE];
    if(!MarketWallet(playerid,cash,bank) || bank<price) return HouseRollback(playerid);
    mysql_format(gDB,query,sizeof query,"UPDATE houses SET owner_id=%d,locked=1 WHERE id=%d AND owner_id IS NULL AND enabled=1 AND price=%d",gCharId[playerid],gHouse[s][H_ID],price);
    if(!InvSQL(query,1) || !MarketWriteWallet(playerid,cash,bank-price) || !InvSQL("COMMIT")) return HouseRollback(playerid);
    gHouse[s][H_OWNER]=gCharId[playerid];gHouse[s][H_LOCK]=1;MarketWalletHUD(playerid,cash,bank-price);HouseSnapshot(playerid);return HouseNotice(playerid,"Ev satin alindi.");
}
stock HouseRent(playerid,s)
{
    new price=gHouse[s][H_RENT],owner=gHouse[s][H_OWNER],until=gettime()+604800;
    if(!owner || owner==gCharId[playerid] || price<1 || gHouse[s][H_UNTIL]>gettime() || HouseNear(playerid)!=s || !gBankReady[playerid]) return HouseNotice(playerid,"Ev kiralanamaz.");
    new landlord=-1;
    for(new i;i<MAX_PLAYERS;i++)if(AdminTarget(i)&&gCharId[i]==owner){if(!AdminIdle(i)||!gBankReady[i])return HouseNotice(playerid,"Ev sahibi islemde.");landlord=i;break;}
    if(!InvSQL("START TRANSACTION"))return HouseNotice(playerid,"Veritabani mesgul.");
    new cash,bank,query[320];
    if(!MarketWallet(playerid,cash,bank) || bank<price)return HouseRollback(playerid);
    mysql_format(gDB,query,sizeof query,"UPDATE character_wallets SET bank=bank+%d WHERE character_id=%d AND bank<=%d",price,owner,BANK_MAX-price);
    if(!InvSQL(query,1))return HouseRollback(playerid);
    mysql_format(gDB,query,sizeof query,"UPDATE houses SET tenant_id=%d,rent_until=%d WHERE id=%d AND owner_id=%d AND rent=%d AND rent_until<=%d",gCharId[playerid],until,gHouse[s][H_ID],owner,price,gettime());
    if(!InvSQL(query,1)||!MarketWriteWallet(playerid,cash,bank-price)||!InvSQL("COMMIT"))return HouseRollback(playerid);
    gHouse[s][H_TENANT]=gCharId[playerid];gHouse[s][H_UNTIL]=until;MarketWalletHUD(playerid,cash,bank-price);
    // Online landlord wallet is refreshed by next bank load; DB remains authoritative.
    if(landlord>=0)MarketWalletHUD(landlord,gBankCash[landlord],gBankBalance[landlord]+price);
    HouseSnapshot(playerid);return HouseNotice(playerid,"Ev 7 gunlugune kiralandi.");
}
stock HouseAction(playerid,action,value)
{
    if(!HouseModalValid(playerid))return SavanaCefClose(playerid);
    new s=HouseLocation(playerid),query[256];
    if(action==1)return HouseBuy(playerid,s);
    if(action==2)return HouseRent(playerid,s);
    if(action==3)
    {
        if(GetPlayerVirtualWorld(playerid)==HOUSE_WORLD+gHouse[s][H_ID])return HouseMove(playerid,s,false);
        if(!HouseAccess(playerid,s) && (gHouse[s][H_LOCK] || !gHouse[s][H_OWNER]))return HouseNotice(playerid,"Giris yetkiniz yok.");
        return HouseMove(playerid,s,true);
    }
    if(!HouseOwner(playerid,s))return HouseNotice(playerid,"Ev sahibi gerekli.");
    if(action==8)return HouseSell(playerid,s);
    if(action==9 || action==10)return HouseStorage(playerid,s,action==9,value/1000,value%1000);
    if(action==4)
    {
        new locked=!gHouse[s][H_LOCK];
        mysql_format(gDB,query,sizeof query,"UPDATE houses SET locked=%d WHERE id=%d AND owner_id=%d",locked,gHouse[s][H_ID],gCharId[playerid]);
        if(!InvSQL(query,1))return HouseNotice(playerid,"Kilit degistirilemedi.");
        gHouse[s][H_LOCK]=locked;
    }
    else if(action==5 && value>=0 && value<=BANK_MAX)
    {
        mysql_format(gDB,query,sizeof query,"UPDATE houses SET rent=%d WHERE id=%d AND owner_id=%d",value,gHouse[s][H_ID],gCharId[playerid]);
        if(!InvSQL(query))return HouseNotice(playerid,"Kira degistirilemedi.");
        gHouse[s][H_RENT]=value;
    }
    else if((action==6 || action==7) && AdminTarget(value) && value!=playerid)
    {
        if(action==6)mysql_format(gDB,query,sizeof query,"INSERT IGNORE INTO house_keys(house_id,character_id) VALUES(%d,%d)",gHouse[s][H_ID],gCharId[value]);
        else mysql_format(gDB,query,sizeof query,"DELETE FROM house_keys WHERE house_id=%d AND character_id=%d",gHouse[s][H_ID],gCharId[value]);
        if(!InvSQL(query))return HouseNotice(playerid,"Anahtar islemi basarisiz.");
    }
    else return HouseNotice(playerid,"Gecersiz islem.");
    HouseSnapshot(playerid);return HouseNotice(playerid,"Islem tamamlandi.");
}
stock HouseAdminCommand(playerid,const cmdtext[])
{
    new cursor,cmd[24],arg[24],arg2[24],op;
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/evolustur",true))op=1;
    else if(!strcmp(cmd,"/evliste",true))op=2;
    else if(!strcmp(cmd,"/evgit",true))op=3;
    else if(!strcmp(cmd,"/evfiyat",true))op=4;
    else if(!strcmp(cmd,"/evbilgi",true))op=5;
    else if(!strcmp(cmd,"/evinterior",true))op=6;
    else if(!strcmp(cmd,"/evsil",true))op=7;
    else return 0;
    if(AdminLevel(playerid)<ADMIN_OWNER || !AdminIdle(playerid))return AdminNotice(playerid,"Yonetici yetkisi ve kapali menuler gerekli.");
    if(op==2){for(new i;i<gHouseCount;i++)SendClientMessage(playerid,COLOR_INFO,"Ev #%d | $%d | Sahip %d",gHouse[i][H_ID],gHouse[i][H_PRICE],gHouse[i][H_OWNER]);return 1;}
    if(!AdminArg(cmdtext,cursor,arg,sizeof arg)) return AdminNotice(playerid,"Ev ID veya fiyat girin.");
    new id=AdminNumber(arg,1000000),s=HouseFind(id),query[512];
    if(op==1)
    {
        if(id<1||gHouseCount>=HOUSE_MAX||HouseNear(playerid)>=0||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT)return AdminNotice(playerid,"Gecersiz fiyat veya konum.");
        new Float:x,Float:y,Float:z,Float:a;GetPlayerPos(playerid,x,y,z);GetPlayerFacingAngle(playerid,a);
        if(!PositionValid(x,y,z,a,0,0))return AdminNotice(playerid,"Konum gecersiz.");
        mysql_format(gDB,query,sizeof query,"INSERT INTO houses(x,y,z,angle,price) VALUES(%f,%f,%f,%f,%d)",x,y,z,a,id);
        if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"DB mesgul.");
        if(!InvSQL(query,1)||!AdminAudit(playerid,playerid,"evolustur",id)||!InvSQL("COMMIT"))return AdminRollback(playerid,"Ev olusturulamadi.");
        HouseStart();return AdminNotice(playerid,"Ev olusturuldu.");
    }
    if(s<0)return AdminNotice(playerid,"Ev bulunamadi.");
    if(op==3)return AdminMove(playerid,playerid,gHouse[s][H_X],gHouse[s][H_Y],gHouse[s][H_Z],gHouse[s][H_A],"evgit");
    if(op==5){SendClientMessage(playerid,COLOR_INFO,"Ev #%d | Fiyat %d | Sahip %d | Interior %d",id,gHouse[s][H_PRICE],gHouse[s][H_OWNER],gHouse[s][H_PRESET]);return 1;}
    if(op==7)
    {
        if(gHouse[s][H_OWNER])return AdminNotice(playerid,"Sahipli ev silinemez.");
        mysql_format(gDB,query,sizeof query,"UPDATE houses SET enabled=0 WHERE id=%d AND owner_id IS NULL",id);
    }
    else
    {
        if(!AdminArg(cmdtext,cursor,arg2,sizeof arg2)||!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"ID ve deger girin.");
        new amount=AdminNumber(arg2,op==4 ? BANK_MAX : 3);
        if(amount<1)return AdminNotice(playerid,"Gecersiz deger.");
        if(op==6 && gHouse[s][H_OWNER])return AdminNotice(playerid,"Sahipli evin interioru degistirilemez.");
        if(op==4)mysql_format(gDB,query,sizeof query,"UPDATE houses SET price=%d WHERE id=%d",amount,id);
        else mysql_format(gDB,query,sizeof query,"UPDATE houses SET preset=%d WHERE id=%d",amount,id);
    }
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"DB mesgul.");
    if(!InvSQL(query)||!AdminAudit(playerid,playerid,"evduzenle",id)||!InvSQL("COMMIT"))return AdminRollback(playerid,"Ev islemi basarisiz.");
    HouseStart();return AdminNotice(playerid,"Ev guncellendi.");
}

stock HouseStorageRead(s,qty[])
{
    new query[160];mysql_format(gDB,query,sizeof query,"SELECT item_id,quantity FROM house_storage WHERE house_id=%d",gHouse[s][H_ID]);
    new Cache:r=mysql_query(gDB,query);
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return 0;}
    for(new i;i<3;i++)qty[i]=0;
    for(new i;i<cache_num_rows();i++){new item,amount;cache_get_value_name_int(i,"item_id",item);cache_get_value_name_int(i,"quantity",amount);if(item>=1&&item<=3)qty[item-1]=amount;}
    cache_delete(r);return 1;
}
stock HouseStorage(playerid,s,bool:put,item,amount)
{
    if(GetPlayerVirtualWorld(playerid)!=HOUSE_WORLD+gHouse[s][H_ID]||item<0||item>=3||amount<1||amount>100)return HouseNotice(playerid,"Ev icinde ve gecerli miktar gerekli.");
    if(!InvSQL("START TRANSACTION"))return HouseNotice(playerid,"Veritabani mesgul.");
    new qty[3],query[256];
    if(!HouseStorageRead(s,qty)||!InvSeedSync(playerid)||!InvReadRows(playerid,true))return HouseRollback(playerid);
    new delta=put ? amount : -amount;
    if(qty[item]+delta<0||qty[item]+delta>100||gInvQuantity[playerid][item]-delta<0||gInvQuantity[playerid][item]-delta>100||(!put && InvWeight(playerid)+amount*gInvGrams[item]>INV_CAPACITY))return HouseRollback(playerid);
    mysql_format(gDB,query,sizeof query,"INSERT INTO house_storage(house_id,item_id,quantity) VALUES(%d,%d,%d) ON DUPLICATE KEY UPDATE quantity=VALUES(quantity)",gHouse[s][H_ID],item+1,qty[item]+delta);
    if(!InvSQL(query)||!InvAdjust(playerid,item,-delta)||!InvSQL("COMMIT"))return HouseRollback(playerid);
    HouseSnapshot(playerid);return HouseNotice(playerid,"Depo islemi tamamlandi.");
}
stock HouseSell(playerid,s)
{
    if(HouseNear(playerid)!=s || gHouse[s][H_UNTIL]>gettime() || !gBankReady[playerid])return HouseNotice(playerid,"Kiraci olmayan evin disinda olun.");
    if(!InvSQL("START TRANSACTION"))return HouseNotice(playerid,"Veritabani mesgul.");
    new qty[3],cash,bank,query[256],price=gHouse[s][H_PRICE]/2;
    if(!HouseStorageRead(s,qty)||qty[0]+qty[1]+qty[2]||!MarketWallet(playerid,cash,bank)||bank>BANK_MAX-price)return HouseRollback(playerid);
    mysql_format(gDB,query,sizeof query,"UPDATE houses SET owner_id=NULL,tenant_id=NULL,rent_until=0,rent=0,locked=1 WHERE id=%d AND owner_id=%d AND rent_until<=%d",gHouse[s][H_ID],gCharId[playerid],gettime());
    if(!InvSQL(query,1))return HouseRollback(playerid);
    mysql_format(gDB,query,sizeof query,"DELETE FROM house_keys WHERE house_id=%d",gHouse[s][H_ID]);
    if(!InvSQL(query)||!MarketWriteWallet(playerid,cash,bank+price)||!InvSQL("COMMIT"))return HouseRollback(playerid);
    gHouse[s][H_OWNER]=0;gHouse[s][H_TENANT]=0;gHouse[s][H_UNTIL]=0;gHouse[s][H_RENT]=0;gHouse[s][H_LOCK]=1;
    MarketWalletHUD(playerid,cash,bank+price);HouseSnapshot(playerid);return HouseNotice(playerid,"Ev devlete satildi.");
}

stock HousePositionCoordinates(world,Float:x,Float:y,Float:z)
{
    new s=HouseWorldSlot(world);
    if(s<0)return 0;
    new p=gHouse[s][H_PRESET]-1;
    return (floatabs(x-gHouseInterior[p][0])<35.0 && floatabs(y-gHouseInterior[p][1])<35.0 && floatabs(z-gHouseInterior[p][2])<8.0) ? 1 : 0;
}
