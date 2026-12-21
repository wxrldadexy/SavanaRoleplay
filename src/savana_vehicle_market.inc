// Persistent classified listings and four display bays per physical market.
#define SALE_MARKET_MAX (16)
#define SALE_LIST_PRICE (150)
new gSalePrice[VEH_LIMIT],gSaleUntil[VEH_LIMIT],gSaleMarket[VEH_LIMIT],gSaleBay[VEH_LIMIT];
new Text3D:gSaleLabel[VEH_LIMIT];
new gSaleSiteId[SALE_MARKET_MAX],gSaleSitePickup[SALE_MARKET_MAX];
new Text3D:gSaleSiteLabel[SALE_MARKET_MAX],Text3D:gSaleBayLabel[SALE_MARKET_MAX][4];
new Float:gSaleSite[SALE_MARKET_MAX][4],gSaleSites,gSaleTimer;
new gSaleOffer[MAX_PLAYERS],gSaleOfferSeller[MAX_PLAYERS],gSaleOfferGen[MAX_PLAYERS],gSaleOfferBuyerGen[MAX_PLAYERS],gSaleOfferTime[MAX_PLAYERS],gSaleOfferPrice[MAX_PLAYERS];
stock bool:VehicleMarketDisplay(slot){return slot>=0&&slot<VEH_LIMIT&&gSaleMarket[slot]>0&&gSaleUntil[slot]>gettime();}
stock SaleSiteFind(id){for(new i;i<gSaleSites;i++)if(gSaleSiteId[i]==id)return i;return -1;}
stock SaleLoadSites()
{
    for(new i;i<gSaleSites;i++){DestroyPickup(gSaleSitePickup[i]);Delete3DTextLabel(gSaleSiteLabel[i]);for(new b;b<4;b++)Delete3DTextLabel(gSaleBayLabel[i][b]);}
    gSaleSites=0;
    new Cache:r=mysql_query(gDB,"SELECT * FROM vehicle_market_sites ORDER BY id LIMIT 16");
    if(r==MYSQL_INVALID_CACHE)return 0;
    for(new i;i<cache_num_rows();i++)
    {
        cache_get_value_name_int(i,"id",gSaleSiteId[i]);cache_get_value_name_float(i,"x",gSaleSite[i][0]);cache_get_value_name_float(i,"y",gSaleSite[i][1]);cache_get_value_name_float(i,"z",gSaleSite[i][2]);cache_get_value_name_float(i,"heading",gSaleSite[i][3]);gSaleSites++;
        new line[128];format(line,sizeof line,"Savana Auto Market #%d\n4 sergi alani | Telefon > Auto Market",gSaleSiteId[i]);
        gSaleSitePickup[i]=CreatePickup(1239,1,gSaleSite[i][0],gSaleSite[i][1],gSaleSite[i][2],0);
        gSaleSiteLabel[i]=Create3DTextLabel(line,0xD0BA80FF,gSaleSite[i][0],gSaleSite[i][1],gSaleSite[i][2]+0.7,20.0,0);
        for(new b;b<4;b++){format(line,sizeof line,"Sergi alani %d",b+1);gSaleBayLabel[i][b]=Create3DTextLabel(line,0xD0BA80FF,gSaleSite[i][0]+floatcos(gSaleSite[i][3],degrees)*(5.0+5.0*b),gSaleSite[i][1]+floatsin(gSaleSite[i][3],degrees)*(5.0+5.0*b),gSaleSite[i][2]+0.2,12.0,0);}
    }
    cache_delete(r);return 1;
}
forward SaleTick();
public SaleTick()
{
    if(!DatabaseReady())return 1;
    InvSQL("DELETE l FROM vehicle_sale_listings l JOIN character_vehicles v ON v.id=l.vehicle_id WHERE l.expires_at<=UNIX_TIMESTAMP() OR l.seller_id<>v.owner_character_id OR v.tax_seized=1 OR v.city_impound=1");
    new Cache:r=mysql_query(gDB,"SELECT vehicle_id,price,expires_at,COALESCE(market_id,0) AS market,COALESCE(bay,0) AS bay FROM vehicle_sale_listings WHERE expires_at>UNIX_TIMESTAMP()");
    if(r==MYSQL_INVALID_CACHE)return 1;
    for(new i;i<VEH_LIMIT;i++){if(gSaleMarket[i]&&gSaleLabel[i]!=Text3D:0xFFFF)Delete3DTextLabel(gSaleLabel[i]);gSaleLabel[i]=Text3D:0xFFFF;gSalePrice[i]=0;gSaleUntil[i]=0;gSaleMarket[i]=0;gSaleBay[i]=0;}
    for(new i;i<cache_num_rows();i++)
    {
        new id;cache_get_value_name_int(i,"vehicle_id",id);new s=VehicleById(id);if(s<0)continue;
        cache_get_value_name_int(i,"price",gSalePrice[s]);cache_get_value_name_int(i,"expires_at",gSaleUntil[s]);cache_get_value_name_int(i,"market",gSaleMarket[s]);cache_get_value_name_int(i,"bay",gSaleBay[s]);
        if(gSaleMarket[s]&&IsValidVehicle(gVehicles[s][V_ID]))
        {
            new line[112];format(line,sizeof line,"%s | SVN%05d\nSATILIK $%d | Alan %d",gVehNames[VehicleCatalogue(gVehicles[s][V_MODEL])],gVehicles[s][V_PLATE],gSalePrice[s],gSaleBay[s]);
            gSaleLabel[s]=Create3DTextLabel(line,0xD0BA80FF,0.0,0.0,0.0,15.0,0);Attach3DTextLabelToVehicle(gSaleLabel[s],gVehicles[s][V_ID],0.0,0.0,1.4);
        }
    }
    cache_delete(r);return 1;
}
stock SaleStart(){if(!SaleLoadSites())return 0;SaleTick();gSaleTimer=SetTimer("SaleTick",30000,true);return gSaleTimer!=0;}
stock SaleStop(){if(gSaleTimer)KillTimer(gSaleTimer);gSaleTimer=0;return 1;}
stock SaleNote(playerid,const message[]){if(gCefMode[playerid]==9&&gCefOpen[playerid])PhoneNotice(playerid,message);SendClientMessage(playerid,COLOR_INFO,"%s",message);return 1;}
stock bool:SalePerson(playerid){return playerid>=0&&playerid<MAX_PLAYERS&&IsPlayerConnected(playerid)&&CharacterReady(playerid)&&!MedicalBlocked(playerid)&&!LawRestricted(playerid)&&!ExamActive(playerid)&&!JobActive(playerid)&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT&&GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0;}
stock bool:SaleCar(s){return s>=0&&!gVehicles[s][V_TAX_SEIZED]&&!gVehicles[s][V_CITY_IMPOUND]&&!gVehicles[s][V_PARKED]&&IsValidVehicle(gVehicles[s][V_ID])&&GetVehicleVirtualWorld(gVehicles[s][V_ID])==0&&VehicleStationary(s)&&!gVehicles[s][V_ENGINE]&&CityEmptyVehicle(s);}
stock SaleList(playerid)
{
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:salestart",CEF_INT(1));
    new Cache:r=mysql_query(gDB,"SELECT l.vehicle_id,c.character_name FROM vehicle_sale_listings l JOIN characters c ON c.id=l.seller_id WHERE l.expires_at>UNIX_TIMESTAMP() ORDER BY l.expires_at DESC LIMIT 100");
    if(r!=MYSQL_INVALID_CACHE)
    {
        for(new i,rows=cache_num_rows();i<rows;i++)
        {
            cache_set_active(r);new id,name[32];cache_get_value_name_int(i,"vehicle_id",id);cache_get_value_name(i,"character_name",name);new s=VehicleById(id);if(s<0||!gSalePrice[s]||gSaleUntil[s]<=gettime())continue;
            new debt=BillingDebt(2,id,gVehicles[s][V_OWNER]);CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:salerow",CEF_INT(id),CEF_STR(gVehNames[VehicleCatalogue(gVehicles[s][V_MODEL])]),CEF_INT(gVehicles[s][V_PLATE]),CEF_INT(gSalePrice[s]),CEF_INT(floatround(gVehicles[s][V_KM])),CEF_INT(floatround(gVehicles[s][V_HP]/10.0)),CEF_INT(gVehicles[s][V_C1]),CEF_INT(debt),CEF_STR(name),CEF_INT(_:(gVehicles[s][V_OWNER]==gCharId[playerid])),CEF_INT(gSaleMarket[s]));
        }
        cache_delete(r);
    }
    new offer=gSaleOfferTime[playerid]>gettime()&&gSaleOfferBuyerGen[playerid]==gGeneration[playerid]?gSaleOffer[playerid]:0;
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:saleoffer",CEF_INT(offer),CEF_INT(gSaleOfferPrice[playerid]));
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:saleend",CEF_INT(1));return 1;
}
stock SalePost(playerid,id,price)
{
    new s=VehicleById(id),cash,bank,q[512];if(s<0||gVehicles[s][V_OWNER]!=gCharId[playerid]||price<100||price>1000000||gVehicles[s][V_CITY_IMPOUND]||gVehicles[s][V_TAX_SEIZED])return SaleNote(playerid,"Gecersiz arac veya fiyat ($100-$1000000).");
    if(gSaleUntil[s]>gettime())return SaleNote(playerid,"Aktif ilan zaten var.");
    if(!InvSQL("START TRANSACTION"))return SaleNote(playerid,"Veritabani mesgul.");
    mysql_format(gDB,q,sizeof q,"DELETE FROM vehicle_sale_listings WHERE vehicle_id=%d AND expires_at<=UNIX_TIMESTAMP()",id);
    if(!InvSQL(q)||!MarketWallet(playerid,cash,bank)||bank<SALE_LIST_PRICE||!MarketWriteWallet(playerid,cash,bank-SALE_LIST_PRICE)){InvSQL("ROLLBACK");return SaleNote(playerid,"Ilan icin bankada $150 gerekli.");}
    mysql_format(gDB,q,sizeof q,"INSERT INTO vehicle_sale_listings(vehicle_id,seller_id,price,expires_at) VALUES(%d,%d,%d,UNIX_TIMESTAMP()+604800)",id,gCharId[playerid],price);
    if(!InvSQL(q,1)||!GovernmentPost(playerid,SALE_LIST_PRICE,"vehicle_listing",id)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return SaleNote(playerid,"Ilan kaydedilemedi.");}
    MarketWalletHUD(playerid,cash,bank-SALE_LIST_PRICE);SaleTick();return SaleNote(playerid,"Ilan 7 gun yayinda.");
}
stock SaleCancel(playerid,id)
{
    new s=VehicleById(id),q[256];if(s<0||gVehicles[s][V_OWNER]!=gCharId[playerid])return SaleNote(playerid,"Arac sahibi gerekli.");
    mysql_format(gDB,q,sizeof q,"DELETE FROM vehicle_sale_listings WHERE vehicle_id=%d AND seller_id=%d",id,gCharId[playerid]);if(!InvSQL(q,1))return SaleNote(playerid,"Aktif ilan yok.");
    SaleTick();return SaleNote(playerid,"Ilan kaldirildi.");
}
stock SaleExhibit(playerid,id)
{
    new s=VehicleById(id),q[256];if(!SalePerson(playerid)||!SaleCar(s)||gVehicles[s][V_OWNER]!=gCharId[playerid]||gSaleUntil[s]<=gettime()||gSaleMarket[s]||!VehicleNearSlot(playerid,s))return SaleNote(playerid,"Aktif ilanli bos aracini pazar alanina park et ve in.");
    new Float:x,Float:y,Float:z;GetVehiclePos(gVehicles[s][V_ID],x,y,z);
    for(new i;i<gSaleSites;i++)for(new b;b<4;b++)
    {
        // Four bays, spaced five metres along the site's local horizontal axis.
        new Float:bx=gSaleSite[i][0]+floatcos(gSaleSite[i][3],degrees)*(5.0+5.0*b),Float:by=gSaleSite[i][1]+floatsin(gSaleSite[i][3],degrees)*(5.0+5.0*b);
        if(floatsqroot((x-bx)*(x-bx)+(y-by)*(y-by)+(z-gSaleSite[i][2])*(z-gSaleSite[i][2]))>2.5)continue;
        mysql_format(gDB,q,sizeof q,"UPDATE vehicle_sale_listings SET market_id=%d,bay=%d WHERE vehicle_id=%d AND seller_id=%d AND market_id IS NULL AND expires_at>UNIX_TIMESTAMP()",gSaleSiteId[i],b+1,id,gCharId[playerid]);
        VehicleCapture(s,false);gVehicles[s][V_LOCK]=1;VehicleApply(s);if(!VehicleWrite(s))return SaleNote(playerid,"Arac konumu kaydedilemedi.");gVehicles[s][V_DIRTY]=false;
        if(!InvSQL(q,1))return SaleNote(playerid,"Sergi alani dolu veya ilan sona erdi.");
        SaleTick();return SaleNote(playerid,"Aracin fiziksel pazarda sergileniyor. Ilani kaldirinca kullanabilirsin.");
    }
    return SaleNote(playerid,"Pazar markerinin yanindaki 4 park alanindan birine park et.");
}
stock SaleOffer(playerid,id,target)
{
    new s=VehicleById(id);if(target==playerid||!SalePerson(playerid)||!SalePerson(target)||gAccountId[target]==gAccountId[playerid]||!SaleCar(s)||!VehicleNearSlot(playerid,s)||!VehicleNearSlot(target,s)||!InvNearPlayer(playerid,target)||gVehicles[s][V_OWNER]!=gCharId[playerid]||gSaleUntil[s]<=gettime()||gSalePrice[s]<100)return SaleNote(playerid,"Alici ve satici, ilanli bos aracin yaninda olmali.");
    gSaleOffer[target]=id;gSaleOfferSeller[target]=playerid;gSaleOfferGen[target]=gGeneration[playerid];gSaleOfferBuyerGen[target]=gGeneration[target];gSaleOfferPrice[target]=gSalePrice[s];gSaleOfferTime[target]=gettime()+60;
    SendClientMessage(target,COLOR_INFO,"Savana | Arac satis teklifi: $%d. 60 sn icinde /aracsatinal veya /aracsatreddet.",gSalePrice[s]);return SaleNote(playerid,"Satis teklifi gonderildi.");
}
stock SaleAccept(playerid)
{
    new seller=gSaleOfferSeller[playerid],id=gSaleOffer[playerid],s=VehicleById(id),price=gSaleOfferPrice[playerid],fee=(price*2+99)/100;
    if(!SalePerson(playerid)||!SalePerson(seller)||seller==playerid||gSaleOfferBuyerGen[playerid]!=gGeneration[playerid]||gSaleOfferGen[playerid]!=gGeneration[seller]||gSaleOfferTime[playerid]<=gettime()||!SaleCar(s)||gVehicles[s][V_OWNER]!=gCharId[seller]||!VehicleNearSlot(playerid,s)||!VehicleNearSlot(seller,s)||!InvNearPlayer(playerid,seller)||gSalePrice[s]!=price||gSaleUntil[s]<=gettime())return SaleNote(playerid,"Teklif sona erdi veya kosullar degisti.");
    new count;for(new i;i<VEH_LIMIT;i++)if(gVehicles[i][V_DB]&&gVehicles[i][V_OWNER]==gCharId[playerid])count++;
    if(count>=VEH_PER_CHAR||BillingDebt(2,id,gCharId[seller]))return SaleNote(playerid,"Arac kapasitesi dolu veya vergi borcu var.");
    new q[512],cash,bank,sc,sb;if(!InvSQL("START TRANSACTION"))return SaleNote(playerid,"Veritabani mesgul.");
    if(!MarketWallet(playerid,cash,bank)||bank<price||!MarketWallet(seller,sc,sb)||sb>BANK_MAX-price+fee||!MarketWriteWallet(playerid,cash,bank-price)||!MarketWriteWallet(seller,sc,sb+price-fee)){InvSQL("ROLLBACK");return SaleNote(playerid,"Banka bakiyesi yetersiz veya limit dolu.");}
    mysql_format(gDB,q,sizeof q,"UPDATE character_vehicles SET owner_character_id=%d,locked=1,tax_next_at=UNIX_TIMESTAMP()+86400 WHERE id=%d AND owner_character_id=%d AND tax_seized=0 AND city_impound=0 AND parked=0 AND NOT EXISTS(SELECT 1 FROM character_bills WHERE kind=2 AND asset_id=%d AND payer_id=%d AND paid_at=0)",gCharId[playerid],id,gCharId[seller],id,gCharId[seller]);
    if(!InvSQL(q,1)){InvSQL("ROLLBACK");return SaleNote(playerid,"Arac devredilemedi.");}
    mysql_format(gDB,q,sizeof q,"DELETE FROM vehicle_keys WHERE vehicle_id=%d",id);if(!InvSQL(q)){InvSQL("ROLLBACK");return SaleNote(playerid,"Anahtarlar iptal edilemedi.");}
    mysql_format(gDB,q,sizeof q,"DELETE FROM vehicle_key_items WHERE vehicle_id=%d",id);if(!InvSQL(q)){InvSQL("ROLLBACK");return SaleNote(playerid,"Anahtarlar iptal edilemedi.");}
    mysql_format(gDB,q,sizeof q,"DELETE FROM vehicle_sale_listings WHERE vehicle_id=%d AND seller_id=%d AND price=%d AND expires_at>UNIX_TIMESTAMP()",id,gCharId[seller],price);if(!InvSQL(q,1)){InvSQL("ROLLBACK");return SaleNote(playerid,"Ilan degisti.");}
    mysql_format(gDB,q,sizeof q,"INSERT INTO vehicle_sale_history(vehicle_id,seller_id,buyer_id,price,fee,sold_at) VALUES(%d,%d,%d,%d,%d,UNIX_TIMESTAMP())",id,gCharId[seller],gCharId[playerid],price,fee);
    if(!InvSQL(q,1)||!GovernmentPost(seller,fee,"vehicle_transfer",id)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return SaleNote(playerid,"Satis kaydedilemedi.");}
    gVehicles[s][V_OWNER]=gCharId[playerid];gVehicles[s][V_LOCK]=1;gVehicles[s][V_ENGINE]=0;VehicleApply(s);
    gSaleOfferTime[playerid]=0;MarketWalletHUD(playerid,cash,bank-price);MarketWalletHUD(seller,sc,sb+price-fee);SaleTick();
    if(gVehicleGps[seller]==id){RemovePlayerMapIcon(seller,54);gVehicleGps[seller]=0;}
    SaleNote(seller,"Aracin satildi. %2 devir vergisi dusulerek bedel bankana yatirildi.");return SaleNote(playerid,"Arac devri tamamlandi. Eski anahtarlar iptal edildi.");
}
stock PhoneSaleAction(playerid,action,a,b)
{
    switch(action)
    {
        case 34:SalePost(playerid,a,b);
        case 35:SaleCancel(playerid,a);
        case 36:SaleExhibit(playerid,a);
        case 37:SaleOffer(playerid,a,b);
        case 38:SaleAccept(playerid);
        case 39:gSaleOfferTime[playerid]=0;
        case 40:
        {
            new s=VehicleById(a);if(s>=0&&VehicleMarketDisplay(s)){SetPlayerMapIcon(playerid,54,gVehicles[s][V_X],gVehicles[s][V_Y],gVehicles[s][V_Z],0,0xD0BA80FF,MAPICON_GLOBAL);SaleNote(playerid,"Sergi araci haritada isaretlendi.");}
            else SaleNote(playerid,"Arac fiziksel pazarda degil.");
        }
    }
    if(action==34)return PhoneVehicleList(playerid);return SaleList(playerid);
}
stock SaleCommand(playerid,const cmdtext[])
{
    new cursor,cmd[32],arg[24],op;
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/aracsatinal",true))return SaleAccept(playerid);
    if(!strcmp(cmd,"/aracsatreddet",true)){gSaleOfferTime[playerid]=0;return SaleNote(playerid,"Teklif reddedildi.");}
    if(!strcmp(cmd,"/aracsat",true))op=1;
    else if(!strcmp(cmd,"/aracpazariekle",true))op=2;
    else if(!strcmp(cmd,"/aracpazariduzenle",true))op=3;
    else return 0;
    if(op==1)
    {
        if(!AdminArg(cmdtext,cursor,arg,sizeof arg)||!AdminEnd(cmdtext,cursor))return SaleNote(playerid,"Kullanim: /aracsat oyuncuID");
        new target=AdminNumber(arg,MAX_PLAYERS-1);
        for(new s;s<VEH_LIMIT;s++)if(gVehicles[s][V_DB]&&gVehicles[s][V_OWNER]==gCharId[playerid]&&VehicleNearSlot(playerid,s)&&gSaleUntil[s]>gettime())return SaleOffer(playerid,gVehicles[s][V_DB],target);
        return SaleNote(playerid,"Aktif ilanli aracinin yaninda olmalisin.");
    }
    if(!AdminLevel(playerid)||!AdminIdle(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return SaleNote(playerid,"Admin ve dis mekan gerekli.");
    new Float:x,Float:y,Float:z,Float:a,q[320];GetPlayerPos(playerid,x,y,z);GetPlayerFacingAngle(playerid,a);
    if(op==2)
    {
        if(gSaleSites>=SALE_MARKET_MAX||!AdminEnd(cmdtext,cursor))return SaleNote(playerid,"Pazar kapasitesi dolu veya komut hatali.");
        mysql_format(gDB,q,sizeof q,"INSERT INTO vehicle_market_sites(x,y,z,heading) VALUES(%f,%f,%f,%f)",x,y,z,a);
    }
    else
    {
        if(!AdminArg(cmdtext,cursor,arg,sizeof arg)||!AdminEnd(cmdtext,cursor))return SaleNote(playerid,"Kullanim: /aracpazariduzenle ID");
        new id=AdminNumber(arg,99999);if(SaleSiteFind(id)<0)return SaleNote(playerid,"Pazar bulunamadi.");
        mysql_format(gDB,q,sizeof q,"UPDATE vehicle_market_sites SET x=%f,y=%f,z=%f,heading=%f WHERE id=%d AND NOT EXISTS(SELECT 1 FROM vehicle_sale_listings WHERE market_id=%d)",x,y,z,a,id,id);
    }
    if(!InvSQL(q,1))return SaleNote(playerid,"Pazar kaydedilemedi veya sergi alanlari dolu.");
    SaleLoadSites();return SaleNote(playerid,"Pazar konumu kalici kaydedildi.");
}
