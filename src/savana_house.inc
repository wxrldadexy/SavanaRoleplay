// v0.9: persistent property IDs, separate virtual worlds, authoritative transactions.
#define HOUSE_MAX (128)
#define HOUSE_KEY_LIMIT (5)
#define HOUSE_KEY_PRICE (200)
#define HOUSE_WORLD (100000)
#define HOUSE_MARKER_GREEN (1273)
#define HOUSE_MARKER_RED (19522)
#define HOUSE_MARKER_Z (-0.45)
#define HOUSE_LABEL_Z (0.30)
#define HOUSE_LABEL_RANGE (3.5)
enum E_HOUSE { H_ID,H_ADDRESS,H_PRICE,H_RENT,H_OWNER,H_TENANT,H_UNTIL,H_LOCK,H_PRESET,H_ENTRY_CUSTOM,Float:H_ENTRY_X,Float:H_ENTRY_Y,Float:H_ENTRY_Z,Float:H_ENTRY_A,Float:H_X,Float:H_Y,Float:H_Z,Float:H_A,H_PICKUP,Text3D:H_LABEL }
new gHouse[HOUSE_MAX][E_HOUSE],gHouseCount,gHouseOpen[MAX_PLAYERS];
new gHouseOwnerName[HOUSE_MAX][25],gHouseTenantName[HOUSE_MAX][25],gHouseLabelState[HOUSE_MAX],gHouseLabelTimer;
forward HouseLabelTick();
#define HOUSE_OFFER_SECONDS (30)
new gHouseOfferId[MAX_PLAYERS],gHouseOfferOwner[MAX_PLAYERS],gHouseOfferOwnerGen[MAX_PLAYERS],gHouseOfferOwnerChar[MAX_PLAYERS],gHouseOfferTargetChar[MAX_PLAYERS],gHouseOfferPrice[MAX_PLAYERS],gHouseOfferUntil[MAX_PLAYERS];
stock HouseOfferReset(playerid)
{
    gHouseOfferId[playerid]=0;
    gHouseOfferUntil[playerid]=0;
    return 1;
}
new const Float:gHouseInterior[3][3]={{224.2880,1289.1907,1082.1406},{239.2819,1114.1991,1080.9922},{295.1391,1473.3719,1080.2578}};
new const gHouseInteriorId[3]={1,5,15};
stock HouseFind(id)
{
    // HouseStart reloads active properties in ascending ID order, with possible gaps.
    new low=0,high=gHouseCount-1;
    while(low<=high)
    {
        new mid=(low+high)/2;
        if(gHouse[mid][H_ID]==id)return mid;
        if(gHouse[mid][H_ID]<id)low=mid+1;
        else high=mid-1;
    }
    return -1;
}
stock HouseWorldSlot(world) { return world>HOUSE_WORLD ? HouseFind(world-HOUSE_WORLD) : -1; }
stock HousePositionValid(world,interior)
{
    new s=HouseWorldSlot(world);
    return (s>=0 && interior==gHouseInteriorId[gHouse[s][H_PRESET]-1]) ? 1 : 0;
}
stock bool:HouseOwner(playerid,s) { return gHouse[s][H_OWNER]==gCharId[playerid] && gCharId[playerid]>0; }
stock bool:HouseTenant(playerid,s) { return gHouse[s][H_TENANT]==gCharId[playerid] && gHouse[s][H_UNTIL]>gettime(); }
stock bool:HouseAccess(playerid,s)
{
    return HouseOwner(playerid,s) || HouseTenant(playerid,s);
}
stock HouseRestore(playerid,world)
{
    new s=HouseWorldSlot(world);
    return (s>=0 && HouseAccess(playerid,s)) ? 1 : 0;
}
stock HouseLabelStatus(s)
{
    if(!gHouse[s][H_OWNER])return 0;
    if(gHouse[s][H_TENANT] && gHouse[s][H_UNTIL]>gettime())return 3;
    return gHouse[s][H_RENT]>0 ? 2 : 1;
}
stock HouseMoney(amount,out[],size)
{
    if(amount>=1000000)format(out,size,"%d.%03d.%03d",amount/1000000,(amount/1000)%1000,amount%1000);
    else if(amount>=1000)format(out,size,"%d.%03d",amount/1000,amount%1000);
    else format(out,size,"%d",amount);
}
stock HouseLabelText(s,label[],size)
{
    new labelStatus=HouseLabelStatus(s),owner[25],tenant[25],price[24],rent[24],row[100],zone[32];
    gHouseLabelState[s]=labelStatus;
    HouseMoney(gHouse[s][H_PRICE],price,sizeof price);
    AddressZone(gHouse[s][H_X],gHouse[s][H_Y],zone,sizeof zone);
    format(label,size,"{E8E5DE}%s {7EC8FF}#%d\n{E8E5DE}Mulk degeri: $%s",zone,gHouse[s][H_ADDRESS],price);
    if(!labelStatus)strcat(label,"\n{E8E5DE}Sahip: Devlet\n{86C79A}Satilik",size);
    else
    {
        CharDisplayName(gHouseOwnerName[s],owner,sizeof owner);
        format(row,sizeof row,"\n{E8E5DE}Ev sahibi: %s",owner);strcat(label,row,size);
        if(labelStatus==3)
        {
            CharDisplayName(gHouseTenantName[s],tenant,sizeof tenant);
            format(row,sizeof row,"\n{E8E5DE}Kiraci: %s",tenant);strcat(label,row,size);
        }
        else if(labelStatus==2)
        {
            HouseMoney(gHouse[s][H_RENT],rent,sizeof rent);
            format(row,sizeof row,"\n{86C79A}Kiralik | Haftalik: $%s",rent);strcat(label,row,size);
        }
        else strcat(label,"\n{D0B16E}Sahipli konut",size);
    }
    if(gHouse[s][H_OWNER])strcat(label,gHouse[s][H_LOCK] ? "\n{D4A7A0}Kilitli" : "\n{86C79A}Acik | Y",size);
    else strcat(label,"\n{86C79A}Y - Bilgi / satin al",size);
    return 1;
}
public HouseLabelTick()
{
    for(new s;s<gHouseCount;s++)if(HouseLabelStatus(s)!=gHouseLabelState[s])
    {
        HouseRefreshLabel(s);
        if(gHouse[s][H_UNTIL]<=gettime())for(new i,limit=PlayerSlotLimit();i<limit;i++)if(IsPlayerConnected(i)&&CharacterReady(i)&&gCharId[i]==gHouse[s][H_TENANT]&&gInvState[i]==INV_OPEN)SavanaCefSnapshot(i);
    }
    InvSQL("DELETE k FROM house_key_items k JOIN houses h ON h.id=k.house_id WHERE h.enabled=0 OR h.tenant_id IS NULL OR h.tenant_id<>k.character_id OR h.rent_until<=UNIX_TIMESTAMP()");
    return 1;
}
stock HouseStop()
{
    if(gHouseLabelTimer)KillTimer(gHouseLabelTimer);
    gHouseLabelTimer=0;
    return 1;
}
stock HouseMarkerModel(s)
{
    // For-sale homes use the sale sign even though purchase requires a locked default.
    if(!gHouse[s][H_OWNER])return 19470;
    return gHouse[s][H_LOCK] ? HOUSE_MARKER_RED : HOUSE_MARKER_GREEN;
}
stock HouseRefreshLabel(s)
{
    new label[384];
    HouseLabelText(s,label,sizeof label);
    Update3DTextLabelText(gHouse[s][H_LABEL],0xD0B16EFF,label);
    new model=HouseMarkerModel(s);
    if(GetPickupModel(gHouse[s][H_PICKUP])!=model)SetPickupModel(gHouse[s][H_PICKUP],model);
}
stock HouseMarkers(s)
{
    new label[384];
    HouseLabelText(s,label,sizeof label);
    gHouse[s][H_PICKUP]=CreatePickup(HouseMarkerModel(s),1,gHouse[s][H_X],gHouse[s][H_Y],gHouse[s][H_Z]+HOUSE_MARKER_Z,0);
    gHouse[s][H_LABEL]=Create3DTextLabel(label,0xD0B16EFF,gHouse[s][H_X],gHouse[s][H_Y],gHouse[s][H_Z]+HOUSE_LABEL_Z,HOUSE_LABEL_RANGE,0,true);
}
stock HouseStart()
{
    for(new i;i<gHouseCount;i++){DestroyPickup(gHouse[i][H_PICKUP]);Delete3DTextLabel(gHouse[i][H_LABEL]);}
    gHouseCount=0;
    if(!DatabaseReady()||!gAddressReady) return 0;
    new Cache:r=mysql_query(gDB,"SELECT h.id,h.x,h.y,h.z,h.angle,h.price,h.rent,COALESCE(h.owner_id,0) AS owner,COALESCE(h.tenant_id,0) AS tenant,h.rent_until,h.locked,h.preset,h.entry_custom,h.entry_x,h.entry_y,h.entry_z,h.entry_a,COALESCE(c.character_name,'') AS owner_name,COALESCE(t.character_name,'') AS tenant_name FROM houses h LEFT JOIN characters c ON c.id=h.owner_id LEFT JOIN characters t ON t.id=h.tenant_id WHERE h.enabled=1 ORDER BY h.id LIMIT 128");
    if(r==MYSQL_INVALID_CACHE || mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return 0;}
    new rows=cache_num_rows();
    for(new i;i<rows;i++)
    {
        new s=gHouseCount;
        cache_get_value_name_int(i,"id",gHouse[s][H_ID]);
        gHouse[s][H_ADDRESS]=AddressNumber(ADDRESS_HOUSE,gHouse[s][H_ID]);
        if(!gHouse[s][H_ADDRESS]){cache_delete(r);return 0;}
        cache_get_value_name_int(i,"price",gHouse[s][H_PRICE]);cache_get_value_name_int(i,"rent",gHouse[s][H_RENT]);
        cache_get_value_name_int(i,"owner",gHouse[s][H_OWNER]);cache_get_value_name_int(i,"tenant",gHouse[s][H_TENANT]);
        cache_get_value_name(i,"owner_name",gHouseOwnerName[s],25);cache_get_value_name(i,"tenant_name",gHouseTenantName[s],25);
        cache_get_value_name_int(i,"rent_until",gHouse[s][H_UNTIL]);cache_get_value_name_int(i,"locked",gHouse[s][H_LOCK]);cache_get_value_name_int(i,"preset",gHouse[s][H_PRESET]);
        cache_get_value_name_int(i,"entry_custom",gHouse[s][H_ENTRY_CUSTOM]);
        cache_get_value_name_float(i,"entry_x",gHouse[s][H_ENTRY_X]);cache_get_value_name_float(i,"entry_y",gHouse[s][H_ENTRY_Y]);cache_get_value_name_float(i,"entry_z",gHouse[s][H_ENTRY_Z]);cache_get_value_name_float(i,"entry_a",gHouse[s][H_ENTRY_A]);
        cache_get_value_name_float(i,"x",gHouse[s][H_X]);cache_get_value_name_float(i,"y",gHouse[s][H_Y]);cache_get_value_name_float(i,"z",gHouse[s][H_Z]);cache_get_value_name_float(i,"angle",gHouse[s][H_A]);
        if(gHouse[s][H_PRESET]<1 || gHouse[s][H_PRESET]>3 || gHouse[s][H_ID]<1 || gHouse[s][H_ID]>1000000) continue;
        gHouseCount++;HouseMarkers(s);
    }
    cache_delete(r);
    if(!gHouseLabelTimer)gHouseLabelTimer=SetTimer("HouseLabelTick",15000,true);
    return 1;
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
stock HouseEntry(s,&Float:x,&Float:y,&Float:z,&Float:a)
{
    new p=gHouse[s][H_PRESET]-1;
    x=gHouseInterior[p][0];y=gHouseInterior[p][1];z=gHouseInterior[p][2];a=0.0;
    if(gHouse[s][H_ENTRY_CUSTOM]){x=gHouse[s][H_ENTRY_X];y=gHouse[s][H_ENTRY_Y];z=gHouse[s][H_ENTRY_Z];a=gHouse[s][H_ENTRY_A];}
    return 1;
}
stock bool:HouseExitNear(playerid,s)
{
    if(s<0||GetPlayerVirtualWorld(playerid)!=HOUSE_WORLD+gHouse[s][H_ID])return false;
    new p=gHouse[s][H_PRESET]-1;
    new Float:x,Float:y,Float:z,Float:a;HouseEntry(s,x,y,z,a);
    return GetPlayerInterior(playerid)==gHouseInteriorId[p]&&IsPlayerInRangeOfPoint(playerid,2.0,x,y,z);
}
stock HouseModalSlot(playerid)
{
    if(!CharacterReady(playerid) || GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT || gMarketBiz[playerid] || gVehicleMode[playerid] || gVehTest[playerid])return -1;
    new s=HouseLocation(playerid);
    return (s>=0 && gHouse[s][H_ID]==gHouseOpen[playerid]) ? s : -1;
}
stock HouseModalValid(playerid) { return HouseModalSlot(playerid)>=0 ? 1 : 0; }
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
    new s=HouseModalSlot(playerid);
    if(s<0)return SavanaCefClose(playerid);
    new data[1360],garage;
    new bool:owner=HouseOwner(playerid,s),bool:inside=(GetPlayerVirtualWorld(playerid)==HOUSE_WORLD+gHouse[s][H_ID]),bool:rented=(gHouse[s][H_UNTIL]>gettime());
    if(owner && !inside)garage=HouseGarageExists(s);
    new zone[32];AddressZone(gHouse[s][H_X],gHouse[s][H_Y],zone,sizeof zone);
    format(data,sizeof data,"{\"id\":%d,\"address\":%d,\"zone\":\"%s\",\"price\":%d,\"rent\":%d,\"owned\":%d,\"owner\":%d,\"tenant\":%d,\"access\":%d,\"locked\":%d,\"inside\":%d,\"exitNear\":%d,\"rented\":%d,\"garage\":%d}",gHouse[s][H_ID],gHouse[s][H_ADDRESS],zone,gHouse[s][H_PRICE],gHouse[s][H_RENT],gHouse[s][H_OWNER]!=0,owner,HouseTenant(playerid,s),HouseAccess(playerid,s),gHouse[s][H_LOCK],inside,HouseExitNear(playerid,s),rented,garage);
    if(owner && !inside && gHouse[s][H_RENT]>0 && !rented)
    {
        new near[768];
        SavanaCefNearList(playerid,near,sizeof near);
        data[strlen(data)-1]=EOS;
        strcat(data,",\"near\":",sizeof data);strcat(data,near,sizeof data);strcat(data,"}",sizeof data);
    }
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:house",CEF_STR(data));return 1;
}
stock HouseNotice(playerid,const msg[]) { SavanaCefNotice(playerid,msg);return 1; }
stock HouseMove(playerid,s,bool:inside)
{
    if(inside && (gHouse[s][H_LOCK] || !gHouse[s][H_OWNER])){HouseSnapshot(playerid);return HouseNotice(playerid,"Kapi kilitli veya ev satilik.");}
    new Float:x,Float:y,Float:z,Float:a,world,interior;
    if(inside){new p=gHouse[s][H_PRESET]-1;HouseEntry(s,x,y,z,a);world=HOUSE_WORLD+gHouse[s][H_ID];interior=gHouseInteriorId[p];}
    else{x=gHouse[s][H_X];y=gHouse[s][H_Y];z=gHouse[s][H_Z];a=gHouse[s][H_A];}
    SavanaCefClose(playerid);SetPlayerVirtualWorld(playerid,world);SetPlayerInterior(playerid,interior);SetPlayerPos(playerid,x,y,z);SetPlayerFacingAngle(playerid,a);SetCameraBehindPlayer(playerid);
    PositionRemember(playerid,x,y,z,a,world,interior);PositionSave(playerid);TransitionBegin(playerid);return 1;
}
stock HouseRollback(playerid) { InvSQL("ROLLBACK");return HouseNotice(playerid,"Islem basarisiz."); }
stock HouseBuy(playerid,s)
{
    if(gHouse[s][H_OWNER] || HouseNear(playerid)!=s || !gBankReady[playerid]) return HouseNotice(playerid,"Ev satilik degil.");
    if(!InvSQL("START TRANSACTION"))return HouseNotice(playerid,"Veritabani mesgul.");
    new cash,bank,query[256],price=gHouse[s][H_PRICE];
    if(!MarketWallet(playerid,cash,bank) || bank<price) return HouseRollback(playerid);
    mysql_format(gDB,query,sizeof query,"UPDATE houses SET owner_id=%d,locked=1,tax_next_at=UNIX_TIMESTAMP()+86400 WHERE id=%d AND owner_id IS NULL AND enabled=1 AND price=%d",gCharId[playerid],gHouse[s][H_ID],price);
    if(!InvSQL(query,1) || !MarketWriteWallet(playerid,cash,bank-price) || !GovernmentPost(playerid,price,"house_sale",gHouse[s][H_ID]) || !InvSQL("COMMIT")) return HouseRollback(playerid);
    gHouse[s][H_OWNER]=gCharId[playerid];gHouse[s][H_LOCK]=1;format(gHouseOwnerName[s],25,"%s",gCharName[playerid]);HouseRefreshLabel(s);MarketWalletHUD(playerid,cash,bank-price);HouseSnapshot(playerid);return HouseNotice(playerid,"Ev satin alindi.");
}
stock HouseRentRollback(playerid)
{
    InvSQL("ROLLBACK");return InvNotice(playerid,"Kiralama basarisiz. Bakiye ve ev durumunu kontrol edin.");
}
stock HouseRent(playerid,s,landlord,price)
{
    new owner=gCharId[landlord],until=gettime()+2592000;
    if(BillingRestricted(1,gHouse[s][H_ID],owner)||!HouseOwner(landlord,s)||price<1||price!=gHouse[s][H_RENT]||gHouse[s][H_UNTIL]>gettime()||!AdminIdle(playerid)||!AdminIdle(landlord)||!InvNearPlayer(landlord,playerid)||HouseNear(playerid)!=s||HouseNear(landlord)!=s||!gBankReady[playerid]||!gBankReady[landlord])
        return InvNotice(playerid,"Kira teklifi artik gecerli degil.");
    if(!InvSQL("START TRANSACTION"))return InvNotice(playerid,"Veritabani mesgul.");
    new cash,bank,ownerCash,ownerBank,query[360],count=HouseKeyCount(gCharId[playerid]);
    if(count<0||count>=HOUSE_KEY_LIMIT){InvSQL("ROLLBACK");return InvNotice(playerid,"Anahtar kapasiteniz dolu (5).");}
    if(!MarketWallet(playerid,cash,bank)||bank<price||!MarketWallet(landlord,ownerCash,ownerBank))return HouseRentRollback(playerid);
    mysql_format(gDB,query,sizeof query,"UPDATE houses SET tenant_id=%d,rent_until=%d,rent_daily=%d,rent_next_at=%d WHERE id=%d AND owner_id=%d AND rent=%d AND rent_until<=%d AND enabled=1",gCharId[playerid],until,price,gettime()+86400,gHouse[s][H_ID],owner,price,gettime());
    if(!InvSQL(query,1))return HouseRentRollback(playerid);
    mysql_format(gDB,query,sizeof query,"DELETE FROM house_key_items WHERE house_id=%d",gHouse[s][H_ID]);
    if(!InvSQL(query))return HouseRentRollback(playerid);
    mysql_format(gDB,query,sizeof query,"INSERT INTO house_key_items(house_id,character_id) VALUES(%d,%d)",gHouse[s][H_ID],gCharId[playerid]);
    if(!InvSQL(query,1)||!InvSQL("COMMIT"))return HouseRentRollback(playerid);
    gHouse[s][H_TENANT]=gCharId[playerid];gHouse[s][H_UNTIL]=until;format(gHouseTenantName[s],25,"%s",gCharName[playerid]);HouseRefreshLabel(s);
    MarketWalletHUD(playerid,cash,bank);MarketWalletHUD(landlord,ownerCash,ownerBank);
    SendClientMessage(landlord,COLOR_INFO,"Savana | Ev #%d, %s karakterine 30 gunlugune gunluk $%d karsiliginda kiralandi.",gHouse[s][H_ID],gCharName[playerid],price);
    return InvNotice(playerid,"Ev 30 gunlugune kiralandi. Kiraci erisim yetkiniz aktif.");
}
stock HouseOffer(playerid,s,target)
{
    if(s<0||HouseNear(playerid)!=s||!HouseOwner(playerid,s)||!InvCanOpen(playerid)||!InvNearPlayer(playerid,target)||HouseNear(target)!=s||!AdminIdle(target)||!gBankReady[target]||!gBankReady[playerid])
        return InvNotice(playerid,"Ev sahibi ve uygun yakin oyuncu gerekli.");
    if(BillingRestricted(1,gHouse[s][H_ID],gCharId[playerid])||gHouse[s][H_RENT]<1||gHouse[s][H_UNTIL]>gettime())return InvNotice(playerid,"Kira fiyatini ayarlayin. Evde aktif kiraci olmamali.");
    if(gHouseOfferUntil[target]>gettime())return InvNotice(playerid,"Oyuncunun bekleyen kira teklifi var.");
    if(gCefOpen[playerid]&&gCefMode[playerid]==7)SavanaCefClose(playerid);
    if(!AdminIdle(playerid))return InvNotice(playerid,"Once acik islemleri kapatin.");
    gHouseOfferId[target]=gHouse[s][H_ID];gHouseOfferOwner[target]=playerid;gHouseOfferOwnerGen[target]=gGeneration[playerid];gHouseOfferOwnerChar[target]=gCharId[playerid];gHouseOfferTargetChar[target]=gCharId[target];gHouseOfferPrice[target]=gHouse[s][H_RENT];gHouseOfferUntil[target]=gettime()+HOUSE_OFFER_SECONDS;
    SendClientMessage(target,COLOR_INFO,"Savana | %s, Ev #%d icin 30 gunluk, gunluk $%d kira teklif etti. /kirakabul veya /kirareddet (30 sn).",gCharName[playerid],gHouse[s][H_ID],gHouse[s][H_RENT]);
    return InvNotice(playerid,"Kira teklifi gonderildi. Oyuncunun onayi bekleniyor.");
}
stock HouseRentalCommand(playerid,const cmdtext[])
{
    new cursor,cmd[24],arg[24];
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/evkirala",true))
    {
        if(!AdminArg(cmdtext,cursor,arg,sizeof arg)||!AdminEnd(cmdtext,cursor))return InvNotice(playerid,"Kullanim: /evkirala oyuncuID");
        return HouseOffer(playerid,HouseLocation(playerid),AdminNumber(arg,MAX_PLAYERS-1));
    }
    new bool:accept=!strcmp(cmd,"/kirakabul",true);
    if(!accept&&strcmp(cmd,"/kirareddet",true))return 0;
    if(!AdminEnd(cmdtext,cursor))return InvNotice(playerid,"Gecersiz komut.");
    if(gHouseOfferUntil[playerid]<=gettime()||gHouseOfferTargetChar[playerid]!=gCharId[playerid]){HouseOfferReset(playerid);return InvNotice(playerid,"Gecerli kira teklifi yok.");}
    new landlord=gHouseOfferOwner[playerid],s=HouseFind(gHouseOfferId[playerid]),price=gHouseOfferPrice[playerid],generation=gHouseOfferOwnerGen[playerid],owner=gHouseOfferOwnerChar[playerid];
    HouseOfferReset(playerid);
    if(!AdminTarget(landlord)||gGeneration[landlord]!=generation||gCharId[landlord]!=owner||s<0)return InvNotice(playerid,"Kira teklifi artik gecerli degil.");
    if(!accept){SendClientMessage(landlord,COLOR_INFO,"Savana | Kira teklifi reddedildi.");return InvNotice(playerid,"Kira teklifi reddedildi.");}
    return HouseRent(playerid,s,landlord,price);
}
stock HouseKeyResetAbort(playerid){InvSQL("ROLLBACK");HouseSnapshot(playerid);return HouseNotice(playerid,"Kilit sifirlanamadi.");}
stock HouseAction(playerid,action,value)
{
    new s=HouseModalSlot(playerid),query[512];
    if(s<0)return SavanaCefClose(playerid);
    if(action==15)return BincoHouse(playerid,s);
    if(action==1)
    {
        if(gHouse[s][H_OWNER])
        {
            HouseSnapshot(playerid);
            return HouseNotice(playerid,"Ev satilik degil.");
        }
        return HouseBuy(playerid,s);
    }
    if(action==2)return HouseOffer(playerid,s,value);
    if(action==3)
    {
        if(GetPlayerVirtualWorld(playerid)==HOUSE_WORLD+gHouse[s][H_ID])
        {
            if(!HouseExitNear(playerid,s))return HouseNotice(playerid,"Cikmak icin evin kapisina yaklasin.");
            return HouseMove(playerid,s,false);
        }
        if(gHouse[s][H_LOCK] || !gHouse[s][H_OWNER]){HouseSnapshot(playerid);return HouseNotice(playerid,"Kapi kilitli veya ev satilik.");}
        return HouseMove(playerid,s,true);
    }
    if(action==4)
    {
        if(!HouseAccess(playerid,s))return HouseNotice(playerid,"Anahtar veya kiraci yetkisi gerekli.");
        new locked=!gHouse[s][H_LOCK];
        mysql_format(gDB,query,sizeof query,"UPDATE houses SET locked=%d WHERE id=%d AND locked=%d",locked,gHouse[s][H_ID],gHouse[s][H_LOCK]);
        if(!InvSQL(query,1))return HouseNotice(playerid,"Kilit degistirilemedi.");
        gHouse[s][H_LOCK]=locked;HouseRefreshLabel(s);
        if(HouseOwner(playerid,s))RPChatSend(playerid,RP_ME,locked ? "Evinin kapısını anahtarıyla kilitler." : "Evinin kapısının kilidini anahtarıyla açar.",true);
        else RPChatSend(playerid,RP_ME,locked ? "Kiraladığı evin kapısını anahtarıyla kilitler." : "Kiraladığı evin kapısının kilidini anahtarıyla açar.",true);
        HouseSnapshot(playerid);return HouseNotice(playerid,locked ? "Kapi kilitlendi." : "Kapi kilidi acildi.");
    }
    if(!HouseOwner(playerid,s))return HouseNotice(playerid,"Ev sahibi gerekli.");
    if(action==18)
    {
        if(GetPlayerVirtualWorld(playerid)!=HOUSE_WORLD+gHouse[s][H_ID])return HouseNotice(playerid,"Anahtarlar yalnizca evin icinde yenilenebilir.");
        if(!InvSQL("START TRANSACTION"))return HouseNotice(playerid,"Veritabani mesgul.");
        mysql_format(gDB,query,sizeof query,"DELETE FROM house_key_items WHERE house_id=%d",gHouse[s][H_ID]);
        if(!InvSQL(query))return HouseKeyResetAbort(playerid);
        mysql_format(gDB,query,sizeof query,"DELETE FROM house_keys WHERE house_id=%d",gHouse[s][H_ID]);
        if(!InvSQL(query))return HouseKeyResetAbort(playerid);
        mysql_format(gDB,query,sizeof query,"INSERT INTO house_key_items(house_id,character_id) SELECT id,tenant_id FROM houses WHERE id=%d AND tenant_id IS NOT NULL AND tenant_id>0 AND rent_until>UNIX_TIMESTAMP()",gHouse[s][H_ID]);
        if(!InvSQL(query)||!InvSQL("COMMIT"))return HouseKeyResetAbort(playerid);
        for(new p,limit=PlayerSlotLimit();p<limit;p++)if(IsPlayerConnected(p)&&gInvState[p]==INV_OPEN)SavanaCefSnapshot(p);
        HouseSnapshot(playerid);return HouseNotice(playerid,"Kilit anahtarlari yenilendi. Aktif kiraciya yeni anahtar verildi.");
    }
    if(action==17)return HouseNotice(playerid,"Varsayilan kapi ayari kaldirildi.");
    if(action==16)
    {
        new p=gHouse[s][H_PRESET]-1;
        if(GetPlayerVirtualWorld(playerid)!=HOUSE_WORLD+gHouse[s][H_ID]||GetPlayerInterior(playerid)!=gHouseInteriorId[p])return HouseNotice(playerid,"Kapı ayarı yalnızca evin içinde yapılır.");
        new Float:x,Float:y,Float:z,Float:a;
        GetPlayerPos(playerid,x,y,z);GetPlayerFacingAngle(playerid,a);
        if(!HousePositionCoordinates(GetPlayerVirtualWorld(playerid),x,y,z))return HouseNotice(playerid,"Evin icindeki gecerli bir zeminde durun.");
        mysql_format(gDB,query,sizeof query,"UPDATE houses SET entry_custom=1,entry_x=%f,entry_y=%f,entry_z=%f,entry_a=%f WHERE id=%d AND owner_id=%d AND preset=%d",x,y,z,a,gHouse[s][H_ID],gCharId[playerid],gHouse[s][H_PRESET]);
        if(!InvSQL(query))return HouseNotice(playerid,"Kapi konumu kaydedilemedi.");
        mysql_format(gDB,query,sizeof query,"SELECT entry_custom,entry_x,entry_y,entry_z,entry_a FROM houses WHERE id=%d AND owner_id=%d AND preset=%d",gHouse[s][H_ID],gCharId[playerid],gHouse[s][H_PRESET]);
        new Cache:r=mysql_query(gDB,query);
        if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)||cache_num_rows()!=1){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return HouseNotice(playerid,"Kapi kaydi dogrulanamadi.");}
        cache_get_value_name_int(0,"entry_custom",gHouse[s][H_ENTRY_CUSTOM]);
        cache_get_value_name_float(0,"entry_x",gHouse[s][H_ENTRY_X]);cache_get_value_name_float(0,"entry_y",gHouse[s][H_ENTRY_Y]);cache_get_value_name_float(0,"entry_z",gHouse[s][H_ENTRY_Z]);cache_get_value_name_float(0,"entry_a",gHouse[s][H_ENTRY_A]);cache_delete(r);
        if(gHouse[s][H_ENTRY_CUSTOM]!=1)return HouseNotice(playerid,"Kapi kaydi dogrulanamadi.");
        printf("[SAVANA][HOUSE DOOR] id=%d custom=%d xyz=%.3f %.3f %.3f",gHouse[s][H_ID],gHouse[s][H_ENTRY_CUSTOM],gHouse[s][H_ENTRY_X],gHouse[s][H_ENTRY_Y],gHouse[s][H_ENTRY_Z]);
        HouseSnapshot(playerid);return HouseNotice(playerid,"Kapi giris ve cikis konumu kaydedildi.");
    }
    if(action==11)return HousePark(playerid,s);
    if(action==14)return HouseNotice(playerid,"Ev anahtari sadece aktif kiraciya verilir.");
    if(action==8)return HouseSell(playerid,s);
    if(action==9 || action==10)return HouseNotice(playerid,"Ev icinde envanteri acin.");
    if(action==5 && GetPlayerVirtualWorld(playerid)!=HOUSE_WORLD+gHouse[s][H_ID])return HouseNotice(playerid,"Kira ayari sadece evin icinde yapilir.");
    if(action==5 && value>=0 && value<=BANK_MAX)
    {
        mysql_format(gDB,query,sizeof query,"UPDATE houses SET rent=%d WHERE id=%d AND owner_id=%d",value,gHouse[s][H_ID],gCharId[playerid]);
        if(!InvSQL(query))return HouseNotice(playerid,"Kira degistirilemedi.");
        gHouse[s][H_RENT]=value;HouseRefreshLabel(s);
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
    else if(!strcmp(cmd,"/evsahip",true))op=8;
    else if(!strcmp(cmd,"/evkilit",true))op=9;
    else if(!strcmp(cmd,"/evduzenle",true))op=10;
    else if(!strcmp(cmd,"/evgaraj",true))op=11;
    else return 0;
    if(AdminLevel(playerid)<ADMIN_OWNER || !AdminIdle(playerid))return AdminNotice(playerid,"Yonetici yetkisi ve kapali menuler gerekli.");
    if(op==2){for(new i;i<gHouseCount;i++)SendClientMessage(playerid,COLOR_INFO,"Ev ID %d | Mulk #%d | $%d | Sahip %d",gHouse[i][H_ID],gHouse[i][H_ADDRESS],gHouse[i][H_PRICE],gHouse[i][H_OWNER]);return 1;}
    if(!AdminArg(cmdtext,cursor,arg,sizeof arg)) return AdminNotice(playerid,"Ev ID veya fiyat girin.");
    new id=AdminNumber(arg,1000000),s=HouseFind(id),query[512];
    if(op==1)
    {
        if(id<1||gHouseCount>=HOUSE_MAX||HouseNear(playerid)>=0||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT)return AdminNotice(playerid,"Gecersiz fiyat veya konum.");
        new Float:x,Float:y,Float:z,Float:a;GetPlayerPos(playerid,x,y,z);GetPlayerFacingAngle(playerid,a);
        if(!PositionValid(x,y,z,a,0,0))return AdminNotice(playerid,"Konum gecersiz.");
        mysql_format(gDB,query,sizeof query,"INSERT INTO houses(x,y,z,angle,price) VALUES(%f,%f,%f,%f,%d)",x,y,z,a,id);
        if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"DB mesgul.");
        new Cache:created=mysql_query(gDB,query),houseid;
        if(created!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_affected_rows()==1)houseid=cache_insert_id();
        if(created!=MYSQL_INVALID_CACHE)cache_delete(created);
        new code=houseid?AddressAllocate(ADDRESS_HOUSE,houseid):0;
        if(!code||!AdminAudit(playerid,playerid,"evolustur",id)||!InvSQL("COMMIT"))return AdminRollback(playerid,"Ev olusturulamadi veya mulk numarasi kalmadi.");
        AddressCommitted(code,ADDRESS_HOUSE,houseid);HouseStart();
        SendClientMessage(playerid,COLOR_INFO,"Savana | Ev ID %d | Mulk #%d",houseid,code);return 1;
    }
    if(s<0)return AdminNotice(playerid,"Ev bulunamadi.");
    if(op==11)return HouseGarageSetup(playerid,s);
    if(op==3)return AdminMove(playerid,playerid,gHouse[s][H_X],gHouse[s][H_Y],gHouse[s][H_Z],gHouse[s][H_A],"evgit");
    if(op==10){SendClientMessage(playerid,COLOR_INFO,"Ev #%d | /evfiyat ID fiyat | /evinterior ID 1-3 | /evsahip ID oyuncuID | /evkilit ID 0-1",id);return 1;}
    if(op==5){SendClientMessage(playerid,COLOR_INFO,"Ev #%d | Fiyat %d | Sahip %d | Interior %d",id,gHouse[s][H_PRICE],gHouse[s][H_OWNER],gHouse[s][H_PRESET]);return 1;}
    if(op==7)
    {
        if(gHouse[s][H_OWNER]||!ArmoryEmpty(1,id))return AdminNotice(playerid,"Sahipli veya dolu ev silinemez.");
        mysql_format(gDB,query,sizeof query,"UPDATE houses SET enabled=0 WHERE id=%d AND owner_id IS NULL",id);
    }
    else
    {
        if(!AdminArg(cmdtext,cursor,arg2,sizeof arg2)||!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"ID ve deger girin.");
        new amount=AdminNumber(arg2,op==4 ? BANK_MAX : (op==8 ? MAX_PLAYERS-1 : (op==9 ? 1 : 3)));
        if(amount<0 || ((op==4||op==6)&&amount==0))return AdminNotice(playerid,"Gecersiz deger.");
        if(op==6 && gHouse[s][H_OWNER])return AdminNotice(playerid,"Sahipli evin interioru degistirilemez.");
        if(op==4)mysql_format(gDB,query,sizeof query,"UPDATE houses SET price=%d WHERE id=%d",amount,id);
        else if(op==9)mysql_format(gDB,query,sizeof query,"UPDATE houses SET locked=%d WHERE id=%d",amount,id);
        else if(op==8)
        {
            if(gHouse[s][H_OWNER]||!AdminTarget(amount))return AdminNotice(playerid,"Sahipsiz ev ve aktif karakter gerekli.");
            mysql_format(gDB,query,sizeof query,"UPDATE houses SET owner_id=%d,locked=1,tax_next_at=UNIX_TIMESTAMP()+86400 WHERE id=%d AND owner_id IS NULL",gCharId[amount],id);
        }
        else mysql_format(gDB,query,sizeof query,"UPDATE houses SET preset=%d,entry_custom=0 WHERE id=%d",amount,id);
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
    if(!HouseAccess(playerid,s)||HouseLocation(playerid)!=s||GetPlayerVirtualWorld(playerid)!=HOUSE_WORLD+gHouse[s][H_ID]||item<0||item>=3||amount<1||amount>100)return HouseNotice(playerid,"Ev icinde ve gecerli miktar gerekli.");
    if(!InvSQL("START TRANSACTION"))return HouseNotice(playerid,"Veritabani mesgul.");
    new qty[3],query[256];
    if(!HouseStorageRead(s,qty)||!InvSeedSync(playerid)||!InvReadRows(playerid,true))return InvStorageResult(playerid,false,"Depo islemi basarisiz.");
    new delta=put ? amount : -amount;
    if(qty[item]+delta<0||qty[item]+delta>100||gInvQuantity[playerid][item]-delta<0||gInvQuantity[playerid][item]-delta>100||(!put && InvWeight(playerid)+amount*gInvGrams[item]>INV_CAPACITY))return InvStorageResult(playerid,false,"Depo islemi basarisiz.");
    mysql_format(gDB,query,sizeof query,"INSERT INTO house_storage(house_id,item_id,quantity) VALUES(%d,%d,%d) ON DUPLICATE KEY UPDATE quantity=VALUES(quantity)",gHouse[s][H_ID],item+1,qty[item]+delta);
    if(!InvSQL(query)||!InvAdjust(playerid,item,-delta)||!InvSQL("COMMIT"))return InvStorageResult(playerid,false,"Depo islemi basarisiz.");
    // Refresh every open view of this shared storage only after commit.
    for(new i,limit=PlayerSlotLimit();i<limit;i++)
        if(i!=playerid&&gInvState[i]==INV_OPEN&&gInvStorageKind[i]==1&&gInvStorageId[i]==gHouse[s][H_ID]&&IsPlayerConnected(i))SavanaCefSnapshot(i);
    return InvStorageResult(playerid,true,"Depo islemi tamamlandi.");
}
stock HouseSell(playerid,s)
{
    if(BillingRestricted(1,gHouse[s][H_ID],gCharId[playerid])||HouseNear(playerid)!=s || gHouse[s][H_UNTIL]>gettime() || !gBankReady[playerid])return HouseNotice(playerid,"Kiraci olmayan evin disinda olun.");
    if(!InvSQL("START TRANSACTION"))return HouseNotice(playerid,"Veritabani mesgul.");
    new qty[3],cash,bank,query[256],price=gHouse[s][H_PRICE]/2;
    if(!HouseStorageRead(s,qty)||qty[0]+qty[1]+qty[2]||!ArmoryEmpty(1,gHouse[s][H_ID])||!MarketWallet(playerid,cash,bank)||bank>BANK_MAX-price)return HouseRollback(playerid);
    mysql_format(gDB,query,sizeof query,"UPDATE houses SET owner_id=NULL,tenant_id=NULL,rent_until=0,rent=0,locked=1,rent_daily=0,rent_next_at=0,tax_next_at=0 WHERE id=%d AND owner_id=%d AND rent_until<=%d",gHouse[s][H_ID],gCharId[playerid],gettime());
    if(!InvSQL(query,1))return HouseRollback(playerid);
    mysql_format(gDB,query,sizeof query,"DELETE FROM house_furniture WHERE house_id=%d",gHouse[s][H_ID]);
    if(!InvSQL(query))return HouseRollback(playerid);
    mysql_format(gDB,query,sizeof query,"DELETE FROM house_key_items WHERE house_id=%d",gHouse[s][H_ID]);
    if(!InvSQL(query))return HouseRollback(playerid);
    mysql_format(gDB,query,sizeof query,"DELETE FROM house_keys WHERE house_id=%d",gHouse[s][H_ID]);
    if(!InvSQL(query)||!MarketWriteWallet(playerid,cash,bank+price)||!GovernmentPost(playerid,-price,"house_buyback",gHouse[s][H_ID])||!InvSQL("COMMIT"))return HouseRollback(playerid);
    gHouse[s][H_OWNER]=0;gHouse[s][H_TENANT]=0;gHouse[s][H_UNTIL]=0;gHouse[s][H_RENT]=0;gHouse[s][H_LOCK]=1;
    gHouseOwnerName[s][0]=EOS;gHouseTenantName[s][0]=EOS;HouseRefreshLabel(s);MarketWalletHUD(playerid,cash,bank+price);HouseSnapshot(playerid);return HouseNotice(playerid,"Ev devlete satildi.");
}

