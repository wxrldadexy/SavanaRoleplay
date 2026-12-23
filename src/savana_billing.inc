// All dates are Unix seconds, independent of game clock or online status.
#define BILL_DAY (86400)
new gBillNoticeAt[MAX_PLAYERS],gBillNoticeGeneration[MAX_PLAYERS];
new gBillHouse=10,gBillVehicle=15,gBillLate=5,gBillLateDays=3,gBillRentDays=3,gBillRestrict=7,gBillSeize=30,gBillWarning=15,gBillTimer;
stock bool:BillingLoad()
{
    new Cache:r=mysql_query(gDB,"SELECT * FROM billing_config WHERE id=1");
    if(r==MYSQL_INVALID_CACHE)return false;
    new bool:ok=cache_num_rows()==1;
    if(ok)
    {
        cache_get_value_name_int(0,"house_bps",gBillHouse);cache_get_value_name_int(0,"vehicle_bps",gBillVehicle);
        cache_get_value_name_int(0,"late_percent",gBillLate);cache_get_value_name_int(0,"late_days",gBillLateDays);
        cache_get_value_name_int(0,"rent_cancel_days",gBillRentDays);cache_get_value_name_int(0,"restrict_days",gBillRestrict);
        cache_get_value_name_int(0,"seize_days",gBillSeize);cache_get_value_name_int(0,"warning_days",gBillWarning);
    }
    cache_delete(r);return ok;
}
stock BillingVehicleRate(slot)
{
    new cat=VehicleCatalogue(gVehicles[slot][V_MODEL]);if(cat<0||gBillVehicle==0)return 0;
    return (gVehPrices[cat]*gBillVehicle+9999)/10000;
}
stock BillingDebt(kind,id,owner)
{
    new q[256],amount;mysql_format(gDB,q,sizeof q,"SELECT COALESCE(SUM(amount+penalty),0) AS debt FROM character_bills WHERE kind=%d AND asset_id=%d AND payer_id=%d AND paid_at=0",kind,id,owner);
    new Cache:r=mysql_query(gDB,q);
    if(r!=MYSQL_INVALID_CACHE)
    {
        if(cache_num_rows()==1)
            cache_get_value_name_int(0,"debt",amount);
        cache_delete(r);
    }
    return amount;
}
stock bool:BillingRestricted(kind,id,owner)
{
    new q[256];mysql_format(gDB,q,sizeof q,"SELECT id FROM character_bills WHERE kind=%d AND asset_id=%d AND payer_id=%d AND paid_at=0 AND due_at<=UNIX_TIMESTAMP()-%d LIMIT 1",kind,id,owner,gBillRestrict*BILL_DAY);
    new Cache:r=mysql_query(gDB,q);
    if(r==MYSQL_INVALID_CACHE)return true;
    new bool:yes=cache_num_rows()>0;
    cache_delete(r);
    return yes;
}
stock BillingNotify(playerid)
{
    if(!CharacterReady(playerid)||!DatabaseReady())return 1;
    new now=gettime();
    if(gBillNoticeGeneration[playerid]==gGeneration[playerid]&&now-gBillNoticeAt[playerid]<BILL_DAY)return 1;
    new q[256],oldest,unpaid;mysql_format(gDB,q,sizeof q,"SELECT COALESCE(MIN(CASE WHEN kind IN (1,2) THEN due_at ELSE NULL END),0) AS oldest,COUNT(*) AS unpaid FROM character_bills WHERE payer_id=%d AND paid_at=0",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);if(r==MYSQL_INVALID_CACHE)return 1;
    if(cache_num_rows()==1)
    {
        cache_get_value_name_int(0,"oldest",oldest);
        cache_get_value_name_int(0,"unpaid",unpaid);
    }
    cache_delete(r);
    if(!unpaid)return 1;
    gBillNoticeGeneration[playerid]=gGeneration[playerid];gBillNoticeAt[playerid]=now;
    new line[144];format(line,sizeof line,"Savana | %d odenmemis faturan var. Telefon > Faturalar.",unpaid);SendClientMessage(playerid,0xE9CF9AFF,line);
    if(oldest&&oldest<=now-gBillWarning*BILL_DAY)SendClientMessage(playerid,0xE9CF9AFF,"Savana | Son uyari: gecikmis vergiler mulkiyet kaybina neden olabilir.");
    return 1;
}
stock BillingStop(){if(gBillTimer)KillTimer(gBillTimer);gBillTimer=0;return 1;}
forward BillingTick();
stock BillingStart()
{
    if(!DatabaseReady()||!BillingLoad())return 0;
    BillingTick();gBillTimer=SetTimer("BillingTick",60000,true);return gBillTimer!=0;
}
public BillingTick()
{
    if(!DatabaseReady())return 1;
    new now=gettime(),q[1100];
    if(!InvSQL("START TRANSACTION"))return 1;
    // Initialize newly acquired assets; never charge the legacy prepaid lease.
    if(!InvSQL("UPDATE houses SET tax_next_at=UNIX_TIMESTAMP()+86400 WHERE owner_id IS NOT NULL AND enabled=1 AND tax_next_at=0")||
        !InvSQL("UPDATE character_vehicles SET tax_next_at=UNIX_TIMESTAMP()+86400 WHERE retired=0 AND tax_seized=0 AND tax_next_at=0")){InvSQL("ROLLBACK");return 1;}
    // Generate at most 32 missed days per pulse, transactionally and idempotently.
    for(new n;n<32;n++)
    {
        new Cache:due=mysql_query(gDB,"SELECT 1 FROM houses WHERE enabled=1 AND ((owner_id IS NOT NULL AND tax_next_at>0 AND tax_next_at<=UNIX_TIMESTAMP() AND NOT EXISTS(SELECT 1 FROM character_law l WHERE l.character_id=houses.owner_id AND l.jail_until<>0)) OR (tenant_id IS NOT NULL AND rent_daily>0 AND rent_next_at>0 AND rent_next_at<=rent_until AND rent_next_at<=UNIX_TIMESTAMP())) UNION ALL SELECT 1 FROM character_vehicles WHERE retired=0 AND tax_seized=0 AND tax_next_at>0 AND tax_next_at<=UNIX_TIMESTAMP() AND NOT EXISTS(SELECT 1 FROM character_law l WHERE l.character_id=character_vehicles.owner_character_id AND l.jail_until<>0) LIMIT 1");
        if(due==MYSQL_INVALID_CACHE){InvSQL("ROLLBACK");return 1;}
        new bool:hasDue=cache_num_rows()>0;cache_delete(due);if(!hasDue)break;
        mysql_format(gDB,q,sizeof q,"INSERT IGNORE INTO character_bills(kind,asset_id,payer_id,payee_id,due_at,amount,lease_end) SELECT 0,id,tenant_id,owner_id,rent_next_at,rent_daily,rent_until FROM houses WHERE enabled=1 AND tenant_id IS NOT NULL AND owner_id IS NOT NULL AND rent_daily>0 AND rent_next_at>0 AND rent_next_at<=%d AND rent_next_at<=rent_until",now);
        if(!InvSQL(q)||!InvSQL("UPDATE houses SET rent_next_at=rent_next_at+86400 WHERE rent_daily>0 AND rent_next_at>0 AND rent_next_at<=UNIX_TIMESTAMP() AND rent_next_at<=rent_until AND tenant_id IS NOT NULL")){InvSQL("ROLLBACK");return 1;}
        mysql_format(gDB,q,sizeof q,"INSERT IGNORE INTO character_bills(kind,asset_id,payer_id,due_at,amount) SELECT 1,id,owner_id,tax_next_at,CEIL(price*%d/10000) FROM houses WHERE enabled=1 AND owner_id IS NOT NULL AND tax_next_at>0 AND tax_next_at<=%d AND %d>0 AND NOT EXISTS(SELECT 1 FROM character_law l WHERE l.character_id=houses.owner_id AND l.jail_until<>0)",gBillHouse,now,gBillHouse);
        if(!InvSQL(q)||!InvSQL("UPDATE houses SET tax_next_at=tax_next_at+86400 WHERE enabled=1 AND owner_id IS NOT NULL AND tax_next_at>0 AND tax_next_at<=UNIX_TIMESTAMP() AND NOT EXISTS(SELECT 1 FROM character_law l WHERE l.character_id=houses.owner_id AND l.jail_until<>0)")){InvSQL("ROLLBACK");return 1;}
        mysql_format(gDB,q,sizeof q,"INSERT IGNORE INTO character_bills(kind,asset_id,payer_id,due_at,amount) SELECT 2,id,owner_character_id,tax_next_at,CEIL((CASE model WHEN 401 THEN 900 WHEN 405 THEN 4500 WHEN 426 THEN 6500 WHEN 489 THEN 11000 WHEN 560 THEN 18500 WHEN 562 THEN 22000 ELSE 0 END)*%d/10000) FROM character_vehicles WHERE retired=0 AND tax_seized=0 AND tax_next_at>0 AND tax_next_at<=%d AND %d>0 AND NOT EXISTS(SELECT 1 FROM character_law l WHERE l.character_id=character_vehicles.owner_character_id AND l.jail_until<>0)",gBillVehicle,now,gBillVehicle);
        if(!InvSQL(q)||!InvSQL("UPDATE character_vehicles SET tax_next_at=tax_next_at+86400 WHERE retired=0 AND tax_seized=0 AND tax_next_at>0 AND tax_next_at<=UNIX_TIMESTAMP() AND NOT EXISTS(SELECT 1 FROM character_law l WHERE l.character_id=character_vehicles.owner_character_id AND l.jail_until<>0)")){InvSQL("ROLLBACK");return 1;}
    }
    mysql_format(gDB,q,sizeof q,"UPDATE character_bills SET penalty=CEIL(amount*%d/100) WHERE kind<=2 AND paid_at=0 AND penalty=0 AND due_at<=%d",gBillLate,now-gBillLateDays*BILL_DAY);
    if(!InvSQL(q)){InvSQL("ROLLBACK");return 1;}
    // The lease_end identity protects a new tenant's contract from historic debt.
    mysql_format(gDB,q,sizeof q,"UPDATE houses h JOIN character_bills b ON b.kind=0 AND b.asset_id=h.id AND b.payer_id=h.tenant_id AND b.lease_end=h.rent_until SET h.rent_until=%d,h.rent_daily=0,h.rent_next_at=0 WHERE b.paid_at=0 AND b.due_at<=%d AND h.rent_until>%d",now,now-gBillRentDays*BILL_DAY,now);
    if(!InvSQL(q)){InvSQL("ROLLBACK");return 1;}
    mysql_format(gDB,q,sizeof q,"UPDATE houses h JOIN character_bills b ON b.kind=1 AND b.asset_id=h.id AND b.payer_id=h.owner_id SET h.owner_id=NULL,h.tenant_id=NULL,h.rent_until=0,h.rent_daily=0,h.rent_next_at=0,h.tax_next_at=0,h.rent=0,h.locked=1 WHERE b.paid_at=0 AND b.due_at<=%d",now-gBillSeize*BILL_DAY);
    if(!InvSQL(q)){InvSQL("ROLLBACK");return 1;}
    mysql_format(gDB,q,sizeof q,"UPDATE character_vehicles v JOIN character_bills b ON b.kind=2 AND b.asset_id=v.id AND b.payer_id=v.owner_character_id SET v.tax_seized=1,v.parked=1,v.locked=1 WHERE v.retired=0 AND b.paid_at=0 AND b.due_at<=%d",now-gBillSeize*BILL_DAY);
    if(!InvSQL(q)||!InvSQL("DELETE k FROM house_key_items k JOIN houses h ON h.id=k.house_id WHERE h.tenant_id IS NULL OR h.rent_until<=UNIX_TIMESTAMP() OR h.tenant_id<>k.character_id")||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return 1;}
    // Refresh authoritative in-memory house and vehicle states from committed rows.
    new Cache:r=mysql_query(gDB,"SELECT id,COALESCE(owner_id,0) AS owner,COALESCE(tenant_id,0) AS tenant,rent_until,rent,locked FROM houses WHERE enabled=1");
    if(r!=MYSQL_INVALID_CACHE)
    {
        for(new i,rows=cache_num_rows();i<rows;i++)
        {
            cache_set_active(r);new id,owner,tenant,until,rent,locked;cache_get_value_name_int(i,"id",id);new s=HouseFind(id);if(s<0)continue;
            cache_get_value_name_int(i,"owner",owner);cache_get_value_name_int(i,"tenant",tenant);cache_get_value_name_int(i,"rent_until",until);cache_get_value_name_int(i,"rent",rent);cache_get_value_name_int(i,"locked",locked);
            if(gHouse[s][H_OWNER]!=owner||gHouse[s][H_UNTIL]!=until)
            {
                gHouse[s][H_OWNER]=owner;gHouse[s][H_TENANT]=tenant;gHouse[s][H_UNTIL]=until;gHouse[s][H_RENT]=rent;gHouse[s][H_LOCK]=locked;
                if(!owner){gHouseOwnerName[s][0]=EOS;gHouseTenantName[s][0]=EOS;}
                HouseRefreshLabel(s);
                for(new p,limit=PlayerSlotLimit();p<limit;p++)if(IsPlayerConnected(p)&&CharacterReady(p)&&GetPlayerVirtualWorld(p)==HOUSE_WORLD+id&&!HouseAccess(p,s)&&!MedicalBlocked(p))HouseMove(p,s,false);
            }
        }
        cache_delete(r);
    }
    r=mysql_query(gDB,"SELECT id FROM character_vehicles WHERE tax_seized=1");
    if(r!=MYSQL_INVALID_CACHE)
    {
        for(new i,rows=cache_num_rows();i<rows;i++)
        {
            cache_set_active(r);new id;cache_get_value_name_int(i,"id",id);new s=VehicleById(id);if(s<0)continue;
            gVehicles[s][V_TAX_SEIZED]=1;gVehicles[s][V_PARKED]=1;
            new vid=gVehicles[s][V_ID];if(!IsValidVehicle(vid))continue;
            gVehicles[s][V_ENGINE]=0;gVehicles[s][V_LOCK]=1;VehicleApply(s);
            if(!VehicleStationary(s))continue;
            for(new p,limit=PlayerSlotLimit();p<limit;p++)if(IsPlayerConnected(p)&&IsPlayerInAnyVehicle(p)&&GetPlayerVehicleID(p)==vid)RemovePlayerFromVehicle(p);
            gVehRuntimeSlot[vid]=0;gVehicles[s][V_ID]=0;DestroyVehicle(vid);
        }
        cache_delete(r);
    }
    for(new p,limit=PlayerSlotLimit();p<limit;p++)if(IsPlayerConnected(p))BillingNotify(p);
    return 1;
}
stock PhoneBillList(playerid)
{
    new q[420];mysql_format(gDB,q,sizeof q,"SELECT b.id,b.kind,b.asset_id,b.due_at,b.amount,b.penalty,b.paid_at,b.reason,COALESCE(c.character_name,'') AS officer FROM character_bills b LEFT JOIN characters c ON c.id=b.officer_id WHERE b.payer_id=%d ORDER BY b.paid_at=0 DESC,b.id DESC LIMIT 100",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:billsstart",CEF_INT(1));
    if(r!=MYSQL_INVALID_CACHE)
    {
        for(new i,rows=cache_num_rows();i<rows;i++)
        {
            new id,kind,asset,due,amount,penalty,paid,reason[97],officer[32];cache_get_value_name(i,"reason",reason);cache_get_value_name(i,"officer",officer);
            cache_get_value_name_int(i,"id",id);cache_get_value_name_int(i,"kind",kind);cache_get_value_name_int(i,"asset_id",asset);
            cache_get_value_name_int(i,"due_at",due);cache_get_value_name_int(i,"amount",amount);cache_get_value_name_int(i,"penalty",penalty);cache_get_value_name_int(i,"paid_at",paid);
            CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:billrow",CEF_INT(id),CEF_INT(kind),CEF_INT(asset),CEF_INT(due),CEF_INT(amount),CEF_INT(penalty),CEF_INT(paid),CEF_STR(reason),CEF_STR(officer));
        }
        cache_delete(r);
    }
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:billsend",CEF_INT(1));return 1;
}
stock PhoneBillAction(playerid,action,id)
{
    if(action==25)return PhoneBillList(playerid);
    new q[320],cash,bank,amount,payee,kind,principal;
    if(!InvSQL("START TRANSACTION")){PhoneBillList(playerid);return PhoneNotice(playerid,"Veritabani mesgul.");}
    mysql_format(gDB,q,sizeof q,"SELECT amount,kind,amount+penalty AS total,COALESCE(payee_id,0) AS payee FROM character_bills WHERE id=%d AND payer_id=%d AND paid_at=0 FOR UPDATE",id,gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);new bool:ok=r!=MYSQL_INVALID_CACHE&&cache_num_rows()==1;
    if(ok){cache_get_value_name_int(0,"total",amount);cache_get_value_name_int(0,"payee",payee);cache_get_value_name_int(0,"kind",kind);cache_get_value_name_int(0,"amount",principal);}
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(!ok||amount<=0||!MarketWallet(playerid,cash,bank)||bank<amount||!MarketWriteWallet(playerid,cash,bank-amount))
    {InvSQL("ROLLBACK");PhoneBillList(playerid);return PhoneNotice(playerid,"Fatura yok, odenmis veya bakiye yetersiz.");}
    if(payee)
    {
        mysql_format(gDB,q,sizeof q,"UPDATE character_wallets SET bank=bank+%d WHERE character_id=%d AND bank<=%d",amount,payee,BANK_MAX-amount);
        if(!InvSQL(q,1)){InvSQL("ROLLBACK");PhoneBillList(playerid);return PhoneNotice(playerid,"Ev sahibi cuzdanina aktarilamadi.");}
    }
    else if(!GovernmentPost(playerid,amount,kind==5?"hospital":kind>=3?"police_fine":"property_tax",id)){InvSQL("ROLLBACK");PhoneBillList(playerid);return PhoneNotice(playerid,"Devlet kasasi kaydedilemedi.");}
    if(kind==4){mysql_format(gDB,q,sizeof q,"UPDATE city_traffic SET debt=debt-%d WHERE character_id=%d AND debt>=%d",principal,gCharId[playerid],principal);if(!InvSQL(q,1)){InvSQL("ROLLBACK");PhoneBillList(playerid);return PhoneNotice(playerid,"Trafik borcu eslesmedi.");}}
    mysql_format(gDB,q,sizeof q,"UPDATE character_bills SET paid_at=UNIX_TIMESTAMP() WHERE id=%d AND payer_id=%d AND paid_at=0",id,gCharId[playerid]);
    if(!InvSQL(q,1)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");PhoneBillList(playerid);return PhoneNotice(playerid,"Odeme basarisiz.");}
    MarketWalletHUD(playerid,cash,bank-amount);if(kind==4)CityLoad(playerid);
    if(payee)for(new p,limit=PlayerSlotLimit();p<limit;p++)if(IsPlayerConnected(p)&&CharacterReady(p)&&gCharId[p]==payee)
    {new c,b;if(MarketWallet(p,c,b))MarketWalletHUD(p,c,b);PhoneAlert(payee,true,0);break;}
    PhoneSnapshot(playerid);PhoneBillList(playerid);return PhoneNotice(playerid,"Fatura odendi.");
}
stock BillingAdminSnapshot(playerid)
{
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:billingconfig",CEF_INT(gBillHouse),CEF_INT(gBillVehicle),CEF_INT(gBillLate),CEF_INT(gBillLateDays),CEF_INT(gBillRentDays),CEF_INT(gBillRestrict),CEF_INT(gBillWarning),CEF_INT(gBillSeize));return 1;
}
stock BillingAdminSet(playerid,field,value)
{
    if(AdminLevel(playerid)!=ADMIN_OWNER||field<0||field>7||value<0||value>(field<2?1000:field==2?100:90)||(field>=3&&value<1))return SavanaCefNotice(playerid,"Gecersiz deger veya yetki.");
    new const fields[][]={"house_bps","vehicle_bps","late_percent","late_days","rent_cancel_days","restrict_days","warning_days","seize_days"};
    new q[180];mysql_format(gDB,q,sizeof q,"UPDATE billing_config SET %s=%d WHERE id=1",fields[field],value);
    if(!InvSQL("START TRANSACTION")||!InvSQL(q)||!AdminAudit(playerid,playerid,"billing_config",field,value)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return SavanaCefNotice(playerid,"Ayar kaydedilemedi.");}
    BillingLoad();BillingAdminSnapshot(playerid);return SavanaCefNotice(playerid,"Fatura ayari kaydedildi.");
}
