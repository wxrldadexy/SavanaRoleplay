// Phone classifieds only; physical exhibition and automatic transfers are disabled.
#define SALE_LIST_PRICE (150)
new gSalePrice[VEH_LIMIT],gSaleUntil[VEH_LIMIT],gSaleTimer;
forward SaleTick();
public SaleTick()
{
    if(!DatabaseReady())return 1;
    InvSQL("DELETE l FROM vehicle_sale_listings l JOIN character_vehicles v ON v.id=l.vehicle_id WHERE l.expires_at<=UNIX_TIMESTAMP() OR l.seller_id<>v.owner_character_id OR v.tax_seized=1 OR v.city_impound=1");
    new Cache:r=mysql_query(gDB,"SELECT vehicle_id,price,expires_at FROM vehicle_sale_listings WHERE expires_at>UNIX_TIMESTAMP()");
    if(r==MYSQL_INVALID_CACHE)return 1;
    for(new i;i<VEH_LIMIT;i++){gSalePrice[i]=0;gSaleUntil[i]=0;}
    for(new i;i<cache_num_rows();i++)
    {
        new id;cache_get_value_name_int(i,"vehicle_id",id);new s=VehicleById(id);if(s<0)continue;
        cache_get_value_name_int(i,"price",gSalePrice[s]);cache_get_value_name_int(i,"expires_at",gSaleUntil[s]);
    }
    cache_delete(r);return 1;
}
stock SaleStart(){SaleTick();gSaleTimer=SetTimer("SaleTick",30000,true);return gSaleTimer!=0;}
stock SaleStop(){if(gSaleTimer)KillTimer(gSaleTimer);gSaleTimer=0;return 1;}
stock SaleNote(playerid,const message[]){if(gCefOpen[playerid])SavanaCefNotice(playerid,message);SendClientMessage(playerid,COLOR_INFO,"%s",message);return 1;}
stock SaleList(playerid)
{
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:salestart",CEF_INT(1));
    new Cache:r=mysql_query(gDB,"SELECT l.vehicle_id,c.character_name,COALESCE(p.number,0) AS number FROM vehicle_sale_listings l JOIN characters c ON c.id=l.seller_id LEFT JOIN phone_profiles p ON p.character_id=c.id LEFT JOIN character_inventory i ON i.character_id=c.id AND i.item_id=4 AND i.quantity>0 WHERE l.expires_at>UNIX_TIMESTAMP() AND i.character_id IS NOT NULL ORDER BY l.expires_at DESC LIMIT 100");
    if(r!=MYSQL_INVALID_CACHE)
    {
        for(new i,rows=cache_num_rows();i<rows;i++)
        {
            cache_set_active(r);new id,number,name[32],display[32];cache_get_value_name_int(i,"vehicle_id",id);cache_get_value_name_int(i,"number",number);cache_get_value_name(i,"character_name",name);CharDisplayName(name,display,sizeof display);
            new s=VehicleById(id);if(s<0||!gSalePrice[s]||gSaleUntil[s]<=gettime())continue;
            new debt=BillingDebt(2,id,gVehicles[s][V_OWNER]);CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:salerow",CEF_INT(id),CEF_STR(gVehNames[VehicleCatalogue(gVehicles[s][V_MODEL])]),CEF_INT(gVehicles[s][V_PLATE]),CEF_INT(gSalePrice[s]),CEF_INT(floatround(gVehicles[s][V_KM])),CEF_INT(floatround(gVehicles[s][V_HP]/10.0)),CEF_INT(gVehicles[s][V_C1]),CEF_INT(debt),CEF_STR(display),CEF_INT(_:(gVehicles[s][V_OWNER]==gCharId[playerid])),CEF_INT(number));
        }
        cache_delete(r);
    }
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:saleend",CEF_INT(1));return 1;
}
stock SalePost(playerid,id,price)
{
    new s=VehicleById(id),cash,bank,q[512];if(s<0||gVehicles[s][V_OWNER]!=gCharId[playerid]||price<100||price>1000000||gVehicles[s][V_CITY_IMPOUND]||gVehicles[s][V_TAX_SEIZED])return SaleNote(playerid,"Gecersiz arac veya fiyat ($100-$1000000).");
    if(GetPlayerState(playerid)!=PLAYER_STATE_DRIVER||GetPlayerVehicleID(playerid)!=gVehicles[s][V_ID]||!VehicleModalValid(playerid,5)||VehicleTimedBusy(playerid))return SaleNote(playerid,"Kendi aracinin surucu koltugunda dururken ilan verebilirsin.");
    new profile[E_PHONE_PROFILE];
    if(!PhoneProfile(gCharId[playerid],profile,false)||!profile[PH_NUMBER])return SaleNote(playerid,"Ilan icin aktif telefon hatti gerekli.");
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
stock PhoneSaleAction(playerid,action,a,b)
{
    #pragma unused b
    if(action==35)SaleCancel(playerid,a);
    else if(action!=33)return SaleNote(playerid,"Bu islem artik kullanilmiyor.");
    return SaleList(playerid);
}