stock HousePositionCoordinates(world,Float:x,Float:y,Float:z)
{
    new s=HouseWorldSlot(world);
    if(s<0)return 0;
    new p=gHouse[s][H_PRESET]-1;
    return (floatabs(x-gHouseInterior[p][0])<35.0 && floatabs(y-gHouseInterior[p][1])<35.0 && floatabs(z-gHouseInterior[p][2])<8.0) ? 1 : 0;
}

stock HouseGarageRead(s,&Float:x,&Float:y,&Float:z,&Float:a)
{
    new query[160];mysql_format(gDB,query,sizeof query,"SELECT x,y,z,angle FROM house_garages WHERE house_id=%d",gHouse[s][H_ID]);
    new Cache:r=mysql_query(gDB,query);
    new bool:ok=r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1;
    if(ok){cache_get_value_name_float(0,"x",x);cache_get_value_name_float(0,"y",y);cache_get_value_name_float(0,"z",z);cache_get_value_name_float(0,"angle",a);}
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    return ok ? 1 : 0;
}
stock HouseGarageExists(s)
{
    new Float:x,Float:y,Float:z,Float:a;return HouseGarageRead(s,x,y,z,a);
}
stock HouseGarageSetup(playerid,s)
{
    if(GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0||!IsPlayerInRangeOfPoint(playerid,20.0,gHouse[s][H_X],gHouse[s][H_Y],gHouse[s][H_Z]))return AdminNotice(playerid,"Evin 20 metre yakininda dis dunyada olun.");
    new Float:x,Float:y,Float:z,Float:a,query[320];GetPlayerPos(playerid,x,y,z);GetPlayerFacingAngle(playerid,a);
    if(!VehiclePositionValid(x,y,z,a))return AdminNotice(playerid,"Konum gecersiz.");
    mysql_format(gDB,query,sizeof query,"INSERT INTO house_garages(house_id,x,y,z,angle) VALUES(%d,%f,%f,%f,%f) ON DUPLICATE KEY UPDATE x=VALUES(x),y=VALUES(y),z=VALUES(z),angle=VALUES(angle)",gHouse[s][H_ID],x,y,z,a);
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"DB mesgul.");
    if(!InvSQL(query)||!AdminAudit(playerid,playerid,"evgaraj",gHouse[s][H_ID])||!InvSQL("COMMIT"))return AdminRollback(playerid,"Garaj kaydedilemedi.");
    return AdminNotice(playerid,"Garaj park noktasi kaydedildi.");
}
stock HousePark(playerid,s)
{
    new Float:x,Float:y,Float:z,Float:a;
    if(HouseNear(playerid)!=s||!HouseGarageRead(s,x,y,z,a))return HouseNotice(playerid,"Ev disinda tanimli garaj gerekli.");
    new slot=-1,Float:best=10.0;
    for(new i;i<VEH_LIMIT;i++)
    {
        if(!gVehicles[i][V_DB]||gVehicles[i][V_OWNER]!=gCharId[playerid]||!IsValidVehicle(gVehicles[i][V_ID]))continue;
        new Float:vx,Float:vy,Float:vz;GetVehiclePos(gVehicles[i][V_ID],vx,vy,vz);
        new Float:d=GetPlayerDistanceFromPoint(playerid,vx,vy,vz);
        if(d<best){best=d;slot=i;}
    }
    if(slot<0)return HouseNotice(playerid,"10 metre yakininda size ait arac gerekli.");
    new vid=gVehicles[slot][V_ID];
    if(GetVehicleVirtualWorld(vid)!=0)return HouseNotice(playerid,"Arac dis dunyada olmali.");
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(IsPlayerConnected(i)&&IsPlayerInVehicle(i,vid))return HouseNotice(playerid,"Arac bos olmali.");
    for(new i;i<VEH_LIMIT;i++)if(i!=slot&&gVehicles[i][V_DB]&&IsValidVehicle(gVehicles[i][V_ID]))
    {
        new Float:vx,Float:vy,Float:vz;GetVehiclePos(gVehicles[i][V_ID],vx,vy,vz);
        if(floatabs(vx-x)<3.0&&floatabs(vy-y)<3.0&&floatabs(vz-z)<2.0)return HouseNotice(playerid,"Park yeri dolu.");
    }
    SetVehiclePos(vid,x,y,z);SetVehicleZAngle(vid,a);VehicleCapture(slot,false);VehicleSave(slot);
    return HouseNotice(playerid,"Arac park edildi.");
}
/* One contextual storage at a time. Authorized house storage, keyed vehicle storage. */
stock InvStorageContext(playerid,&kind,&id)
{
    kind=0;id=0;
    if(!InvCanOpen(playerid))return -1;
    if(HospitalDepotNear(playerid)){kind=3;id=1;return 0;}
    new world=GetPlayerVirtualWorld(playerid),s=HouseWorldSlot(world);
    if(s>=0)
    {
        if(HouseLocation(playerid)==s && HouseAccess(playerid,s)){kind=1;id=gHouse[s][H_ID];return s;}
        return -1;
    }
    if(world!=0 || GetPlayerInterior(playerid)!=0)return -1;
    for(new n;n<gOpenTrunkCount;n++)
    {
        new i=gOpenTrunks[n];
        if(gVehicles[i][V_ENGINE])continue;
        if(VehicleTrunkNear(playerid,i)&&VehicleHasKey(playerid,i)){kind=2;id=gVehicles[i][V_DB];return i;}
    }
    return -1;
}
stock InvStorageRead(playerid,&kind,&id,qty[])
{
    new s=InvStorageContext(playerid,kind,id);
    if(s<0)return 0;
    if(kind==3)
    {
        for(new i;i<INV_ITEMS;i++)qty[i]=0;
        qty[_:INV_BANDAGE]=100;qty[_:INV_MEDBAG]=100;qty[_:INV_PEPPER]=100;
        return 1;
    }
    if(kind==1 && HouseStorageRead(s,qty))return 1;
    if(kind==2 && VehicleTrunkRead(s,qty,false))return 1;
    kind=0;id=0;return -1;
}
stock InvStorageTick(playerid)
{
    if(gInvState[playerid]!=INV_OPEN || !gCefOpen[playerid] || !gCefPage[playerid] || gCefMode[playerid]!=1)return 1;
    new kind,id;InvStorageContext(playerid,kind,id);
    if(kind!=gInvStorageKind[playerid]||id!=gInvStorageId[playerid])SavanaCefSnapshot(playerid);
    return 1;
}
stock InvStorageTransfer(playerid,kind,id,item,amount,direction)
{
    if(gInvState[playerid]!=INV_OPEN || !InvCanOpen(playerid))return InvClose(playerid);
    if(kind==3)return HospitalDepotTransfer(playerid,id,item,amount,direction);
    if(gItemAnimTimer[playerid] || (!InvCanTransfer(item)&&!ArmoryCanMove(item)) || amount<1 || amount>100 || (direction!=1&&direction!=2))return InvNotice(playerid,"Gecersiz depo islemi.");
    new currentKind,currentId,s=InvStorageContext(playerid,currentKind,currentId);
    if(s<0 || kind!=currentKind || id!=currentId || kind!=gInvStorageKind[playerid] || id!=gInvStorageId[playerid])
    {SavanaCefSnapshot(playerid);return InvNotice(playerid,"Depoya veya acik bagaja erisim yok.");}
    if(ArmoryCanMove(item))return ArmoryMove(playerid,kind,id,s,item,amount,direction);
    if(kind==1)return HouseStorage(playerid,s,direction==1,item,amount);
    if(kind==2)return VehicleTrunkMove(playerid,s,item,amount,direction);
    return 1;
}

