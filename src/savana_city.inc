// v0.31–0.40 city services. Mutations use game-thread SQL transactions and server authority.
#define CITY_IMPOUND_WORLD (720000)
#define CITY_YARD_X (1558.0)
#define CITY_YARD_Y (-1602.0)
#define CITY_YARD_Z (13.5)
#define CITY_FEE (500)
#define CITY_AD_PRICE (50)
new gCityPoints[MAX_PLAYERS],gCitySuspend[MAX_PLAYERS],gCityDebt[MAX_PLAYERS],gCityLoaded[MAX_PLAYERS];
new gCityMechanic[MAX_PLAYERS],gCityOffer[MAX_PLAYERS],gCityOfferGen[MAX_PLAYERS],gCityOfferVehicle[MAX_PLAYERS],gCityOfferUntil[MAX_PLAYERS],gCityLast[MAX_PLAYERS];
new const gCityWheels[]={0,1073,1074,1075,1076};
stock CityNotice(playerid,const msg[])
{
    SendClientMessage(playerid,COLOR_INFO,"Savana | Sehir | %s",msg);SavanaCefNotice(playerid,msg);return 1;
}
stock CityRollback(playerid,const msg[])
{
    InvSQL("ROLLBACK");return CityNotice(playerid,msg);
}
stock bool:CityCanDrive(playerid)
{
    return !gCityLoaded[playerid]||gCitySuspend[playerid]<=gettime();
}
stock CityReset(playerid)
{
    gCityPoints[playerid]=0;gCitySuspend[playerid]=0;gCityDebt[playerid]=0;gCityLoaded[playerid]=0;
    gCityMechanic[playerid]=0;gCityOffer[playerid]=0;gCityOfferGen[playerid]=0;gCityOfferUntil[playerid]=0;gCityOfferVehicle[playerid]=0;gCityLast[playerid]=0;return 1;
}
stock bool:CityLoad(playerid)
{
    new q[256];mysql_format(gDB,q,sizeof q,"SELECT points,suspended_until,debt FROM city_traffic WHERE character_id=%d",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);new bool:ok=r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0;
    if(ok){gCityPoints[playerid]=0;gCitySuspend[playerid]=0;gCityDebt[playerid]=0;if(cache_num_rows()==1){cache_get_value_name_int(0,"points",gCityPoints[playerid]);cache_get_value_name_int(0,"suspended_until",gCitySuspend[playerid]);cache_get_value_name_int(0,"debt",gCityDebt[playerid]);}}
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(!ok)return false;
    if(gCitySuspend[playerid]>0&&gCitySuspend[playerid]<=gettime())
    {
        mysql_format(gDB,q,sizeof q,"UPDATE city_traffic SET points=0,suspended_until=0 WHERE character_id=%d AND suspended_until<=%d",gCharId[playerid],gettime());
        if(!InvSQL(q,1))return false;
        gCityPoints[playerid]=0;gCitySuspend[playerid]=0;
    }
    gCityLoaded[playerid]=1;return true;
}
stock CityStart()
{
    if(!DatabaseReady())return 0;
    new Cache:r=mysql_query(gDB,"SELECT id FROM city_budget WHERE id=1");
    new bool:ok=r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1;
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(!ok||!GovernmentStart())return 0;
    CreatePickup(1239,1,CITY_YARD_X,CITY_YARD_Y,CITY_YARD_Z,0);
    Create3DTextLabel("Savana | Trafik burosu - /trafikode /aracbirak",COLOR_INFO,CITY_YARD_X,CITY_YARD_Y,CITY_YARD_Z+0.6,12.0,0);
    return 1;
}
stock bool:CityYard(playerid)
{
    return AdminIdle(playerid)&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT&&GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0&&IsPlayerInRangeOfPoint(playerid,8.0,CITY_YARD_X,CITY_YARD_Y,CITY_YARD_Z);
}
stock bool:CityFactionSeed(id)
{
    new q[256];mysql_format(gDB,q,sizeof q,"INSERT IGNORE INTO city_factions(faction_id,category) SELECT id,CASE WHEN kind=2 OR name IN ('All Saints Medical Services','Government of Savana City') THEN 3 ELSE 1 END FROM factions WHERE id=%d AND enabled=1",id);return InvSQL(q);
}
stock bool:CityFactionLog(playerid,id,amount,kind)
{
    new q[256];mysql_format(gDB,q,sizeof q,"INSERT INTO city_faction_ledger(faction_id,actor_id,amount,kind) VALUES(%d,%d,%d,%d)",id,gCharId[playerid],amount,kind);return InvSQL(q,1);
}
stock CityFactionInfo(playerid)
{
    new id=gFacId[playerid],q[256];if(!id||!CityFactionSeed(id))return CityNotice(playerid,"Birlik uyeligi gerekli.");
    mysql_format(gDB,q,sizeof q,"SELECT category,treasury,description FROM city_factions WHERE faction_id=%d",id);
    new Cache:r=mysql_query(gDB,q);if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0||cache_num_rows()!=1){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return CityNotice(playerid,"Birlik okunamadi.");}
    new category,bank,description[97];cache_get_value_name_int(0,"category",category);cache_get_value_name_int(0,"treasury",bank);cache_get_value_name(0,"description",description,sizeof description);cache_delete(r);
    SendClientMessage(playerid,COLOR_INFO,"Birlik #%d | Tur %d (1 legal, 2 RP illegal, 3 kamu) | Kasa $%d",id,category,bank);
    SendClientMessage(playerid,COLOR_INFO,"Birlik aciklamasi: %s",description);
    mysql_format(gDB,q,sizeof q,"SELECT actor_id,amount,kind FROM city_faction_ledger WHERE faction_id=%d ORDER BY id DESC LIMIT 5",id);
    r=mysql_query(gDB,q);
    if(r!=MYSQL_INVALID_CACHE)
    {
        if(mysql_errno(gDB)==0)
        {
            for(new i,rows=cache_num_rows();i<rows;i++)
            {
                new actor,amount,kind;
                cache_get_value_name_int(i,"actor_id",actor);
                cache_get_value_name_int(i,"amount",amount);
                cache_get_value_name_int(i,"kind",kind);
                SendClientMessage(playerid,COLOR_INFO,"Kasa | Karakter #%d | %d | Islem %d",actor,amount,kind);
            }
        }
        cache_delete(r);
    }
    return 1;
}
stock CityFactionMoney(playerid,amount,bool:withdraw)
{
    new id=gFacId[playerid],cash,bank,q[320];
    if(id&&id==gGovernmentFaction)return CityNotice(playerid,"Devlet kasasi normal birlik kasasindan ayridir.");
    if(!id||gFacRank[playerid]<1||(withdraw&&gFacRank[playerid]!=3)||amount<1||amount>10000||!gBankReady[playerid])return CityNotice(playerid,"Birlik yetkisi ve 1-10000 dolar gerekli.");
    if(!InvSQL("START TRANSACTION"))return CityNotice(playerid,"DB mesgul.");
    if(!CityFactionSeed(id)||!MarketWallet(playerid,cash,bank))return CityRollback(playerid,"Kasa okunamadi.");
    if(withdraw)
    {
        if(bank>BANK_MAX-amount)return CityRollback(playerid,"Bakiye siniri.");
        mysql_format(gDB,q,sizeof q,"UPDATE city_factions SET treasury=treasury-%d WHERE faction_id=%d AND treasury>=%d",amount,id,amount);
    }
    else
    {
        if(bank<amount)return CityRollback(playerid,"Bakiye yetersiz.");
        mysql_format(gDB,q,sizeof q,"UPDATE city_factions SET treasury=treasury+%d WHERE faction_id=%d AND treasury<=1000000-%d",amount,id,amount);
    }
    if(!InvSQL(q,1)||!MarketWriteWallet(playerid,cash,bank+(withdraw?amount:-amount))||!CityFactionLog(playerid,id,withdraw?-amount:amount,withdraw?2:1)||!InvSQL("COMMIT"))return CityRollback(playerid,"Kasa islemi reddedildi.");
    MarketWalletHUD(playerid,cash,bank+(withdraw?amount:-amount));return CityFactionInfo(playerid);
}
stock CityFactionEdit(playerid,id,category,const description[])
{
    if(AdminLevel(playerid)!=ADMIN_OWNER||id<1||category<1||category>3||!FacNameValid(description,3,96))return CityNotice(playerid,"Yonetici, gecerli kategori ve aciklama gerekli.");
    new q[512];if(!InvSQL("START TRANSACTION"))return CityNotice(playerid,"DB mesgul.");
    if(!CityFactionSeed(id))return CityRollback(playerid,"Birlik okunamadi.");
    mysql_format(gDB,q,sizeof q,"UPDATE city_factions cf JOIN factions f ON f.id=cf.faction_id SET cf.category=%d,cf.description='%e' WHERE cf.faction_id=%d AND f.enabled=1 AND ((f.kind=2 OR f.name IN ('All Saints Medical Services','Government of Savana City')) AND %d=3 OR (f.kind=1 AND f.name NOT IN ('All Saints Medical Services','Government of Savana City') AND %d<3))",category,description,id,category,category);
    if(!InvSQL(q,1)||!AdminAudit(playerid,playerid,"birlikprofil",id,category,description)||!InvSQL("COMMIT"))return CityRollback(playerid,"Profil degismedi veya kamu birligi korumali.");
    return CityNotice(playerid,"Birlik profili kaydedildi.");
}
stock CityBudgetInfo(playerid)
{
    new Cache:r=mysql_query(gDB,"SELECT LEAST(balance,2000000000) AS balance,LEAST(collected,2000000000) AS collected,LEAST(allocated,2000000000) AS allocated FROM city_budget WHERE id=1");
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0||cache_num_rows()!=1){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return CityNotice(playerid,"Butce okunamadi.");}
    new balance,collected,allocated;cache_get_value_name_int(0,"balance",balance);cache_get_value_name_int(0,"collected",collected);cache_get_value_name_int(0,"allocated",allocated);cache_delete(r);
    SendClientMessage(playerid,COLOR_INFO,"Government of Savana City | Kasa $%d | Gelir $%d | Gider $%d",balance,collected,allocated);return 1;
}
stock CityGovernmentLedger(playerid)
{
    if(AdminLevel(playerid)<ADMIN_MOD)return CityNotice(playerid,"Devlet kasa kayitlari icin yetki gerekli.");
    CityBudgetInfo(playerid);
    new Cache:r=mysql_query(gDB,"SELECT CAST(amount AS CHAR) AS amount,source,actor_id,reference_id FROM government_ledger ORDER BY id DESC LIMIT 5");
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return CityNotice(playerid,"Kasa kayitlari okunamadi.");}
    for(new i,rows=cache_num_rows();i<rows;i++)
    {
        new amount[24],source[41],actor,ref;
        cache_get_value_name(i,"amount",amount,sizeof amount);cache_get_value_name(i,"source",source,sizeof source);cache_get_value_name_int(i,"actor_id",actor);cache_get_value_name_int(i,"reference_id",ref);
        SendClientMessage(playerid,COLOR_INFO,"Kasa | %s $%s | Karakter #%d | Kayit #%d",source,amount,actor,ref);
    }
    cache_delete(r);return 1;
}
stock CityBudgetAllocate(playerid,id,amount)
{
    if(AdminLevel(playerid)!=ADMIN_OWNER||id<1||id==gGovernmentFaction||amount<1||amount>50000)return CityNotice(playerid,"Yonetici, kamu birligi ve 1-50000 dolar gerekli.");
    new q[256];if(!InvSQL("START TRANSACTION"))return CityNotice(playerid,"DB mesgul.");
    if(!CityFactionSeed(id))return CityRollback(playerid,"Birlik okunamadi.");
    mysql_format(gDB,q,sizeof q,"UPDATE city_factions SET treasury=treasury+%d WHERE faction_id=%d AND category=3 AND treasury<=1000000-%d",amount,id,amount);
    if(!InvSQL(q,1))return CityRollback(playerid,"Kamu birligi veya kasa siniri.");
    if(!GovernmentPost(playerid,-amount,"allocation",id)||!CityFactionLog(playerid,id,amount,3)||!InvSQL("COMMIT"))return CityRollback(playerid,"Butce yetersiz.");
    return CityBudgetInfo(playerid);
}
stock bool:CityEmptyVehicle(slot)
{
    new v=gVehicles[slot][V_ID];for(new i,limit=PlayerSlotLimit();i<limit;i++)if(IsPlayerConnected(i)&&IsPlayerInAnyVehicle(i)&&GetPlayerVehicleID(i)==v)return false;return true;
}
stock CityVehicleFit(slot)
{
    new vid=gVehicles[slot][V_ID],wheel=gVehicles[slot][V_CITY_WHEEL];
    if(wheel>0)AddVehicleComponent(vid,wheel);
    if(gVehicles[slot][V_CITY_IMPOUND])SetVehicleVirtualWorld(vid,CITY_IMPOUND_WORLD);
    return 1;
}
stock bool:CityServiceLog(slot,payer,mechanic,kind,amount)
{
    new q[256];
    if(mechanic==INVALID_PLAYER_ID)mysql_format(gDB,q,sizeof q,"INSERT INTO city_service_history(vehicle_id,payer_id,kind,amount) VALUES(%d,%d,%d,%d)",gVehicles[slot][V_DB],gCharId[payer],kind,amount);
    else mysql_format(gDB,q,sizeof q,"INSERT INTO city_service_history(vehicle_id,payer_id,mechanic_id,kind,amount) VALUES(%d,%d,%d,%d,%d)",gVehicles[slot][V_DB],gCharId[payer],gCharId[mechanic],kind,amount);
    return InvSQL(q,1);
}
stock CityCustomize(playerid,op,value)
{
    new slot=VehicleNearest(playerid);if(slot<0||gVehicles[slot][V_OWNER]!=gCharId[playerid]||gVehicles[slot][V_CITY_IMPOUND]||gVehicles[slot][V_ENGINE]||!VehicleServiceNear(playerid,slot)||!gBankReady[playerid])return CityNotice(playerid,"Kendi aracin, servis noktasi ve kapali motor gerekli.");
    new price=op==1?350:450,cash,bank,q[256],vid=gVehicles[slot][V_ID],wheel;
    if(op==1)
    {
        if(value<0||value>=sizeof gVehColors||gVehColors[value]==gVehicles[slot][V_C1])return CityNotice(playerid,"Renk 0-5, farkli renk sec.");
        mysql_format(gDB,q,sizeof q,"UPDATE character_vehicles SET color1=%d,color2=%d WHERE id=%d AND city_impound=0",gVehColors[value],gVehColors[value],gVehicles[slot][V_DB]);
    }
    else
    {
        if(value<0||value>=sizeof gCityWheels||gCityWheels[value]==gVehicles[slot][V_CITY_WHEEL])return CityNotice(playerid,"Jant 0-4, farkli secim gerekli.");
        wheel=gCityWheels[value];
        mysql_format(gDB,q,sizeof q,"UPDATE character_vehicles SET city_wheel=%d WHERE id=%d AND city_impound=0",wheel,gVehicles[slot][V_DB]);
    }
    if(!InvSQL("START TRANSACTION"))return CityNotice(playerid,"DB mesgul.");
    if(!MarketWallet(playerid,cash,bank)||bank<price||!MarketWriteWallet(playerid,cash,bank-price)||!InvSQL(q,1)||!CityServiceLog(slot,playerid,INVALID_PLAYER_ID,op,price)||!GovernmentPost(playerid,price,"vehicle_custom",gVehicles[slot][V_DB])||!InvSQL("COMMIT"))return CityRollback(playerid,"Servis islemi basarisiz.");
    if(op==1){gVehicles[slot][V_C1]=gVehColors[value];gVehicles[slot][V_C2]=gVehColors[value];ChangeVehicleColours(vid,gVehColors[value],gVehColors[value]);}
    else {new old=gVehicles[slot][V_CITY_WHEEL];if(old)RemoveVehicleComponent(vid,old);gVehicles[slot][V_CITY_WHEEL]=wheel;if(wheel)AddVehicleComponent(vid,wheel);}
    MarketWalletHUD(playerid,cash,bank-price);return CityNotice(playerid,"Modifikasyon kaydedildi.");
}
stock CityMechanicOffer(playerid,target)
{
    if(!gCityMechanic[playerid]||!AdminIdle(target)||!InvNearPlayer(playerid,target)||!gBankReady[target])return CityNotice(playerid,"Gorevde ve yakindaki uygun musteri gerekli.");
    new slot=VehicleNearest(target);
    if(slot<0||gVehicles[slot][V_OWNER]!=gCharId[target]||!VehicleServiceNear(playerid,slot)||!VehicleServiceNear(target,slot)||gVehicles[slot][V_ENGINE]||gVehicles[slot][V_CITY_IMPOUND])return CityNotice(playerid,"Musterinin araci servis noktasinda ve motoru kapali olmali.");
    VehicleCapture(slot,false);if(!VehicleNeedsRepair(slot))return CityNotice(playerid,"Arac saglam.");
    if(gCityOfferUntil[target]>gettime())return CityNotice(playerid,"Musteride aktif teklif var.");
    gCityOffer[target]=playerid+1;gCityOfferGen[target]=gGeneration[playerid];gCityOfferVehicle[target]=gVehicles[slot][V_DB];gCityOfferUntil[target]=gettime()+30;
    CityNotice(target,"Tamir teklifi $250 banka. /tamirkabul veya /tamirred (30 sn)");return CityNotice(playerid,"Teklif gonderildi.");
}
stock CityMechanicAccept(playerid)
{
    new m=gCityOffer[playerid]-1,id=gCityOfferVehicle[playerid],expires=gCityOfferUntil[playerid];gCityOffer[playerid]=0;gCityOfferUntil[playerid]=0;
    if(m<0||m>=MAX_PLAYERS||expires<=gettime()||!AdminIdle(m)||!gCityMechanic[m]||gCityOfferGen[playerid]!=gGeneration[m]||!InvNearPlayer(playerid,m)||!gBankReady[m]||!gBankReady[playerid])return CityNotice(playerid,"Teklif suresi doldu veya gecersiz.");
    new slot=VehicleNearest(playerid);if(slot<0||gVehicles[slot][V_DB]!=id||gVehicles[slot][V_OWNER]!=gCharId[playerid]||gVehicles[slot][V_ENGINE]||!VehicleServiceNear(playerid,slot)||!VehicleServiceNear(m,slot)||gVehicles[slot][V_CITY_IMPOUND])return CityNotice(playerid,"Arac servis noktasinda olmali.");
    VehicleCapture(slot,false);if(!VehicleNeedsRepair(slot))return CityNotice(playerid,"Arac saglam.");
    new cash,bank,mc,mb,q[256];if(!InvSQL("START TRANSACTION"))return CityNotice(playerid,"DB mesgul.");
    mysql_format(gDB,q,sizeof q,"UPDATE character_vehicles SET health=1000,panels=0,doors=0,lights=0,tires=0 WHERE id=%d AND city_impound=0",id);
    if(!MarketWallet(playerid,cash,bank)||bank<250||!MarketWallet(m,mc,mb)||mb>BANK_MAX-200||!MarketWriteWallet(playerid,cash,bank-250)||!MarketWriteWallet(m,mc,mb+200)||!InvSQL(q)||!CityServiceLog(slot,playerid,m,3,250)||!GovernmentPost(playerid,50,"mechanic_fee",gVehicles[slot][V_DB])||!InvSQL("COMMIT"))return CityRollback(playerid,"Tamir kaydedilemedi.");
    gVehicles[slot][V_HP]=1000.0;gVehicles[slot][V_PANELS]=0;gVehicles[slot][V_DOORS]=0;gVehicles[slot][V_LIGHTD]=0;gVehicles[slot][V_TIRES]=0;
    RepairVehicle(gVehicles[slot][V_ID]);VehicleApply(slot);CityVehicleFit(slot);
    MarketWalletHUD(playerid,cash,bank-250);MarketWalletHUD(m,mc,mb+200);CityNotice(m,"Tamir tamamlandi. $200 bankana gecti.");return CityNotice(playerid,"Tamir tamamlandi.");
}
stock CityCitation(playerid,target,violation)
{
    if(violation<1||violation>3||!LawOnDuty(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||!LawNear(playerid,target)||!gCityLoaded[target]||MedicalBlocked(target)||target==playerid)return CityNotice(playerid,"Gorevde polis ve yakin hedef gerekli.");
    new pts=violation==3?4:violation,amount=pts*100,q[450],now=gettime();
    if(!CityLoad(target))return CityNotice(playerid,"Trafik kaydi okunamadi.");
    if(!InvSQL("START TRANSACTION"))return CityNotice(playerid,"DB mesgul.");
    mysql_format(gDB,q,sizeof q,"INSERT IGNORE INTO city_traffic(character_id) VALUES(%d)",gCharId[target]);
    if(!InvSQL(q))return CityRollback(playerid,"Trafik kaydi olusmadi.");
    mysql_format(gDB,q,sizeof q,"INSERT INTO city_citations(character_id,officer_id,violation,points,amount,issued_at) SELECT %d,%d,%d,%d,%d,%d FROM DUAL WHERE NOT EXISTS(SELECT 1 FROM city_citations WHERE character_id=%d AND issued_at>%d)",gCharId[target],gCharId[playerid],violation,pts,amount,now,gCharId[target],now-60);
    if(!InvSQL(q,1))return CityRollback(playerid,"Son 60 saniyede ceza yazilmis.");
    new points=gCityPoints[target]+pts;if(points>12)points=12;
    new suspendUntil=gCitySuspend[target];if(points==12&&suspendUntil<=now)suspendUntil=now+86400;
    mysql_format(gDB,q,sizeof q,"UPDATE city_traffic SET points=%d,suspended_until=%d,debt=debt+%d WHERE character_id=%d AND debt<=100000-%d",points,suspendUntil,amount,gCharId[target],amount);
    if(!InvSQL(q,1)||!InvSQL("COMMIT"))return CityRollback(playerid,"Ceza kaydedilemedi.");
    gCityPoints[target]=points;gCitySuspend[target]=suspendUntil;gCityDebt[target]+=amount;
    if(suspendUntil>now&&GetPlayerState(target)==PLAYER_STATE_DRIVER)RemovePlayerFromVehicle(target);
    CityNotice(target,"Trafik cezasi yazildi. /trafik kaydini kontrol et.");return CityNotice(playerid,"Ceza kaydedildi.");
}
stock CityTrafficPay(playerid)
{
    if(!CityYard(playerid)||!gCityLoaded[playerid]||!gBankReady[playerid]||gCityDebt[playerid]<1)return CityNotice(playerid,"Trafik burosu ve borc gerekli.");
    new cash,bank,amount=gCityDebt[playerid],q[192];if(!InvSQL("START TRANSACTION"))return CityNotice(playerid,"DB mesgul.");
    mysql_format(gDB,q,sizeof q,"UPDATE city_traffic SET debt=0 WHERE character_id=%d AND debt=%d",gCharId[playerid],amount);
    if(!MarketWallet(playerid,cash,bank)||bank<amount||!MarketWriteWallet(playerid,cash,bank-amount)||!InvSQL(q,1)||!GovernmentPost(playerid,amount,"traffic_payment")||!InvSQL("COMMIT"))return CityRollback(playerid,"Odeme basarisiz.");
    gCityDebt[playerid]=0;MarketWalletHUD(playerid,cash,bank-amount);return CityNotice(playerid,"Trafik borcu odendi; puan/sure devam eder.");
}
stock CityImpound(playerid,vid)
{
    new slot=VehicleSlot(vid);if(!LawOnDuty(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||slot<0||gVehicles[slot][V_CITY_IMPOUND]||!VehicleNearSlot(playerid,slot)||!VehicleStationary(slot)||!CityEmptyVehicle(slot)||gVehicles[slot][V_OWNER]==gCharId[playerid])return CityNotice(playerid,"Gorevde polis, yakin bos arac ve gecerli ceza gerekli.");
    new q[512],id=gVehicles[slot][V_DB];if(!InvSQL("START TRANSACTION"))return CityNotice(playerid,"DB mesgul.");
    // Require the same officer's recent citation; each citation may impound only once.
    mysql_format(gDB,q,sizeof q,"INSERT INTO city_impounds(vehicle_id,citation_id,officer_id) SELECT %d,c.id,%d FROM city_citations c WHERE c.character_id=%d AND c.officer_id=%d AND c.violation=3 AND c.issued_at>%d AND NOT EXISTS(SELECT 1 FROM city_impounds i WHERE i.citation_id=c.id) ORDER BY c.id DESC LIMIT 1",id,gCharId[playerid],gVehicles[slot][V_OWNER],gCharId[playerid],gettime()-300);
    if(!InvSQL(q,1))return CityRollback(playerid,"Gecerli son agir ihlal cezasi bulunamadi.");
    mysql_format(gDB,q,sizeof q,"UPDATE character_vehicles SET city_impound=1,locked=1 WHERE id=%d AND city_impound=0",id);
    if(!InvSQL(q,1)||!InvSQL("COMMIT"))return CityRollback(playerid,"Cekme kaydedilemedi.");
    gVehicles[slot][V_CITY_IMPOUND]=1;gVehicles[slot][V_LOCK]=1;gVehicles[slot][V_ENGINE]=0;VehicleSetTrunk(slot,false);VehicleApply(slot);CityVehicleFit(slot);
    return CityNotice(playerid,"Arac cekildi.");
}
stock CityReleaseVehicle(playerid,id)
{
    if(!CityYard(playerid)||gCityDebt[playerid]>0||!gBankReady[playerid])return CityNotice(playerid,"Trafik burosu ve odenmis trafik borcu gerekli.");
    new slot=-1;for(new i;i<VEH_LIMIT;i++)if(gVehicles[i][V_DB]==id&&gVehicles[i][V_OWNER]==gCharId[playerid]&&gVehicles[i][V_CITY_IMPOUND]&&!gVehicles[i][V_TAX_SEIZED]){slot=i;break;}
    if(slot<0)return CityNotice(playerid,"Bu cekilen arac sana ait degil.");
    new bay=-1;
    for(new b;b<6;b++)
    {
        new bool:free=true;
        for(new i;i<VEH_LIMIT;i++)
        {
            if(!gVehicles[i][V_DB]||gVehicles[i][V_CITY_IMPOUND]||!IsValidVehicle(gVehicles[i][V_ID]))continue;
            new Float:vx,Float:vy,Float:vz;GetVehiclePos(gVehicles[i][V_ID],vx,vy,vz);
            if(floatabs(vx-(CITY_YARD_X+float(b)*5.0))<4.0&&floatabs(vy-(CITY_YARD_Y+10.0))<5.0){free=false;break;}
        }
        if(free){bay=b;break;}
    }
    if(bay<0)return CityNotice(playerid,"Teslim parkinda bos yer yok.");
    new Float:x=CITY_YARD_X+float(bay)*5.0,Float:y=CITY_YARD_Y+10.0,cash,bank,q[320];if(!InvSQL("START TRANSACTION"))return CityNotice(playerid,"DB mesgul.");
    mysql_format(gDB,q,sizeof q,"UPDATE character_vehicles SET city_impound=0,x=%f,y=%f,z=%f,angle=90 WHERE id=%d AND city_impound=1",x,y,CITY_YARD_Z,id);
    if(!MarketWallet(playerid,cash,bank)||bank<CITY_FEE||!MarketWriteWallet(playerid,cash,bank-CITY_FEE)||!InvSQL(q,1))return CityRollback(playerid,"Teslim ucreti veya kayit hatasi.");
    mysql_format(gDB,q,sizeof q,"UPDATE city_impounds SET release_at=%d,active=NULL WHERE vehicle_id=%d AND active=1",gettime(),id);
    if(!InvSQL(q,1)||!GovernmentPost(playerid,CITY_FEE,"impound",gVehicles[slot][V_DB])||!CityServiceLog(slot,playerid,INVALID_PLAYER_ID,4,CITY_FEE)||!InvSQL("COMMIT"))return CityRollback(playerid,"Teslim tamamlanamadi.");
    gVehicles[slot][V_CITY_IMPOUND]=0;gVehicles[slot][V_X]=x;gVehicles[slot][V_Y]=y;gVehicles[slot][V_Z]=CITY_YARD_Z;gVehicles[slot][V_A]=90.0;VehicleRestore(slot);
    MarketWalletHUD(playerid,cash,bank-CITY_FEE);return CityNotice(playerid,"Arac teslim parkina getirildi.");
}
stock CityAdsList(playerid)
{
    new q[192];mysql_format(gDB,q,sizeof q,"SELECT character_id,number,body FROM city_ads WHERE expires_at>%d ORDER BY (character_id=%d) DESC,expires_at DESC LIMIT 12",gettime(),gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return PhoneNotice(playerid,"Ilanlar okunamadi.");}
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:adsstart",CEF_INT(1));
    for(new i,rows=cache_num_rows();i<rows;i++)
    {
        new cid,number,body[321];cache_get_value_name_int(i,"character_id",cid);cache_get_value_name_int(i,"number",number);cache_get_value_name(i,"body",body,sizeof body);
        CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:adrow",CEF_INT(number),CEF_INT(cid==gCharId[playerid]),CEF_STR(body));
    }
    cache_delete(r);CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:adsend",CEF_INT(1));return 1;
}
stock CityPhoneAds(playerid,op,const body[],const profile[E_PHONE_PROFILE])
{
    if(op==18)return CityAdsList(playerid);
    new tick=GetTickCount();if(gPhoneLastAction[playerid]&&tick-gPhoneLastAction[playerid]<800)return PhoneNotice(playerid,"Biraz bekle.");
    gPhoneLastAction[playerid]=tick;
    if(op==20)
    {
        new q[128];mysql_format(gDB,q,sizeof q,"DELETE FROM city_ads WHERE character_id=%d",gCharId[playerid]);
        if(!InvSQL(q,1))return PhoneNotice(playerid,"Aktif ilanin yok.");
        PhoneSendProfile(playerid,profile);return CityAdsList(playerid);
    }
    if(op!=19||!PhoneHex(body,320)||strlen(body)<6||!gBankReady[playerid]||gMuteUntil[playerid]>gettime()||gMuteUntil[playerid]<0)return PhoneNotice(playerid,"Gecerli ilan metni ve bakiye gerekli.");
    new cash,bank,q[800],now=gettime();if(!InvSQL("START TRANSACTION"))return PhoneNotice(playerid,"DB mesgul.");
    mysql_format(gDB,q,sizeof q,"DELETE FROM city_ads WHERE character_id=%d AND expires_at<=%d",gCharId[playerid],now);
    new bool:ok=InvSQL(q)&&MarketWallet(playerid,cash,bank)&&bank>=CITY_AD_PRICE;
    if(ok)
    {
        mysql_format(gDB,q,sizeof q,"INSERT INTO city_ads(character_id,body,number,expires_at) VALUES(%d,'%e',%d,%d)",gCharId[playerid],body,profile[PH_NUMBER],now+86400);
        ok=InvSQL(q,1)&&MarketWriteWallet(playerid,cash,bank-CITY_AD_PRICE)&&GovernmentPost(playerid,CITY_AD_PRICE,"advertisement");
    }
    if(!ok||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return PhoneNotice(playerid,"Aktif ilanin var veya bakiye yetersiz.");}
    MarketWalletHUD(playerid,cash,bank-CITY_AD_PRICE);PhoneSendProfile(playerid,profile);CityAdsList(playerid);return PhoneNotice(playerid,"Ilan 24 saat yayinlanacak.");
}
stock bool:CityValid(playerid)
{
    return InvCanOpen(playerid)&&!JobActive(playerid)&&!CallMode(playerid)&&!AccessoryEditing(playerid)&&gBankReady[playerid]&&gCityLoaded[playerid]&&gInvState[playerid]==INV_CLOSED&&gBankPhase[playerid]==BANK_CLOSED;
}
stock CitySnapshot(playerid)
{
    if(!CityValid(playerid))return SavanaCefClose(playerid);
    if(gCitySuspend[playerid]>0&&gCitySuspend[playerid]<=gettime()&&!CityLoad(playerid))return CityNotice(playerid,"Trafik kaydi okunamadi.");
    new data[1600],row[128],name[25],count,remaining=gCitySuspend[playerid]-gettime();
    CharDisplayName(gCharName[playerid],name,sizeof name);
    format(data,sizeof data,"{\"name\":\"%s\",\"account\":\"%s\",\"slot\":%d,\"bank\":%d,\"cash\":%d,\"points\":%d,\"suspended\":%d,\"debt\":%d,\"faction\":\"%s\",\"rank\":%d,\"vehicles\":[",name,gAccountName[playerid],gCharSlot[playerid],gBankBalance[playerid],gBankCash[playerid],gCityPoints[playerid],remaining>0?remaining:0,gCityDebt[playerid],gFacName[playerid],gFacRank[playerid]);
    for(new i;i<VEH_LIMIT&&count<VEH_PER_CHAR;i++)if(gVehicles[i][V_DB]&&gVehicles[i][V_OWNER]==gCharId[playerid])
    {
        new model=VehicleCatalogue(gVehicles[i][V_MODEL]);if(model<0)continue;
        format(row,sizeof row,"%s{\"id\":%d,\"name\":\"%s\",\"impound\":%d}",count?",":"",gVehicles[i][V_DB],gVehNames[model],gVehicles[i][V_CITY_IMPOUND]);strcat(data,row,sizeof data);count++;
    }
    strcat(data,"]}",sizeof data);CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:city",CEF_STR(data));return 1;
}
stock CityOpen(playerid)
{
    if(!AdminIdle(playerid)||!CityValid(playerid))return CityNotice(playerid,"Once mevcut islemi bitir.");
    return SavanaCefOpenMode(playerid,CITY_MODE);
}
stock CityCommand(playerid,const cmdtext[])
{
    new cursor,cmd[32],a[24],b[24],op;
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/ucp",true)||!strcmp(cmd,"/sehir",true))return CityOpen(playerid);
    if(!strcmp(cmd,"/devletkasa",true))return CityGovernmentLedger(playerid);
    if(!strcmp(cmd,"/birlikkasa",true))op=1;
    else if(!strcmp(cmd,"/birlikyatir",true))op=2;
    else if(!strcmp(cmd,"/birlikcek",true))op=3;
    else if(!strcmp(cmd,"/birlikprofil",true))op=4;
    else if(!strcmp(cmd,"/belediye",true))op=5;
    else if(!strcmp(cmd,"/belediyebutce",true))op=6;
    else if(!strcmp(cmd,"/aracboya",true))op=7;
    else if(!strcmp(cmd,"/jant",true))op=8;
    else if(!strcmp(cmd,"/mekanikgorev",true))op=9;
    else if(!strcmp(cmd,"/tamirteklif",true))op=10;
    else if(!strcmp(cmd,"/tamirkabul",true))op=11;
    else if(!strcmp(cmd,"/tamirred",true))op=12;
    else if(!strcmp(cmd,"/trafik",true))op=13;
    else if(!strcmp(cmd,"/trafikceza",true))op=14;
    else if(!strcmp(cmd,"/trafikode",true))op=15;
    else if(!strcmp(cmd,"/araccek",true))op=16;
    else if(!strcmp(cmd,"/aracbirak",true))op=17;
    else return 0;
    if(!AdminIdle(playerid))return CityNotice(playerid,"Once mevcut islemi bitir.");
    new now=GetTickCount();if(gCityLast[playerid]&&now-gCityLast[playerid]<500)return CityNotice(playerid,"Biraz bekle.");
    gCityLast[playerid]=now;
    switch(op)
    {
        case 1:return CityFactionInfo(playerid);
        case 5:return CityBudgetInfo(playerid);
        case 9:
        {
            if(gCityMechanic[playerid]){gCityMechanic[playerid]=0;return CityNotice(playerid,"Mekanik gorevi kapandi.");}
            new bool:near=false;for(new i;i<PUBLIC_SLOT_LIMIT;i++)if(PublicPointActive(5,i)&&GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0&&IsPlayerInRangeOfPoint(playerid,10.0,gRepairStations[i][0],gRepairStations[i][1],gRepairStations[i][2]))near=true;
            if(!near||!gBankReady[playerid])return CityNotice(playerid,"Servis noktasina git.");
            gCityMechanic[playerid]=1;return CityNotice(playerid,"Mekanik gorevi acildi. /tamirteklif ID");
        }
        case 11:return CityMechanicAccept(playerid);
        case 12:{gCityOffer[playerid]=0;gCityOfferUntil[playerid]=0;return CityNotice(playerid,"Teklif reddedildi.");}
        case 13:
        {
            if(!CityLoad(playerid))return CityNotice(playerid,"Kayit okunamadi.");
            new remaining=gCitySuspend[playerid]-gettime();
            SendClientMessage(playerid,COLOR_INFO,"Trafik | Puan %d/12 | Borc $%d | Askida saniye %d",gCityPoints[playerid],gCityDebt[playerid],remaining>0?remaining:0);return 1;
        }
        case 15:return CityTrafficPay(playerid);
    }
    if(!AdminArg(cmdtext,cursor,a,sizeof a))return CityNotice(playerid,"Parametre gerekli. /ucp");
    new value=AdminNumber(a,1000000);
    if(value<0)return CityNotice(playerid,"Gecersiz sayi.");
    if(op==4||op==6||op==14)
    {
        if(!AdminArg(cmdtext,cursor,b,sizeof b))return CityNotice(playerid,"Ikinci parametre gerekli.");
        new second=AdminNumber(b,50000);
        if(second<0)return CityNotice(playerid,"Gecersiz sayi.");
        if(op==4){while(cmdtext[cursor]==' ')cursor++;new desc[97];strmid(desc,cmdtext,cursor,strlen(cmdtext),sizeof desc);return CityFactionEdit(playerid,value,second,desc);}
        if(!AdminEnd(cmdtext,cursor))return CityNotice(playerid,"Gecersiz parametre.");
        if(op==6)return CityBudgetAllocate(playerid,value,second);
        return CityCitation(playerid,value,second);
    }
    if(!AdminEnd(cmdtext,cursor))return CityNotice(playerid,"Gecersiz parametre.");
    switch(op)
    {
        case 2,3:return CityFactionMoney(playerid,value,op==3);
        case 7,8:return CityCustomize(playerid,op-6,value);
        case 10:return CityMechanicOffer(playerid,value);
        case 16:return CityImpound(playerid,value);
        case 17:return CityReleaseVehicle(playerid,value);
    }
    return 1;
}
stock CityRefresh(playerid)
{
    new now=GetTickCount();if(gCityLast[playerid]&&now-gCityLast[playerid]<1000)return 1;
    gCityLast[playerid]=now;return CitySnapshot(playerid);
}
stock CityTick(playerid)
{
    if(gCityMechanic[playerid]&&(MedicalBlocked(playerid)||LawRestricted(playerid)||JobActive(playerid)||ExamActive(playerid)))gCityMechanic[playerid]=0;
    if(gCityOfferUntil[playerid]&&gCityOfferUntil[playerid]<=gettime()){gCityOfferUntil[playerid]=0;gCityOffer[playerid]=0;}
    if(gCefMode[playerid]==CITY_MODE&&!CityValid(playerid))SavanaCefClose(playerid);
    return 1;
}


