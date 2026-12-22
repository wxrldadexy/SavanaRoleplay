// Job progress is session-local; rewards, businesses and playtime are SQL-authoritative.
#define ECO_PAYDAY_SECONDS (3600)
#define ECO_PAYDAY_GROSS (300)
#define ECO_JOB_COUNT (6)
#define ECO_HUB_X (2123.0)
#define ECO_HUB_Y (-2117.0)
#define ECO_HUB_Z (13.55)
#define ECO_ROUTE_POINTS (4)
#define ECO_JOB_TIMEOUT (900)
new const gEcoJobNames[ECO_JOB_COUNT][]={"Kamyon","Cop","Kargo","Otobus","Balikcilik","Taksi"};
new const gEcoJobModels[ECO_JOB_COUNT]={514,408,482,431,0,420};
new const gEcoJobGross[ECO_JOB_COUNT]={340,280,240,300,180,0};
new const gEcoJobDuration[ECO_JOB_COUNT]={8,5,5,8,12,0};
// Public-world routes. Actual location and driver are revalidated at every checkpoint.
new const Float:gEcoRoutes[ECO_JOB_COUNT-1][ECO_ROUTE_POINTS][3]={
 {{2216.0,-2214.0,13.5},{2491.0,-2117.0,13.5},{2302.0,-1931.0,13.5},{2123.0,-2117.0,13.5}},
 {{2082.0,-1808.0,13.5},{1945.0,-1761.0,13.5},{1835.0,-1920.0,13.5},{2123.0,-2117.0,13.5}},
 {{2229.0,-1807.0,13.5},{2400.0,-1658.0,13.5},{2490.0,-1927.0,13.5},{2123.0,-2117.0,13.5}},
 {{1969.0,-1809.0,13.5},{1818.0,-1595.0,13.5},{1479.0,-1738.0,13.5},{2123.0,-2117.0,13.5}},
 {{835.0,-2088.0,12.8},{847.0,-2098.0,12.8},{859.0,-2108.0,12.8},{835.0,-2088.0,12.8}}
};
new gEcoChar[MAX_PLAYERS],gEcoSeconds[MAX_PLAYERS],gEcoSaved[MAX_PLAYERS],gEcoJobs[MAX_PLAYERS],gEcoPaydays[MAX_PLAYERS];
new gEcoMenu[MAX_PLAYERS],gEcoRevision[MAX_PLAYERS],gEcoActionTick[MAX_PLAYERS];
new gEcoJob[MAX_PLAYERS],gEcoVehicle[MAX_PLAYERS],gEcoPoint[MAX_PLAYERS],gEcoDeadline[MAX_PLAYERS],gEcoNextPoint[MAX_PLAYERS],gEcoJobGeneration[MAX_PLAYERS];
new gEcoTimer,gEcoPhase,gEcoWorkUntil[MAX_PLAYERS],gEcoArrival[MAX_PLAYERS];
// Runtime vehicle -> player slot + 1 (0 means not a job vehicle).
new gEcoVehicleOwner[MAX_VEHICLES+1];
forward EconomyTick();
#include <savana_business>
#include <savana_taxi>
stock EcoNotice(playerid,const message[])
{
    SendClientMessage(playerid,COLOR_INFO,"Savana | %s",message);
    SavanaCefNotice(playerid,message);return 1;
}
stock bool:JobActive(playerid){return gEcoJob[playerid]>0;}
stock EcoVehicleOwner(vehicleid)
{
    if(vehicleid<=0||vehicleid>MAX_VEHICLES)return -1;
    new owner=gEcoVehicleOwner[vehicleid]-1;
    if(owner<0||owner>=MAX_PLAYERS||!JobActive(owner)||gEcoVehicle[owner]!=vehicleid||gEcoJobGeneration[owner]!=gGeneration[owner])return -1;
    return owner;
}
// Sample each working vehicle once, then choose the first free bay.
stock EcoFreeBay()
{
    new occupied;
    for(new i,limit=PlayerSlotLimit();i<limit&&occupied!=255;i++)
    {
        new vid=gEcoVehicle[i];
        if(!vid||!IsValidVehicle(vid))continue;
        new Float:x,Float:y,Float:z;
        GetVehiclePos(vid,x,y,z);
        if(floatabs(x-ECO_HUB_X)>20.0||floatabs(y-ECO_HUB_Y-15.0)>12.0)continue;
        for(new n;n<8;n++)
        {
            if(floatabs(x-(ECO_HUB_X+float(n%4)*5.0))<4.0&&floatabs(y-(ECO_HUB_Y+10.0+float(n/4)*10.0))<7.0)occupied|=(1<<n);
        }
    }
    for(new n;n<8;n++)if(!(occupied&(1<<n)))return n;
    return -1;
}
stock EcoJobCancel(playerid,const message[]="")
{
    new vid=gEcoVehicle[playerid];new bool:active=JobActive(playerid);
    if(gEcoJob[playerid]==TAXI_JOB&&gTaxiCustomer[playerid])TaxiFinish(playerid,"Taksi | Vardiya kapandi.");
    if(vid>0&&vid<=MAX_VEHICLES&&gEcoVehicleOwner[vid]==playerid+1)gEcoVehicleOwner[vid]=0;
    gEcoJob[playerid]=0;gEcoVehicle[playerid]=0;gEcoPoint[playerid]=0;gEcoDeadline[playerid]=0;gEcoNextPoint[playerid]=0;gEcoWorkUntil[playerid]=0;gEcoArrival[playerid]=0;gEcoJobGeneration[playerid]=0;
    if(active&&IsPlayerConnected(playerid))DisablePlayerCheckpoint(playerid);
    if(vid&&IsValidVehicle(vid))DestroyVehicle(vid);
    if(active)TaxiHud(playerid);
    if(active&&message[0]&&IsPlayerConnected(playerid))EcoNotice(playerid,message);
    return 1;
}
stock bool:EcoLedger(playerid,kind,reference,gross,tax)
{
    new q[200];mysql_format(gDB,q,sizeof q,"INSERT INTO economy_ledger(character_id,kind,reference_id,gross,tax) VALUES(%d,%d,%d,%d,%d)",gCharId[playerid],kind,reference,gross,tax);
    return InvSQL(q,1);
}
stock bool:EcoLoad(playerid)
{
    if(!CharacterReady(playerid)||!DatabaseReady())return false;
    if(gEcoChar[playerid]==gCharId[playerid])return true;
    new q[192];mysql_format(gDB,q,sizeof q,"SELECT active_seconds,jobs_done,paydays FROM character_economy WHERE character_id=%d",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return false;}
    if(cache_num_rows()==1)
    {
        cache_get_value_name_int(0,"active_seconds",gEcoSeconds[playerid]);cache_get_value_name_int(0,"jobs_done",gEcoJobs[playerid]);cache_get_value_name_int(0,"paydays",gEcoPaydays[playerid]);cache_delete(r);
    }
    else
    {
        cache_delete(r);mysql_format(gDB,q,sizeof q,"INSERT INTO character_economy(character_id) VALUES(%d)",gCharId[playerid]);
        if(!InvSQL(q,1))return false;
        gEcoSeconds[playerid]=0;gEcoJobs[playerid]=0;gEcoPaydays[playerid]=0;
    }
    gEcoSaved[playerid]=gEcoSeconds[playerid];gEcoChar[playerid]=gCharId[playerid];return true;
}
stock bool:EcoSave(playerid)
{
    if(!gEcoChar[playerid]||gEcoSeconds[playerid]==gEcoSaved[playerid])return true;
    if(!DatabaseReady())return false;
    new q[192];mysql_format(gDB,q,sizeof q,"UPDATE character_economy SET active_seconds=%d WHERE character_id=%d AND active_seconds=%d",gEcoSeconds[playerid],gEcoChar[playerid],gEcoSaved[playerid]);
    if(!InvSQL(q,1))return false;
    gEcoSaved[playerid]=gEcoSeconds[playerid];return true;
}
stock EcoRelease(playerid){gEcoMenu[playerid]=0;gEcoRevision[playerid]++;return 1;}
stock EcoReset(playerid)
{
    TaxiResetPlayer(playerid);EcoJobCancel(playerid);EcoSave(playerid);EcoRelease(playerid);
    gEcoChar[playerid]=0;gEcoSeconds[playerid]=0;gEcoSaved[playerid]=0;gEcoJobs[playerid]=0;gEcoPaydays[playerid]=0;gEcoActionTick[playerid]=0;return 1;
}
stock bool:EcoPay(playerid,kind,reference,gross)
{
    if(!EcoLoad(playerid)||!gBankReady[playerid]||gBankPhase[playerid]!=BANK_CLOSED||!InvSQL("START TRANSACTION"))return false;
    new cash,bank,tax=gross/10,net=gross-tax,q[224];
    if(!MarketWallet(playerid,cash,bank)||bank>BANK_MAX-net){InvSQL("ROLLBACK");return false;}
    if(kind==1)mysql_format(gDB,q,sizeof q,"UPDATE character_economy SET jobs_done=jobs_done+1 WHERE character_id=%d",gCharId[playerid]);
    else mysql_format(gDB,q,sizeof q,"UPDATE character_economy SET active_seconds=0,paydays=paydays+1 WHERE character_id=%d AND active_seconds=%d",gCharId[playerid],gEcoSaved[playerid]);
    if(!InvSQL(q,1)||!MarketWriteWallet(playerid,cash,bank+net)||!EcoLedger(playerid,kind,reference,gross,tax)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return false;}
    MarketWalletHUD(playerid,cash,bank+net);
    if(kind==1)gEcoJobs[playerid]++;else {gEcoPaydays[playerid]++;gEcoSeconds[playerid]=0;gEcoSaved[playerid]=0;}
    new line[128];format(line,sizeof line,"%s: $%d bankaya yatirildi. Vergi $%d.",kind==1?"Meslek":"Payday",net,tax);
    EcoNotice(playerid,line);
    if(gCefPage[playerid]&&gCefMode[playerid]==9)PhoneSnapshot(playerid);
    return true;
}
stock bool:EcoNear(playerid,context)
{
    if(!InvCanOpen(playerid))return false;
    if(context==1)return GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0&&IsPlayerInRangeOfPoint(playerid,3.0,ECO_HUB_X,ECO_HUB_Y,ECO_HUB_Z);
    if(context==2)return GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0;
    new b=context-3;
    if(!EcoBizSlot(b))return false;
    if(EcoBizInside(playerid,b))return true;
    return GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0&&IsPlayerInRangeOfPoint(playerid,ECO_BIZ_NEAR,gEcoBiz[b][EB_X],gEcoBiz[b][EB_Y],gEcoBiz[b][EB_Z]);
}
stock bool:EcoValid(playerid)
{
    return gEcoMenu[playerid]>0&&EcoNear(playerid,gEcoMenu[playerid])&&!JobActive(playerid)&&gBankReady[playerid]&&gBankPhase[playerid]==BANK_CLOSED&&gInvState[playerid]==INV_CLOSED&&!gItemAnimTimer[playerid]&&!AccessoryEditing(playerid)&&!CallMode(playerid);
}
stock bool:EcoBusiness(b,&owner,&cash,&stockQty,&price,&salePrice)
{
    new q[224];mysql_format(gDB,q,sizeof q,"SELECT COALESCE(owner_character_id,0) AS owner,cash,stock,price,sale_price FROM private_businesses WHERE id=%d FOR UPDATE",gEcoBiz[b][EB_ID]);
    new Cache:r=mysql_query(gDB,q);new bool:ok=r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1;
    if(ok){cache_get_value_name_int(0,"owner",owner);cache_get_value_name_int(0,"cash",cash);cache_get_value_name_int(0,"stock",stockQty);cache_get_value_name_int(0,"price",price);cache_get_value_name_int(0,"sale_price",salePrice);}
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return ok;
}
stock EcoSnapshot(playerid)
{
    if(!EcoValid(playerid)||!EcoLoad(playerid))return SavanaCefClose(playerid);
    new data[768],context=gEcoMenu[playerid],b=context-3;
    gEcoRevision[playerid]++;
    if(EcoBizSlot(b))
    {
        new ownerName[25],zone[32],item=gEcoBiz[b][EB_ITEM];CharDisplayName(gEcoBizOwner[b],ownerName,sizeof ownerName);
        AddressZone(gEcoBiz[b][EB_X],gEcoBiz[b][EB_Y],zone,sizeof zone);
        format(data,sizeof data,"{\"mode\":3,\"id\":%d,\"address\":%d,\"zone\":\"%s\",\"name\":\"%s\",\"item\":%d,\"owner\":%d,\"ownerName\":\"%s\",\"mine\":%d,\"cash\":%d,\"stock\":%d,\"price\":%d,\"sale\":%d,\"cost\":%d,\"bank\":%d,\"preset\":%d,\"inside\":%d,\"locked\":%d,\"fee\":%d,\"exitNear\":%d,\"rev\":%d}",gEcoBiz[b][EB_ID],gEcoBiz[b][EB_ADDRESS],zone,gEcoBizName[b],item,gEcoBiz[b][EB_OWNER],ownerName,gEcoBiz[b][EB_OWNER]==gCharId[playerid],gEcoBiz[b][EB_CASH],gEcoBiz[b][EB_STOCK],gEcoBiz[b][EB_PRICE],gEcoBiz[b][EB_SALE],gEcoBizCost[item],gBankBalance[playerid],gEcoBiz[b][EB_PRESET],EcoBizInside(playerid,b),gEcoBiz[b][EB_LOCK],gEcoBiz[b][EB_FEE],EcoBizExitNear(playerid,b),gEcoRevision[playerid]);
    }
    else format(data,sizeof data,"{\"mode\":%d,\"seconds\":%d,\"jobs\":%d,\"paydays\":%d,\"bank\":%d,\"rev\":%d}",context,gEcoSeconds[playerid],gEcoJobs[playerid],gEcoPaydays[playerid],gBankBalance[playerid],gEcoRevision[playerid]);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:economy",CEF_STR(data));return 1;
}
stock EcoOpen(playerid,context)
{
    if(!EcoNear(playerid,context)||!AdminIdle(playerid)||JobActive(playerid)||!gBankReady[playerid]||!EcoLoad(playerid))return EcoNotice(playerid,"Once mevcut islemi tamamla.");
    gEcoMenu[playerid]=context;return SavanaCefOpenMode(playerid,ECO_MODE);
}
stock EcoInteract(playerid)
{
    if(!InvCanOpen(playerid)||JobActive(playerid))return 0;
    if(EcoNear(playerid,1)){EcoOpen(playerid,1);return 1;}
    new b=EcoBizNear(playerid);
    if(b>=0)
    {
        EcoOpen(playerid,b+3);return 1;
    }
    return 0;
}
stock EcoAbort(playerid,const message[])
{
    InvSQL("ROLLBACK");EcoNotice(playerid,message);return EcoSnapshot(playerid);
}
stock EcoBizAction(playerid,action,amount)
{
    new b=gEcoMenu[playerid]-3;
    if(!EcoBizSlot(b)||amount<0||amount>1000000)return EcoSnapshot(playerid);
    if(action==9||action==10)
    {
        if(!EcoBizMove(playerid,b,action==9))return EcoSnapshot(playerid);
        return 1;
    }
    new id=gEcoBiz[b][EB_ID],item=gEcoBiz[b][EB_ITEM];
    if(action==11||action==12||action==13)
    {
        if(gEcoBiz[b][EB_OWNER]!=gCharId[playerid])return EcoNotice(playerid,"Is yeri sahibi gerekli.");
        new change[320];
        if(action==11)mysql_format(gDB,change,sizeof change,"UPDATE private_businesses SET locked=%d WHERE id=%d AND owner_character_id=%d",!gEcoBiz[b][EB_LOCK],id,gCharId[playerid]);
        else
        {
            if(!EcoBizInside(playerid,b))return EcoNotice(playerid,"Bu ayar ic mekanda yapilir.");
            if(action==12)
            {
                if(amount<100||amount>500)return EcoNotice(playerid,"Giris ucreti $100-$500 olmali.");
                mysql_format(gDB,change,sizeof change,"UPDATE private_businesses SET entry_fee=%d WHERE id=%d AND owner_character_id=%d",amount,id,gCharId[playerid]);
            }
            else
            {
                new Float:x,Float:y,Float:z,Float:a;GetPlayerPos(playerid,x,y,z);GetPlayerFacingAngle(playerid,a);
                if(!EcoBusinessPosition(GetPlayerVirtualWorld(playerid),GetPlayerInterior(playerid),x,y,z))return EcoNotice(playerid,"Gecerli ic mekan konumu gerekli.");
                mysql_format(gDB,change,sizeof change,"UPDATE private_businesses SET entry_custom=1,entry_x=%f,entry_y=%f,entry_z=%f,entry_a=%f WHERE id=%d AND owner_character_id=%d",x,y,z,a,id,gCharId[playerid]);
                if(!InvSQL(change))return EcoNotice(playerid,"Kapi kaydedilemedi.");
                gEcoBiz[b][EB_CUSTOM]=1;gEcoBiz[b][EB_ENTRY_X]=x;gEcoBiz[b][EB_ENTRY_Y]=y;gEcoBiz[b][EB_ENTRY_Z]=z;gEcoBiz[b][EB_ENTRY_A]=a;
                EcoBizRefreshViewers(b,playerid);return EcoSnapshot(playerid);
            }
        }
        if(!InvSQL(change))return EcoNotice(playerid,"Ayar kaydedilemedi.");
        if(action==11){gEcoBiz[b][EB_LOCK]=!gEcoBiz[b][EB_LOCK];EcoBizLabel(b);}
        else gEcoBiz[b][EB_FEE]=amount;
        EcoBizRefreshViewers(b,playerid);return EcoSnapshot(playerid);
    }
    if(action!=2&&action!=5)return EcoNotice(playerid,"Eski stok ve satis sistemi kapatildi.");
    if(action==5&&!EcoBizInside(playerid,b))return EcoNotice(playerid,"Kasaya is yeri icinden erisilir.");
    if(!InvSQL("START TRANSACTION")){EcoNotice(playerid,"Veritabani mesgul.");return EcoSnapshot(playerid);}
    new owner,cash,stockQty,price,salePrice,pc,pb,q[320],total,tax;
    if(!EcoBusiness(b,owner,cash,stockQty,price,salePrice))return EcoAbort(playerid,"Veri okunamadi.");
    if(action!=4&&!MarketWallet(playerid,pc,pb))return EcoAbort(playerid,"Banka okunamadi.");
    switch(action)
    {
        case 2:
        {
            if(owner||pb<salePrice||EcoBizInside(playerid,b))return EcoAbort(playerid,"Is yeri satilik degil veya bakiye yetersiz.");
            pb-=salePrice;owner=gCharId[playerid];
            mysql_format(gDB,q,sizeof q,"UPDATE private_businesses SET owner_character_id=%d WHERE id=%d AND owner_character_id IS NULL",owner,id);
        }
        case 3:
        {
            if(owner!=gCharId[playerid]||amount<1||amount>100||stockQty+amount>1000||pb<amount*gEcoBizCost[item])return EcoAbort(playerid,"Yetki, stok veya bakiye yetersiz.");
            pb-=amount*gEcoBizCost[item];stockQty+=amount;
            mysql_format(gDB,q,sizeof q,"UPDATE private_businesses SET stock=stock+%d WHERE id=%d",amount,id);
        }
        case 4:
        {
            if(owner!=gCharId[playerid]||amount<gEcoBizCost[item]||amount>gEcoBizCost[item]*5||amount==price)return EcoAbort(playerid,"Gecersiz fiyat.");
            price=amount;
            mysql_format(gDB,q,sizeof q,"UPDATE private_businesses SET price=%d WHERE id=%d",amount,id);
        }
        case 5:
        {
            if(owner!=gCharId[playerid]||amount<1||amount>cash||pb>BANK_MAX-amount)return EcoAbort(playerid,"Kasa veya bakiye siniri.");
            pb+=amount;cash-=amount;
            mysql_format(gDB,q,sizeof q,"UPDATE private_businesses SET cash=cash-%d WHERE id=%d AND cash>=%d",amount,id,amount);
        }
        case 6:
        {
            total=salePrice*60/100;
            if(owner!=gCharId[playerid]||cash!=0||pb>BANK_MAX-total||EcoBizInside(playerid,b)||EcoBizOccupied(b))return EcoAbort(playerid,"Kasa ve interior bos olmali; disarida olun.");
            pb+=total;owner=0;stockQty=0;price=gEcoBizCost[item]*2;
            mysql_format(gDB,q,sizeof q,"UPDATE private_businesses SET owner_character_id=NULL,stock=0,price=%d WHERE id=%d AND owner_character_id=%d AND cash=0",price,id,gCharId[playerid]);
        }
        case 7:
        {
            if(!owner||owner==gCharId[playerid]||amount<1||amount>100||amount>stockQty)return EcoAbort(playerid,"Stok veya is yeri uygun degil.");
            total=price*amount;tax=total*5/100;
            if(pb<total||cash>BANK_MAX-(total-tax)||!InvSeedSync(playerid)||!InvReadRows(playerid,true)||gInvQuantity[playerid][item]+amount>100||InvWeight(playerid)+gInvGrams[item]*amount>INV_CAPACITY)return EcoAbort(playerid,"Bakiye, kasa veya envanter yetersiz.");
            pb-=total;cash+=total-tax;stockQty-=amount;
            if(!InvAdjust(playerid,item,amount)||!EcoLedger(playerid,3,id,total,tax))return EcoAbort(playerid,"Alisveris kaydedilemedi.");
            mysql_format(gDB,q,sizeof q,"UPDATE private_businesses SET stock=stock-%d,cash=cash+%d WHERE id=%d AND stock>=%d",amount,total-tax,id,amount);
        }
        default:return EcoAbort(playerid,"Gecersiz islem.");
    }
    if((action==2&&!GovernmentPost(playerid,salePrice,"business_sale",id))||(action==3&&!GovernmentPost(playerid,amount*gEcoBizCost[item],"business_stock",id))||(action==6&&!GovernmentPost(playerid,-total,"business_buyback",id)))return EcoAbort(playerid,"Devlet kasasi islemi reddedildi.");
    if(!InvSQL(q,1)||(action!=4&&!MarketWriteWallet(playerid,pc,pb))||!InvSQL("COMMIT"))return EcoAbort(playerid,"Islem tamamlanamadi.");
    new bool:ownerChanged=gEcoBiz[b][EB_OWNER]!=owner;
    gEcoBiz[b][EB_OWNER]=owner;gEcoBiz[b][EB_CASH]=cash;gEcoBiz[b][EB_STOCK]=stockQty;gEcoBiz[b][EB_PRICE]=price;gEcoBiz[b][EB_SALE]=salePrice;
    if(ownerChanged){if(owner)format(gEcoBizOwner[b],25,"%s",gCharName[playerid]);else gEcoBizOwner[b][0]=EOS;EcoBizLabel(b);}
    if(action!=4)MarketWalletHUD(playerid,pc,pb);
    EcoBizRefreshViewers(b,playerid);
    EcoNotice(playerid,"Islem tamamlandi.");return EcoSnapshot(playerid);
}
stock EcoJobCheckpoint(playerid)
{
    new j=gEcoJob[playerid]-1,p=gEcoPoint[playerid];
    SetPlayerCheckpoint(playerid,gEcoRoutes[j][p][0],gEcoRoutes[j][p][1],gEcoRoutes[j][p][2],gEcoVehicle[playerid]?5.0:2.5);
    new line[96];format(line,sizeof line,"%s | Durak %d/%d. Isaretli noktaya git.",gEcoJobNames[j],p+1,ECO_ROUTE_POINTS);return EcoNotice(playerid,line);
}
stock EcoJobStart(playerid,j)
{
    if(!EcoValid(playerid)||gEcoMenu[playerid]!=1||j<0||j>=ECO_JOB_COUNT||JobActive(playerid))return EcoSnapshot(playerid);
    if(BetaMedicalDuty(playerid))return EcoNotice(playerid,"Once saglik gorevini bitir.");
    if(gTaxiRequest[playerid]||gTaxiDriver[playerid])return EcoNotice(playerid,"Once taksi cagrini iptal et.");
    new vid=0;
    if(gEcoJobModels[j])
    {
        if(!CityCanDrive(playerid))return EcoNotice(playerid,"Ehliyet askida.");
        if(!InvSeedSync(playerid)||!InvReadRows(playerid,false)||!gInvQuantity[playerid][_:INV_DRIVER]){EcoNotice(playerid,"Bu meslek icin ehliyet gerekli.");return EcoSnapshot(playerid);}
        // Reserve an available parking bay instead of spawning on another working player's vehicle.
        new bay=EcoFreeBay();
        if(bay<0){EcoNotice(playerid,"Meslek arac alaninda yer yok.");return EcoSnapshot(playerid);}
        vid=CreateVehicle(gEcoJobModels[j],ECO_HUB_X+float(bay%4)*5.0,ECO_HUB_Y+10.0+float(bay/4)*10.0,ECO_HUB_Z,90.0,1,1,-1);
        if(vid<=0||vid>MAX_VEHICLES){EcoNotice(playerid,"Meslek araci olusturulamadi.");return EcoSnapshot(playerid);}
        SetVehicleParamsEx(vid,1,0,0,0,0,0,0);
    }
    SavanaCefClose(playerid);WeaponHolster(playerid);
    gEcoJob[playerid]=j+1;gEcoVehicle[playerid]=vid;gEcoPoint[playerid]=0;
    gEcoDeadline[playerid]=gettime()+ECO_JOB_TIMEOUT;gEcoNextPoint[playerid]=gettime()+5;gEcoJobGeneration[playerid]=gGeneration[playerid];
    if(vid)gEcoVehicleOwner[vid]=playerid+1;
    if(vid&&!PutPlayerInVehicle(playerid,vid,0))return EcoJobCancel(playerid,"Meslek aracina binilemedi.");
    if(j==TAXI_JOB-1){TaxiHud(playerid);return EcoNotice(playerid,"Taksi vardiyasi basladi. /taksiliste, /taksikabul ID, /meslekiptal.");}
    return EcoJobCheckpoint(playerid);
}
stock bool:EcoJobNearPoint(playerid)
{
    new j=gEcoJob[playerid]-1,p=gEcoPoint[playerid];
    if(j<0||j>=TAXI_JOB-1||p<0||p>=ECO_ROUTE_POINTS)return false;
    return IsPlayerInRangeOfPoint(playerid,5.5,gEcoRoutes[j][p][0],gEcoRoutes[j][p][1],gEcoRoutes[j][p][2]);
}
stock bool:EcoJobCanWork(playerid,bool:nearChecked=false)
{
    new j=gEcoJob[playerid]-1,vid=gEcoVehicle[playerid],playerState=_:GetPlayerState(playerid);
    if((!nearChecked&&!EcoJobNearPoint(playerid))||MedicalBlocked(playerid)||LawRestricted(playerid)||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return false;
    if(j==1||j==2)
    {
        if(!IsValidVehicle(vid)||playerState!=_:PLAYER_STATE_ONFOOT)return false;
        new Float:x,Float:y,Float:z;GetVehiclePos(vid,x,y,z);
        return IsPlayerInRangeOfPoint(playerid,12.0,x,y,z);
    }
    if(j==4)return playerState==_:PLAYER_STATE_ONFOOT;
    return vid&&IsValidVehicle(vid)&&playerState==_:PLAYER_STATE_DRIVER&&GetPlayerVehicleID(playerid)==vid&&ExamSpeed(vid)<2.0;
}
stock EcoJobProgress(playerid)
{
    if(!JobActive(playerid))return 0;
    new j=gEcoJob[playerid]-1,now=gettime();
    if(!CharacterReady(playerid)||MedicalBlocked(playerid)||LawRestricted(playerid)||gGeneration[playerid]!=gEcoJobGeneration[playerid]||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0||ExamActive(playerid))return EcoJobCancel(playerid,"Meslek iptal edildi.");
    if(j==TAXI_JOB-1)return 1; // Taxi has no scripted checkpoints or state payout.
    if(now>=gEcoDeadline[playerid])return EcoJobCancel(playerid,"Meslek suresi doldu.");
    if(!EcoJobNearPoint(playerid)){gEcoWorkUntil[playerid]=0;gEcoArrival[playerid]=0;return 1;}
    if(!gEcoArrival[playerid])
    {
        gEcoArrival[playerid]=1;
        switch(j)
        {
            case 0:EcoNotice(playerid,"Kamyon | Dur ve yuk islemini yapmak icin Y'ye bas.");
            case 1:EcoNotice(playerid,"Cop | Aractan in, toplama noktasinda Y'ye bas.");
            case 2:EcoNotice(playerid,"Kargo | Aractan in, teslimat noktasinda Y'ye bas.");
            case 3:EcoNotice(playerid,"Otobus | Durakta dur, Y ile yolcu bekle.");
            case 4:EcoNotice(playerid,"Balikcilik | Y ile balik tutmaya basla.");
        }
    }
    if(gEcoWorkUntil[playerid]&&!EcoJobCanWork(playerid,true)){gEcoWorkUntil[playerid]=0;EcoNotice(playerid,"Islem kesildi; durakta Y ile yeniden basla.");}
    return 1;
}
stock EcoJobKey(playerid)
{
    if(!JobActive(playerid)||gEcoJob[playerid]==TAXI_JOB)return 1;
    new j=gEcoJob[playerid]-1,p=gEcoPoint[playerid],now=gettime();
    if(now>=gEcoDeadline[playerid]||gEcoJobGeneration[playerid]!=gGeneration[playerid]||!EcoJobCanWork(playerid)||now<gEcoNextPoint[playerid])return 1;
    if(!gEcoWorkUntil[playerid])
    {
        gEcoWorkUntil[playerid]=now+gEcoJobDuration[j];
        SendClientMessage(playerid,COLOR_INFO,"Savana | %s islemi: %d saniye bekle, sonra Y.",gEcoJobNames[j],gEcoJobDuration[j]);return 1;
    }
    if(now<gEcoWorkUntil[playerid])return EcoNotice(playerid,"Islemin bitmesini bekle.");
    if(p==ECO_ROUTE_POINTS-1)
    {
        if(EcoPay(playerid,1,j+1,gEcoJobGross[j]))return EcoJobCancel(playerid);
        gEcoNextPoint[playerid]=now+10;return EcoNotice(playerid,"Kazanc kaydedilemedi. Daha sonra Y ile tekrar dene.");
    }
    gEcoPoint[playerid]++;gEcoWorkUntil[playerid]=0;gEcoArrival[playerid]=0;gEcoNextPoint[playerid]=now+5;
    return EcoJobCheckpoint(playerid);
}
stock EcoJobState(playerid,PLAYER_STATE:nextState,PLAYER_STATE:oldState)
{
    if(JobActive(playerid)&&gEcoVehicle[playerid]&&oldState==PLAYER_STATE_DRIVER&&nextState!=PLAYER_STATE_DRIVER)
    {
        if(!((gEcoJob[playerid]==2||gEcoJob[playerid]==3)&&(nextState==PLAYER_STATE_ONFOOT||nextState==PLAYER_STATE_EXIT_VEHICLE)&&EcoJobNearPoint(playerid)))EcoJobCancel(playerid,"Meslek aracindan indin.");
    }
    if(nextState==PLAYER_STATE_DRIVER)
    {
        new vid=GetPlayerVehicleID(playerid);
        new owner=EcoVehicleOwner(vid);
        if(owner>=0&&owner!=playerid){RemovePlayerFromVehicle(playerid);EcoNotice(playerid,"Bu arac baska bir calisana ait.");}
    }
    return 1;
}
stock EcoVehicleDeath(vehicleid)
{
    new owner=EcoVehicleOwner(vehicleid);
    if(owner>=0){EcoJobCancel(owner,"Meslek araci kullanilamaz durumda.");return 1;}
    return 0;
}
public SavanaCefEcoEvent(playerid,browserid,action,amount,revision)
{
    if(!SavanaCefValid(playerid,browserid)||gCefMode[playerid]!=ECO_MODE||!gCefPage[playerid])return 1;
    if(revision!=gEcoRevision[playerid])return EcoSnapshot(playerid);
    new now=GetTickCount();if(gEcoActionTick[playerid]&&now-gEcoActionTick[playerid]<400)return EcoSnapshot(playerid);
    gEcoActionTick[playerid]=now;gEcoRevision[playerid]++;
    if(action==8)return EcoSnapshot(playerid);
    if(action==1&&gEcoMenu[playerid]==1)return EcoJobStart(playerid,amount);
    if(gEcoMenu[playerid]>=3)return EcoBizAction(playerid,action,amount);
    return EcoSnapshot(playerid);
}
stock EcoCommand(playerid,const cmdtext[])
{
    if(TaxiCommand(playerid,cmdtext))return 1;
    if(EcoBizAdminCommand(playerid,cmdtext))return 1;
    if(!strcmp(cmdtext,"/ekonomi",true))return EcoOpen(playerid,2);
    if(!strcmp(cmdtext,"/meslekiptal",true)){if(JobActive(playerid))return EcoJobCancel(playerid,"Meslek iptal edildi.");return EcoNotice(playerid,"Aktif meslek yok.");}
    new cursor,cmd[24],op;
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/meslekgoto",true))op=1;
    else if(!strcmp(cmd,"/paydaytest",true))op=3;
    else return 0;
    if(AdminLevel(playerid)<ADMIN_OWNER||!AdminIdle(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT)return EcoNotice(playerid,"Yonetici yetkisi ve bos islem gerekli.");
    if(!AdminEnd(cmdtext,cursor))return EcoNotice(playerid,"Gecersiz komut.");
    if(op==3)
    {
        if(!EcoLoad(playerid)||!InvSQL("START TRANSACTION"))return EcoNotice(playerid,"Veritabani mesgul.");
        new q[192];mysql_format(gDB,q,sizeof q,"UPDATE character_economy SET active_seconds=3595 WHERE character_id=%d AND active_seconds=%d",gCharId[playerid],gEcoSaved[playerid]);
        if((gEcoSaved[playerid]!=3595&&!InvSQL(q,1))||!AdminAudit(playerid,playerid,"paydaytest",3595)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return EcoNotice(playerid,"Test kaydedilemedi.");}
        gEcoSeconds[playerid]=3595;gEcoSaved[playerid]=3595;return EcoNotice(playerid,"Payday test: yaklasik 5 saniye kaldi.");
    }
    return AdminMove(playerid,playerid,ECO_HUB_X,ECO_HUB_Y,ECO_HUB_Z,0.0,"meslekgoto");
}
stock EcoStart()
{
    if(!DatabaseReady())return 0;
    // Law, taxi and payday must keep ticking even if the business catalogue fails.
    gEcoTimer=SetTimer("EconomyTick",1000,true);
    if(!gEcoTimer||!EcoBizLoad()){gEcoBizNextId=0;return 0;}
    CreatePickup(1239,1,ECO_HUB_X,ECO_HUB_Y,ECO_HUB_Z,0);
    Create3DTextLabel("Savana | Meslek merkezi - Y",0xD2B578FF,ECO_HUB_X,ECO_HUB_Y,ECO_HUB_Z+0.6,18.0,0);
    return 1;
}
stock EcoStop()
{
    if(gEcoTimer)KillTimer(gEcoTimer);gEcoTimer=0;
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(gEcoChar[i]||JobActive(i))EcoReset(i);
    for(new b;b<ECO_BIZ_MAX;b++)if(gEcoBiz[b][EB_ID])EcoBizRemoveMarkers(b);
    return 1;
}
public EconomyTick()
{
    new started=GetTickCount(),players,phase=gEcoPhase,now=gettime();gEcoPhase=(gEcoPhase+1)%60;
    for(new i,limit=PlayerSlotLimit();i<limit;i++)
    {
        if(!gEcoChar[i]&&!JobActive(i)&&!gEcoMenu[i]&&!gLawChar[i])continue;
        if(!CharacterReady(i)||!IsPlayerConnected(i))continue;
        players++;BetaTick(i,now,phase);
        if(LawRestricted(i))LawTick(i,now);
        if(JobActive(i))EcoJobProgress(i);
        if(gTaxiRequest[i]||gTaxiCustomer[i])TaxiTick(i,now);
        if(gCefMode[i]==ECO_MODE&&!EcoValid(i))SavanaCefClose(i);
        if(gEcoChar[i]!=gCharId[i]||!gBankReady[i]||MedicalBlocked(i)||LawRestricted(i)||ExamActive(i))continue;
        if(gEcoSeconds[i]<ECO_PAYDAY_SECONDS)gEcoSeconds[i]++;
        if(gEcoSeconds[i]>=ECO_PAYDAY_SECONDS&&phase%5==i%5){EcoPay(i,2,0,ECO_PAYDAY_GROSS);continue;}
        if(phase==i%60)EcoSave(i);
    }
    BetaPerformance(started,players);return 1;
}