// Five shared inventory slots; expired leases never count.
stock HouseKeyCount(characterid)
{
    new query[400];mysql_format(gDB,query,sizeof query,"SELECT (SELECT COUNT(*) FROM house_key_items k JOIN houses h ON h.id=k.house_id WHERE k.character_id=%d AND h.enabled=1 AND h.tenant_id=k.character_id AND h.rent_until>UNIX_TIMESTAMP())+(SELECT COUNT(*) FROM vehicle_key_items WHERE character_id=%d) AS total",characterid,characterid);
    new Cache:r=mysql_query(gDB,query),count=-1;
    if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1)cache_get_value_name_int(0,"total",count);
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    return count;
}
stock HouseInventoryKeys(playerid,data[],size)
{
    new query[480],entry[120];
    mysql_format(gDB,query,sizeof query,"SELECT -k.id AS id,k.house_id AS house,0 AS vehicle,0 AS plate FROM house_key_items k JOIN houses h ON h.id=k.house_id WHERE k.character_id=%d AND h.enabled=1 AND h.tenant_id=k.character_id AND h.rent_until>UNIX_TIMESTAMP() UNION ALL SELECT k.id,0,k.vehicle_id,COALESCE(p.plate_number,0) FROM vehicle_key_items k LEFT JOIN vehicle_plates p ON p.vehicle_id=k.vehicle_id WHERE k.character_id=%d ORDER BY id LIMIT 40",gCharId[playerid],gCharId[playerid]);
    new Cache:r=mysql_query(gDB,query);
    strcat(data,",\"keys\":[",size);
    if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0)for(new i;i<cache_num_rows();i++)
    {
        new id,house,vehicle,plate;cache_get_value_name_int(i,"id",id);cache_get_value_name_int(i,"house",house);cache_get_value_name_int(i,"vehicle",vehicle);cache_get_value_name_int(i,"plate",plate);
        format(entry,sizeof entry,"%s{\"id\":%d,\"house\":%d,\"vehicle\":%d,\"plate\":%d}",i?",":"",id,house,vehicle,plate);strcat(data,entry,size);
    }
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    strcat(data,"]",size);return 1;
}
stock VehicleDuplicateKey(playerid,slot)
{
    if(gVehicles[slot][V_OWNER]!=gCharId[playerid]||!gBankReady[playerid])return VehicleNotice(playerid,"Arac sahibi gerekli.");
    if(!InvSQL("START TRANSACTION"))return VehicleNotice(playerid,"Veritabani mesgul.");
    new count=HouseKeyCount(gCharId[playerid]),cash,bank,query[240];
    if(count<0||count>=HOUSE_KEY_LIMIT||!MarketWallet(playerid,cash,bank)||cash<HOUSE_KEY_PRICE)return VehicleAbort(playerid,"Anahtar kapasitesi veya $200 nakit yetersiz.");
    mysql_format(gDB,query,sizeof query,"INSERT INTO vehicle_key_items(vehicle_id,character_id) SELECT id,%d FROM character_vehicles WHERE id=%d AND owner_character_id=%d",gCharId[playerid],gVehicles[slot][V_DB],gCharId[playerid]);
    if(!InvSQL(query,1)||!MarketWriteWallet(playerid,cash-HOUSE_KEY_PRICE,bank)||!InvSQL("COMMIT"))return VehicleAbort(playerid,"Anahtar olusturulamadi.");
    MarketWalletHUD(playerid,cash-HOUSE_KEY_PRICE,bank);VehicleSnapshot(playerid);return VehicleNotice(playerid,"Arac anahtari envantere eklendi. $200 nakit odendi.");
}
stock VehicleKeyTransfer(playerid,id,target)
{
    if(gInvState[playerid]!=INV_OPEN||!InvCanOpen(playerid))return InvClose(playerid);
    if(id<1||gItemAnimTimer[playerid]||!InvNearPlayer(playerid,target)||(gInvState[target]!=INV_CLOSED&&gInvState[target]!=INV_OPEN))return InvNotice(playerid,"Yakin ve uygun oyuncu gerekli.");
    if(!InvSQL("START TRANSACTION"))return InvNotice(playerid,"Veritabani mesgul.");
    new count=HouseKeyCount(gCharId[target]),query[320];
    if(count<0||count>=HOUSE_KEY_LIMIT)return InvStorageResult(playerid,false,"Hedef oyuncunun anahtar alani dolu.");
    mysql_format(gDB,query,sizeof query,"UPDATE vehicle_key_items SET character_id=%d WHERE id=%d AND character_id=%d",gCharId[target],id,gCharId[playerid]);
    if(!InvSQL(query,1)||!InvSQL("COMMIT"))return InvStorageResult(playerid,false,"Anahtar verilemedi.");
    if(gInvState[target]==INV_OPEN)SavanaCefSnapshot(target);
    SendClientMessage(target,COLOR_INFO,"Savana | Arac anahtari aldiniz.");
    SavanaCefSnapshot(playerid);return InvNotice(playerid,"Arac anahtari oyuncuya verildi.");
}
