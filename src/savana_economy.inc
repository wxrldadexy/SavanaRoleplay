// v0.18-v0.20. Job progress is session-local; rewards, businesses and playtime are SQL-authoritative.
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
new const gEcoJobGross[ECO_JOB_COUNT]={340,280,240,300,180,260};
// Public-world routes. Actual location and driver are revalidated at every checkpoint.
new const Float:gEcoRoutes[ECO_JOB_COUNT][ECO_ROUTE_POINTS][3]={
 {{2216.0,-2214.0,13.5},{2491.0,-2117.0,13.5},{2302.0,-1931.0,13.5},{2123.0,-2117.0,13.5}},
 {{2082.0,-1808.0,13.5},{1945.0,-1761.0,13.5},{1835.0,-1920.0,13.5},{2123.0,-2117.0,13.5}},
 {{2229.0,-1807.0,13.5},{2400.0,-1658.0,13.5},{2490.0,-1927.0,13.5},{2123.0,-2117.0,13.5}},
 {{1969.0,-1809.0,13.5},{1818.0,-1595.0,13.5},{1479.0,-1738.0,13.5},{2123.0,-2117.0,13.5}},
 {{835.0,-2088.0,12.8},{847.0,-2098.0,12.8},{859.0,-2108.0,12.8},{835.0,-2088.0,12.8}},
 {{1945.0,-1760.0,13.5},{1834.0,-1841.0,13.5},{1700.0,-1950.0,13.5},{2123.0,-2117.0,13.5}}
};
new gEcoChar[MAX_PLAYERS],gEcoSeconds[MAX_PLAYERS],gEcoSaved[MAX_PLAYERS],gEcoJobs[MAX_PLAYERS],gEcoPaydays[MAX_PLAYERS];
new gEcoMenu[MAX_PLAYERS],gEcoRevision[MAX_PLAYERS],gEcoActionTick[MAX_PLAYERS];
new gEcoJob[MAX_PLAYERS],gEcoVehicle[MAX_PLAYERS],gEcoPoint[MAX_PLAYERS],gEcoDeadline[MAX_PLAYERS],gEcoNextPoint[MAX_PLAYERS],gEcoJobGeneration[MAX_PLAYERS];
new gEcoTimer,gEcoPhase;
forward EconomyTick();
#include <savana_business>
stock EcoNotice(playerid,const message[])
{
    SendClientMessage(playerid,COLOR_INFO,"Savana | %s",message);
    SavanaCefNotice(playerid,message);return 1;
}
stock bool:JobActive(playerid){return gEcoJob[playerid]>0;}
stock EcoJobCancel(playerid,const message[]="")
{
    new vid=gEcoVehicle[playerid];new bool:active=JobActive(playerid);
    gEcoJob[playerid]=0;gEcoVehicle[playerid]=0;gEcoPoint[playerid]=0;gEcoDeadline[playerid]=0;gEcoNextPoint[playerid]=0;
    if(active&&IsPlayerConnected(playerid))DisablePlayerCheckpoint(playerid);
    if(vid&&IsValidVehicle(vid))DestroyVehicle(vid);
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
    EcoJobCancel(playerid);EcoSave(playerid);EcoRelease(playerid);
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
        new ownerName[25],item=gEcoBiz[b][EB_ITEM];CharDisplayName(gEcoBizOwner[b],ownerName,sizeof ownerName);
        format(data,sizeof data,"{\"mode\":3,\"id\":%d,\"name\":\"%s\",\"item\":%d,\"owner\":%d,\"ownerName\":\"%s\",\"mine\":%d,\"cash\":%d,\"stock\":%d,\"price\":%d,\"sale\":%d,\"cost\":%d,\"bank\":%d,\"preset\":%d,\"inside\":%d,\"rev\":%d}",gEcoBiz[b][EB_ID],gEcoBizName[b],item,gEcoBiz[b][EB_OWNER],ownerName,gEcoBiz[b][EB_OWNER]==gCharId[playerid],gEcoBiz[b][EB_CASH],gEcoBiz[b][EB_STOCK],gEcoBiz[b][EB_PRICE],gEcoBiz[b][EB_SALE],gEcoBizCost[item],gBankBalance[playerid],gEcoBiz[b][EB_PRESET],EcoBizInside(playerid,b),gEcoRevision[playerid]);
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
        new p=gEcoBiz[b][EB_PRESET];
        if(EcoBizInside(playerid,b)&&IsPlayerInRangeOfPoint(playerid,2.0,gEcoBizDoor[p][0],gEcoBizDoor[p][1],gEcoBizDoor[p][2]))return EcoBizMove(playerid,b,false);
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
    new vid=0;
    if(gEcoJobModels[j])
    {
        // Reserve an available parking bay instead of spawning on another working player's vehicle.
        new bay=-1;
        for(new n;n<8;n++)
        {
            new bool:free=true,Float:x=ECO_HUB_X+float(n%4)*5.0,Float:y=ECO_HUB_Y+10.0+float(n/4)*10.0;
            for(new i,limit=PlayerSlotLimit();i<limit;i++)if(gEcoVehicle[i]&&IsValidVehicle(gEcoVehicle[i])){new Float:a,Float:b,Float:c;GetVehiclePos(gEcoVehicle[i],a,b,c);if(floatabs(a-x)<4.0&&floatabs(b-y)<7.0){free=false;break;}}
            if(free){bay=n;break;}
        }
        if(bay<0){EcoNotice(playerid,"Meslek arac alaninda yer yok.");return EcoSnapshot(playerid);}
        vid=CreateVehicle(gEcoJobModels[j],ECO_HUB_X+float(bay%4)*5.0,ECO_HUB_Y+10.0+float(bay/4)*10.0,ECO_HUB_Z,90.0,1,1,-1);
        if(!vid||vid==INVALID_VEHICLE_ID){EcoNotice(playerid,"Meslek araci olusturulamadi.");return EcoSnapshot(playerid);}
        SetVehicleParamsEx(vid,1,0,0,0,0,0,0);
    }
    SavanaCefClose(playerid);WeaponHolster(playerid);
    gEcoJob[playerid]=j+1;gEcoVehicle[playerid]=vid;gEcoPoint[playerid]=0;
    gEcoDeadline[playerid]=gettime()+ECO_JOB_TIMEOUT;gEcoNextPoint[playerid]=gettime()+5;gEcoJobGeneration[playerid]=gGeneration[playerid];
    if(vid&&!PutPlayerInVehicle(playerid,vid,0))return EcoJobCancel(playerid,"Meslek aracina binilemedi.");
    return EcoJobCheckpoint(playerid);
}
stock EcoJobProgress(playerid)
{
    if(!JobActive(playerid))return 0;
    new j=gEcoJob[playerid]-1,p=gEcoPoint[playerid],vid=gEcoVehicle[playerid],now=gettime();
    if(!CharacterReady(playerid)||MedicalBlocked(playerid)||gGeneration[playerid]!=gEcoJobGeneration[playerid]||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0||now>=gEcoDeadline[playerid]||ExamActive(playerid))return EcoJobCancel(playerid,"Meslek iptal edildi.");
    if(vid&&(!IsValidVehicle(vid)||GetPlayerState(playerid)!=PLAYER_STATE_DRIVER||GetPlayerVehicleID(playerid)!=vid))return 1;
    if(!vid&&GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT)return 1;
    if(now<gEcoNextPoint[playerid]||!IsPlayerInRangeOfPoint(playerid,vid?5.5:2.5,gEcoRoutes[j][p][0],gEcoRoutes[j][p][1],gEcoRoutes[j][p][2]))return 1;
    if(p==ECO_ROUTE_POINTS-1)
    {
        // Pawn callbacks and the synchronous transaction cannot interleave. End only after
        // the committed payout; on a failed write keep the final checkpoint retryable.
        if(EcoPay(playerid,1,j+1,gEcoJobGross[j]))return EcoJobCancel(playerid);
        gEcoNextPoint[playerid]=now+10;
        return EcoNotice(playerid,"Kazanc kaydedilemedi; banka bakiyeni kontrol et. Tekrar denenecek.");
    }
    gEcoPoint[playerid]++;gEcoNextPoint[playerid]=now+(vid?5:10);return EcoJobCheckpoint(playerid);
}
stock EcoJobState(playerid,PLAYER_STATE:nextState,PLAYER_STATE:oldState)
{
    if(JobActive(playerid)&&gEcoVehicle[playerid]&&oldState==PLAYER_STATE_DRIVER&&nextState!=PLAYER_STATE_DRIVER)EcoJobCancel(playerid,"Meslek aracindan indin.");
    if(nextState==PLAYER_STATE_DRIVER)
    {
        new vid=GetPlayerVehicleID(playerid);
        for(new i,limit=PlayerSlotLimit();i<limit;i++)if(i!=playerid&&gEcoVehicle[i]&&gEcoVehicle[i]==vid){RemovePlayerFromVehicle(playerid);EcoNotice(playerid,"Bu arac baska bir calisana ait.");break;}
    }
    return 1;
}
stock EcoVehicleDeath(vehicleid)
{
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(gEcoVehicle[i]&&gEcoVehicle[i]==vehicleid){EcoJobCancel(i,"Meslek araci kullanilamaz durumda.");return 1;}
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
    if(!DatabaseReady()||!EcoBizLoad()){gEcoBizNextId=0;return 0;}
    CreatePickup(1239,1,ECO_HUB_X,ECO_HUB_Y,ECO_HUB_Z,0);
    Create3DTextLabel("Savana | Meslek merkezi - Y",0xD2B578FF,ECO_HUB_X,ECO_HUB_Y,ECO_HUB_Z+0.6,18.0,0);
    gEcoTimer=SetTimer("EconomyTick",1000,true);return gEcoTimer!=0;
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
    new phase=gEcoPhase;gEcoPhase=(gEcoPhase+1)%60;
    for(new i,limit=PlayerSlotLimit();i<limit;i++)
    {
        if(!gEcoChar[i]&&!JobActive(i)&&!gEcoMenu[i])continue;
        if(!CharacterReady(i)||!IsPlayerConnected(i))continue;
        if(JobActive(i))EcoJobProgress(i);
        if(gCefMode[i]==ECO_MODE&&!EcoValid(i))SavanaCefClose(i);
        if(gEcoChar[i]!=gCharId[i]||!gBankReady[i]||MedicalBlocked(i)||ExamActive(i))continue;
        if(gEcoSeconds[i]<ECO_PAYDAY_SECONDS)gEcoSeconds[i]++;
        if(gEcoSeconds[i]>=ECO_PAYDAY_SECONDS&&phase%5==i%5){EcoPay(i,2,0,ECO_PAYDAY_GROSS);continue;}
        if(phase==i%60)EcoSave(i);
    }
    return 1;
}
