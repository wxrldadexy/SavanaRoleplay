// Player-to-player dispatch. All references are session-local and matched in both directions.
#define TAXI_JOB (6)
#define TAXI_MAX_FARE (500)
new gTaxiRequest[MAX_PLAYERS],gTaxiRequesterGen[MAX_PLAYERS],gTaxiDriver[MAX_PLAYERS],gTaxiCustomer[MAX_PLAYERS];
new gTaxiStarted[MAX_PLAYERS],gTaxiWait[MAX_PLAYERS],gTaxiMetres[MAX_PLAYERS],gTaxiCap[MAX_PLAYERS],gTaxiFare[MAX_PLAYERS],gTaxiPickupTick[MAX_PLAYERS],gTaxiSampleAt[MAX_PLAYERS];
new Float:gTaxiLast[MAX_PLAYERS][3],Float:gTaxiDistance[MAX_PLAYERS];
#define TAXI_GPS_ICON (55)
new gTaxiDestX[MAX_PLAYERS],gTaxiDestY[MAX_PLAYERS],gTaxiDestinationActive[MAX_PLAYERS],gTaxiMapAt[MAX_PLAYERS];
new gTaxiHudFare[MAX_PLAYERS],gTaxiHudState[MAX_PLAYERS],gTaxiHudBrowser[MAX_PLAYERS];
stock bool:TaxiOnDuty(playerid)
{
    return playerid>=0&&playerid<MAX_PLAYERS&&gEcoJob[playerid]==TAXI_JOB&&IsPlayerConnected(playerid)&&CharacterReady(playerid)&&!MedicalBlocked(playerid)&&!LawRestricted(playerid)&&GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0&&gEcoVehicle[playerid]&&IsValidVehicle(gEcoVehicle[playerid])&&GetPlayerState(playerid)==PLAYER_STATE_DRIVER&&GetPlayerVehicleID(playerid)==gEcoVehicle[playerid];
}
stock bool:TaxiPhoneInCar(playerid)
{
    if(!CharacterReady(playerid)||MedicalBlocked(playerid)||LawRestricted(playerid)||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return false;
    new d=TaxiPairedDriver(playerid);
    if(TaxiOnDuty(playerid))return ExamSpeed(GetPlayerVehicleID(playerid))<2.0;
    return d>=0&&GetPlayerState(playerid)==PLAYER_STATE_PASSENGER&&GetPlayerVehicleID(playerid)==gEcoVehicle[d];
}
stock bool:TaxiClient(playerid)
{
    return playerid>=0&&playerid<MAX_PLAYERS&&IsPlayerConnected(playerid)&&CharacterReady(playerid)&&!MedicalBlocked(playerid)&&!LawRestricted(playerid)&&gBankReady[playerid]&&!JobActive(playerid)&&!ExamActive(playerid)&&GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0;
}
// A player slot alone is not a session identity.
stock TaxiPairedDriver(playerid)
{
    new d=gTaxiDriver[playerid]-1;
    if(d<0||d>=MAX_PLAYERS||gTaxiCustomer[d]!=playerid+1||gTaxiRequesterGen[playerid]!=gGeneration[playerid])return -1;
    return d;
}
stock TaxiMapEmit(playerid)
{
    if(!IsPlayerConnected(playerid)||gCefMode[playerid]!=9||!gCefPage[playerid])return 1;
    new d=TaxiPairedDriver(playerid),Float:x,Float:y,Float:z,Float:dx,Float:dy,Float:dz,dist;
    GetPlayerPos(playerid,x,y,z);
    if(d>=0){GetPlayerPos(d,dx,dy,dz);dist=floatround(floatsqroot((dx-x)*(dx-x)+(dy-y)*(dy-y)));}
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:taximap",CEF_INT(floatround(x)),CEF_INT(floatround(y)),CEF_INT(_:(d>=0)),CEF_INT(floatround(dx)),CEF_INT(floatround(dy)),CEF_INT(dist),CEF_INT(gTaxiDestX[playerid]),CEF_INT(gTaxiDestY[playerid]),CEF_INT(_:(gTaxiRequest[playerid]!=0)),CEF_INT(_:TaxiOnDuty(playerid)));
    return 1;
}
stock TaxiPhoneSnapshot(playerid)
{
    if(!IsPlayerConnected(playerid)||gCefMode[playerid]!=9||!gCefPage[playerid])return 1;
    new d=TaxiPairedDriver(playerid),name[25],fare;
    new playerState=d>=0?(gTaxiStarted[d]?3:2):(gTaxiRequest[playerid]&&!gTaxiDriver[playerid]?1:0);
    if(d>=0&&playerState>=2)
    {
        CharDisplayName(gCharName[d],name,sizeof name);fare=gTaxiFare[d];
    }
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:taxi",CEF_INT(playerState),CEF_STR(name),CEF_INT(fare));TaxiMapEmit(playerid);return 1;
}
stock TaxiHud(playerid)
{
    if(!gHudPage[playerid]||gCefOpen[playerid]||!IsPlayerConnected(playerid))return 1;
    // A newly opened HUD already hides the meter. No idle event is needed.
    if(gEcoJob[playerid]!=TAXI_JOB&&!gTaxiDriver[playerid]&&!gTaxiHudState[playerid])return 1;
    new playerState,fare,d=TaxiPairedDriver(playerid);
    if(gEcoJob[playerid]==TAXI_JOB){playerState=gTaxiStarted[playerid]?3:gTaxiCustomer[playerid]?2:1;fare=gTaxiFare[playerid];}
    else if(d>=0&&gTaxiStarted[d]){playerState=3;fare=gTaxiFare[d];}
    if(gTaxiHudBrowser[playerid]==gHudBrowser[playerid]&&gTaxiHudState[playerid]==playerState&&gTaxiHudFare[playerid]==fare)return 1;
    gTaxiHudBrowser[playerid]=gHudBrowser[playerid];gTaxiHudState[playerid]=playerState;gTaxiHudFare[playerid]=fare;
    CEF_EmitEvent(playerid,gHudBrowser[playerid],"savana:taximeter",CEF_INT(playerState),CEF_INT(fare));return 1;
}
stock TaxiNotify(playerid,const message[])
{
    if(playerid>=0&&playerid<MAX_PLAYERS&&IsPlayerConnected(playerid))EcoNotice(playerid,message);
    return 1;
}
stock TaxiClearRequest(playerid)
{
    gTaxiRequest[playerid]=0;gTaxiRequesterGen[playerid]=0;gTaxiDriver[playerid]=0;gTaxiDestX[playerid]=0;gTaxiDestY[playerid]=0;
    return 1;
}
stock TaxiDetach(driver,passenger)
{
    gTaxiCustomer[driver]=0;gTaxiStarted[driver]=0;gTaxiWait[driver]=0;gTaxiMetres[driver]=0;gTaxiCap[driver]=0;gTaxiFare[driver]=0;gTaxiDistance[driver]=0.0;gTaxiPickupTick[driver]=0;gTaxiSampleAt[driver]=0;
    if(IsPlayerConnected(driver)){DisablePlayerCheckpoint(driver);RemovePlayerMapIcon(driver,TAXI_GPS_ICON);}
    gTaxiDestinationActive[driver]=0;
    if(passenger>=0&&passenger<MAX_PLAYERS&&gTaxiDriver[passenger]==driver+1){TaxiClearRequest(passenger);TaxiPhoneSnapshot(passenger);TaxiHud(passenger);}
    TaxiHud(driver);
    return 1;
}
stock bool:TaxiPay(driver,passenger,fare,metres,waiting)
{
    if(fare<10||fare>TAXI_MAX_FARE||driver==passenger||gCharId[driver]<=0||gCharId[passenger]<=0||gCharId[driver]==gCharId[passenger]||!DatabaseReady())return false;
    if(!InvSQL("START TRANSACTION"))return false;
    new dc,db,pc,pb,q[256],actual=fare;
    // Single game-thread callbacks and row locks serialize the two wallet updates.
    if(!MarketWallet(passenger,pc,pb)||!MarketWallet(driver,dc,db)){InvSQL("ROLLBACK");return false;}
    if(actual>pb)actual=pb;
    if(actual>BANK_MAX-db)actual=BANK_MAX-db;
    if(actual<10||!MarketWriteWallet(passenger,pc,pb-actual)||!MarketWriteWallet(driver,dc,db+actual)){InvSQL("ROLLBACK");return false;}
    mysql_format(gDB,q,sizeof q,"INSERT INTO taxi_trips(driver_id,passenger_id,metres,waiting_seconds,fare) VALUES(%d,%d,%d,%d,%d)",gCharId[driver],gCharId[passenger],metres,waiting,actual);
    if(!InvSQL(q,1)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return false;}
    if(IsPlayerConnected(passenger)&&gBankReady[passenger])
    {
        MarketWalletHUD(passenger,pc,pb-actual);
        if(gBankPhase[passenger]==BANK_MENU)SavanaCefBankSnapshot(passenger);
        if(gCefMode[passenger]==9&&gCefPage[passenger])PhoneSnapshot(passenger);
    }
    if(IsPlayerConnected(driver)&&gBankReady[driver])
    {
        MarketWalletHUD(driver,dc,db+actual);
        if(gBankPhase[driver]==BANK_MENU)SavanaCefBankSnapshot(driver);
        if(gCefMode[driver]==9&&gCefPage[driver])PhoneSnapshot(driver);
    }
    new line[96];format(line,sizeof line,"Taksi | Yolculuk tamamlandi, bankadan $%d odendi.",actual);
    TaxiNotify(passenger,line);TaxiNotify(driver,line);
    return true;
}
stock TaxiFinish(driver,const message[]="")
{
    if(driver<0||driver>=MAX_PLAYERS||!gTaxiCustomer[driver])return 0;
    new p=gTaxiCustomer[driver]-1,started=gTaxiStarted[driver],fare=gTaxiFare[driver],metres=gTaxiMetres[driver],waiting=gTaxiWait[driver];
    new bool:matched=p>=0&&p<MAX_PLAYERS&&gTaxiDriver[p]==driver+1&&gTaxiRequesterGen[p]==gGeneration[p];
    // Clear before any subsequent game callback can settle a second time.
    TaxiDetach(driver,matched?p:-1);
    if(matched&&started)
    {
        if(!TaxiPay(driver,p,fare,metres,waiting)){TaxiNotify(driver,"Taksi | Odeme tamamlanamadi; para aktarilmadi.");TaxiNotify(p,"Taksi | Odeme tamamlanamadi; para aktarilmadi.");}
    }
    else if(matched)TaxiNotify(p,message[0]?message:"Taksi cagrisi iptal edildi.");
    if(message[0])TaxiNotify(driver,message);
    return 1;
}
stock TaxiResetPlayer(playerid)
{
    if(gTaxiCustomer[playerid])TaxiFinish(playerid,"Taksi | Vardiya sona erdi.");
    new d=TaxiPairedDriver(playerid);
    if(d>=0)TaxiFinish(d,"Taksi | Yolculuk sona erdi.");
    TaxiClearRequest(playerid);gTaxiHudBrowser[playerid]=0;
    return 1;
}
stock TaxiRequest(playerid,x,y)
{
    if(!TaxiClient(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||gTaxiRequest[playerid]||gTaxiDriver[playerid]||gBankBalance[playerid]<10)return TaxiNotify(playerid,"Taksi | Yaya olmalisin, bankada en az $10 gerekli.");
    if(x< -2990||x>2990||y< -2990||y>2990)return TaxiNotify(playerid,"Taksi | Hedef gecersiz.");
    new found;
    for(new i,limit=PlayerSlotLimit();i<limit;i++)
    {
        if(i==playerid||!TaxiOnDuty(i)||gTaxiCustomer[i]||gAccountId[i]==gAccountId[playerid])continue;
        if(!found){gTaxiRequest[playerid]=gettime()+120;gTaxiRequesterGen[playerid]=gGeneration[playerid];gTaxiDestX[playerid]=x;gTaxiDestY[playerid]=y;}
        found++;
        SendClientMessage(i,COLOR_INFO,"Taksi | Yeni musteri: %s (ID %d) /taksikabul %d",gCharName[playerid],playerid,playerid);
    }
    if(!found)return TaxiNotify(playerid,"Taksi | Su anda musait taksici yok.");
    return TaxiNotify(playerid,"Taksi | Cagrin taksicilere iletildi.");
}
stock TaxiAccept(driver,p)
{
    if(!TaxiOnDuty(driver)||gTaxiCustomer[driver]||p==driver||!TaxiClient(p)||!gTaxiRequest[p]||gTaxiRequest[p]<=gettime()||gTaxiDriver[p]||gTaxiRequesterGen[p]!=gGeneration[p]||gAccountId[p]==gAccountId[driver]||GetPlayerState(p)!=PLAYER_STATE_ONFOOT)return TaxiNotify(driver,"Taksi | Cagri artik musait degil.");
    gTaxiDriver[p]=driver+1;gTaxiCustomer[driver]=p+1;gTaxiRequest[p]=gettime()+300;
    GetPlayerPos(p,gTaxiLast[driver][0],gTaxiLast[driver][1],gTaxiLast[driver][2]);
    PropertyGpsStop(driver);SetPlayerCheckpoint(driver,gTaxiLast[driver][0],gTaxiLast[driver][1],gTaxiLast[driver][2],5.0);
    gTaxiPickupTick[driver]=gettime()+5;
    SendClientMessage(p,COLOR_INFO,"Taksi | %s cagrini kabul etti. Arac: Taxi.",gCharName[driver]);
    TaxiPhoneSnapshot(p);TaxiHud(driver);return TaxiNotify(driver,"Taksi | Musteri haritada isaretlendi.");
}
stock TaxiCancel(playerid)
{
    if(gTaxiCustomer[playerid])return TaxiFinish(playerid,"Taksi | Cagri/yolculuk sona erdi.");
    new d=TaxiPairedDriver(playerid);
    if(d>=0)return TaxiFinish(d,"Taksi | Musteri yolculugu bitirdi.");
    TaxiClearRequest(playerid);TaxiPhoneSnapshot(playerid);return TaxiNotify(playerid,"Taksi | Cagri iptal edildi.");
}
stock TaxiAdvert(playerid)
{
    if(!TaxiOnDuty(playerid)||!TaxiPhoneInCar(playerid))return TaxiNotify(playerid,"Taksi | Dur ve taksi vardiyasinda ol.");
    new q[256];mysql_format(gDB,q,sizeof q,"SELECT id FROM government_ledger WHERE source='taxi_ad' AND actor_id=%d AND created_at>NOW()-INTERVAL 120 SECOND LIMIT 1",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);new bool:allowed=r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==0;if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(!allowed)return TaxiNotify(playerid,"Taksi | Iki dakika bekle.");
    new cash,bank;if(!InvSQL("START TRANSACTION"))return TaxiNotify(playerid,"Veritabani mesgul.");
    if(!MarketWallet(playerid,cash,bank)||bank<150||!MarketWriteWallet(playerid,cash,bank-150)||!GovernmentPost(playerid,150,"taxi_ad")||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return TaxiNotify(playerid,"Taksi | Bankada $150 gerekli.");}
    MarketWalletHUD(playerid,cash,bank-150);new name[25],line[144];CharDisplayName(gCharName[playerid],name,sizeof name);
    new ad[]="[SAVANA TAKSİ] %s isimli taksici işbaşında. Uygulama üzerinden arayabilirsin!";RPChatTurkish(ad);format(line,sizeof line,ad,name);
    SendClientMessageToAll(0x84C880FF,line);PhoneSnapshot(playerid);return TaxiNotify(playerid,"Taksi | Reklam yayinlandi.");
}
stock TaxiPhoneAction(playerid,action,a,b)
{
    if(action==15)return TaxiPhoneSnapshot(playerid);
    if(action==16){TaxiRequest(playerid,a,b);return TaxiPhoneSnapshot(playerid);}
    if(action==17){TaxiCancel(playerid);return TaxiPhoneSnapshot(playerid);}
    if(action==31)return TaxiAdvert(playerid);
    if(action==32)return TaxiPhoneSnapshot(playerid);
    return 1;
}
stock TaxiTick(playerid,now)
{
    if(gTaxiRequest[playerid])
    {
        if(now>=gTaxiMapAt[playerid]){gTaxiMapAt[playerid]=now+2;TaxiMapEmit(playerid);}
        if((gTaxiDriver[playerid]&&TaxiPairedDriver(playerid)<0)||(!gTaxiDriver[playerid]&&(now>=gTaxiRequest[playerid]||!TaxiClient(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT)))
        {
            TaxiClearRequest(playerid);TaxiPhoneSnapshot(playerid);TaxiNotify(playerid,"Taksi | Cagri sona erdi.");
        }
    }
    if(!gTaxiCustomer[playerid])return 1;
    new p=gTaxiCustomer[playerid]-1,vid=gEcoVehicle[playerid];
    if(!TaxiOnDuty(playerid)||!TaxiClient(p)||TaxiPairedDriver(p)!=playerid)return TaxiFinish(playerid,"Taksi | Cagri sona erdi.");
    new PLAYER_STATE:passengerState=GetPlayerState(p);
    new bool:aboard=passengerState==PLAYER_STATE_PASSENGER&&GetPlayerVehicleID(p)==vid;
    if(!gTaxiStarted[playerid])
    {
        if(!aboard)
        {
            if(now>=gTaxiRequest[p]||(passengerState!=PLAYER_STATE_ONFOOT&&passengerState!=PLAYER_STATE_ENTER_VEHICLE_PASSENGER))return TaxiFinish(playerid,"Taksi | Musteri alinamadi.");
            if(now>=gTaxiPickupTick[playerid])
            {
                new Float:x,Float:y,Float:z;GetPlayerPos(p,x,y,z);
                // Do not resend an unchanged checkpoint every five seconds.
                if(floatabs(x-gTaxiLast[playerid][0])>2.0||floatabs(y-gTaxiLast[playerid][1])>2.0||floatabs(z-gTaxiLast[playerid][2])>2.0)
                {
                    gTaxiLast[playerid][0]=x;gTaxiLast[playerid][1]=y;gTaxiLast[playerid][2]=z;
                    PropertyGpsStop(playerid);SetPlayerCheckpoint(playerid,x,y,z,5.0);
                }
                gTaxiPickupTick[playerid]=now+5;
            }
            return 1;
        }
        if(gBankPhase[p]!=BANK_CLOSED||gBankPhase[playerid]!=BANK_CLOSED||gBankBalance[p]<10||gBankBalance[playerid]>BANK_MAX-10)return TaxiFinish(playerid,"Taksi | Banka bakiyesi yetersiz.");
        gTaxiCap[playerid]=gBankBalance[p]<TAXI_MAX_FARE?gBankBalance[p]:TAXI_MAX_FARE;
        gTaxiStarted[playerid]=now;gTaxiSampleAt[playerid]=now;gTaxiFare[playerid]=10;DisablePlayerCheckpoint(playerid);
        SetPlayerMapIcon(playerid,TAXI_GPS_ICON,float(gTaxiDestX[p]),float(gTaxiDestY[p]),0.0,0,0xE6BA66FF,MAPICON_GLOBAL);gTaxiDestinationActive[playerid]=1;
        GetVehiclePos(vid,gTaxiLast[playerid][0],gTaxiLast[playerid][1],gTaxiLast[playerid][2]);
        TaxiNotify(p,"Taksi | Taksimetre basladi. Varista aractan in veya /taksibitir.");TaxiNotify(playerid,"Taksi | Taksimetre basladi.");TaxiHud(playerid);TaxiHud(p);TaxiPhoneSnapshot(p);return 1;
    }
    if(!aboard)return TaxiFinish(playerid,"Taksi | Musteri aractan indi.");
    // A state callback and timer can happen in the same second. Meter once only.
    new elapsed=now-gTaxiSampleAt[playerid];
    if(elapsed<=0)return 1;
    gTaxiSampleAt[playerid]=now;
    new Float:x,Float:y,Float:z;GetVehiclePos(vid,x,y,z);
    new Float:dx=x-gTaxiLast[playerid][0],Float:dy=y-gTaxiLast[playerid][1],Float:dz=z-gTaxiLast[playerid][2],Float:distanceSquared=dx*dx+dy*dy+dz*dz;
    gTaxiLast[playerid][0]=x;gTaxiLast[playerid][1]=y;gTaxiLast[playerid][2]=z;
    if(gTaxiDestinationActive[playerid]&&floatabs(x-float(gTaxiDestX[p]))<15.0&&floatabs(y-float(gTaxiDestY[p]))<15.0){RemovePlayerMapIcon(playerid,TAXI_GPS_ICON);gTaxiDestinationActive[playerid]=0;TaxiNotify(playerid,"Taksi | Hedefe varildi.");}
    if(distanceSquared>14400.0||floatabs(dz)>20.0)return TaxiFinish(playerid,"Taksi | Gecersiz hareket, yolculuk sonlandi.");
    if(distanceSquared<1.0)gTaxiWait[playerid]++;
    else
    {
        gTaxiDistance[playerid]+=floatsqroot(distanceSquared);
        gTaxiMetres[playerid]=floatround(gTaxiDistance[playerid],floatround_floor);
    }
    gTaxiFare[playerid]=10+gTaxiMetres[playerid]*15/1000+gTaxiWait[playerid]/60*2;
    if(gTaxiFare[playerid]>=gTaxiCap[playerid]){gTaxiFare[playerid]=gTaxiCap[playerid];return TaxiFinish(playerid,"Taksi | Ucret limitine ulasildi.");}
    if(now-gTaxiStarted[playerid]>=1800)return TaxiFinish(playerid,"Taksi | Sure limiti doldu.");
    // NeedsTick publishes the passive HUD; no second steady-state publish here.
    return 1;
}
stock TaxiPassengerState(playerid,PLAYER_STATE:nextState)
{
    new driver=TaxiPairedDriver(playerid);
    if(driver<0)return 1;
    if(gTaxiStarted[driver])
    {
        if(nextState!=PLAYER_STATE_PASSENGER||GetPlayerVehicleID(playerid)!=gEcoVehicle[driver])TaxiFinish(driver,"Taksi | Musteri aractan indi.");
    }
    else if(nextState==PLAYER_STATE_PASSENGER)TaxiTick(driver,gettime());
    // Intermediate boarding state is not departure; the periodic check is a fallback.
    return 1;
}
stock TaxiCommand(playerid,const cmdtext[])
{
    if(!strcmp(cmdtext,"/taksiiptal",true)||!strcmp(cmdtext,"/taksibitir",true))return TaxiCancel(playerid);
    if(!strcmp(cmdtext,"/taksiliste",true))
    {
        if(!TaxiOnDuty(playerid))return TaxiNotify(playerid,"Taksi | Once meslege basla.");
        new n;
        for(new i,limit=PlayerSlotLimit();i<limit&&n<12;i++)if(gTaxiRequest[i]>gettime()&&!gTaxiDriver[i]&&gTaxiRequesterGen[i]==gGeneration[i]&&gAccountId[i]!=gAccountId[playerid]&&TaxiClient(i)){SendClientMessage(playerid,COLOR_INFO,"Taksi | %s ID %d",gCharName[i],i);n++;}
        if(!n)TaxiNotify(playerid,"Taksi | Bekleyen cagri yok.");
        return 1;
    }
    new cursor,cmd[24],arg[16];
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd)||strcmp(cmd,"/taksikabul",true))return 0;
    if(!AdminArg(cmdtext,cursor,arg,sizeof arg)||!AdminEnd(cmdtext,cursor))return TaxiNotify(playerid,"/taksikabul oyuncuID");
    return TaxiAccept(playerid,AdminNumber(arg,MAX_PLAYERS-1));
}

