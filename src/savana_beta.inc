// v0.25-0.30 shared roleplay console and session-scoped dispatch. No new per-player timers.
#define WORKSHOP_X (2491.0)
#define WORKSHOP_Y (-2117.0)
#define WORKSHOP_Z (13.55)
#define WORKSHOP_COST (120)
#define WORKSHOP_VALUE (180)
new gBetaMode[MAX_PLAYERS],gBetaRev[MAX_PLAYERS],gBetaLast[MAX_PLAYERS],gBetaReportAt[MAX_PLAYERS];
new gMedicFaction,gMedicDuty[MAX_PLAYERS],gMedicVehicle[MAX_PLAYERS],gMedRequest[MAX_PLAYERS],gMedAssigned[MAX_PLAYERS],gMedAssignGen[MAX_PLAYERS],gMedicPatient[MAX_PLAYERS],gMedicPatientGen[MAX_PLAYERS];
new gMedicDutySince[MAX_PLAYERS],gMedicDutyCases[MAX_PLAYERS];
new gMedicVehicleOwner[MAX_VEHICLES+1],gMedicBay[MAX_PLAYERS],gMedicBayOwner[6];
new gBetaGuardLog[MAX_PLAYERS],gBetaGuardCount,gBetaTickCount,gBetaTickMax,gBetaTickSum,gBetaPlayers;
stock BetaNotice(playerid,const message[])
{
    SendClientMessage(playerid,COLOR_INFO,"Savana | %s",message);SavanaCefNotice(playerid,message);return 1;
}
stock BetaStart()
{
    if(!DatabaseReady())return 0;
    new Cache:r=mysql_query(gDB,"SELECT id FROM factions WHERE name='All Saints Medical Services' AND enabled=1 AND kind=1");
    new bool:ok=r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1;
    if(ok)cache_get_value_name_int(0,"id",gMedicFaction);
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(!ok||!gMedicFaction)return 0;
    CreatePickup(1239,1,WORKSHOP_X,WORKSHOP_Y,WORKSHOP_Z,0);
    Create3DTextLabel("Savana | Kayit disi atolye - Y",COLOR_INFO,WORKSHOP_X,WORKSHOP_Y,WORKSHOP_Z+0.5,10.0,0);
    return 1;
}
stock bool:BetaWorkshopNear(playerid)
{
    return InvCanOpen(playerid)&&GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0&&IsPlayerInRangeOfPoint(playerid,3.0,WORKSHOP_X,WORKSHOP_Y,WORKSHOP_Z);
}
stock bool:BetaValid(playerid)
{
    if(!InvCanOpen(playerid)||JobActive(playerid)||CallMode(playerid)||AccessoryEditing(playerid)||gItemAnimTimer[playerid]||gBankPhase[playerid]!=BANK_CLOSED||gInvState[playerid]!=INV_CLOSED)return false;
    return gBetaMode[playerid]==1?BetaWorkshopNear(playerid)&&gBankReady[playerid]:gBetaMode[playerid]==2;
}
stock BetaRelease(playerid){gBetaMode[playerid]=0;gBetaRev[playerid]++;return 1;}
stock bool:WorkshopRead(playerid,&supplies,&packages,&finish)
{
    new q[256];mysql_format(gDB,q,sizeof q,"SELECT supplies,packages,finish_at FROM rp_workshop WHERE character_id=%d",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);new bool:ok=r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0;
    if(ok&&cache_num_rows()==1){cache_get_value_name_int(0,"supplies",supplies);cache_get_value_name_int(0,"packages",packages);cache_get_value_name_int(0,"finish_at",finish);}
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    return ok;
}
stock BetaSnapshot(playerid)
{
    if(!BetaValid(playerid))return SavanaCefClose(playerid);
    new data[512],q[300];
    gBetaRev[playerid]++;
    if(gBetaMode[playerid]==1)
    {
        new supplies,packages,finish;
        if(!WorkshopRead(playerid,supplies,packages,finish))return BetaNotice(playerid,"Atolye okunamadi.");
        format(data,sizeof data,"{\"mode\":1,\"rev\":%d,\"supplies\":%d,\"packages\":%d,\"wait\":%d,\"ready\":%d,\"bank\":%d,\"cost\":%d,\"price\":%d}",gBetaRev[playerid],supplies,packages,finish>gettime()?finish-gettime():0,finish>0&&finish<=gettime(),gBankBalance[playerid],WORKSHOP_COST,WORKSHOP_VALUE);
        CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:beta",CEF_STR(data));return 1;
    }
    new level=AdminLevel(playerid);
    format(data,sizeof data,"{\"mode\":2,\"rev\":%d,\"admin\":%d}",gBetaRev[playerid],level);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:beta",CEF_STR(data));
    // At most 8 records per explicit request; indexed status/character filters.
    if(level==ADMIN_OWNER)mysql_format(gDB,q,sizeof q,"SELECT id,character_id,status,COALESCE(assigned_id,0) AS assigned,body,resolution FROM support_tickets WHERE status<2 ORDER BY status DESC,id LIMIT 8");
    else if(level)mysql_format(gDB,q,sizeof q,"SELECT id,character_id,status,COALESCE(assigned_id,0) AS assigned,body,resolution FROM support_tickets WHERE status=0 OR (status=1 AND assigned_id=%d) ORDER BY status DESC,id LIMIT 8",gCharId[playerid]);
    else mysql_format(gDB,q,sizeof q,"SELECT id,character_id,status,COALESCE(assigned_id,0) AS assigned,body,resolution FROM support_tickets WHERE character_id=%d ORDER BY id DESC LIMIT 8",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return BetaNotice(playerid,"Destek kayitlari okunamadi.");}
    for(new i,rows=cache_num_rows();i<rows;i++)
    {
        new id,owner,status,assigned,body[321],resolution[321];
        cache_get_value_name_int(i,"id",id);cache_get_value_name_int(i,"character_id",owner);cache_get_value_name_int(i,"status",status);cache_get_value_name_int(i,"assigned",assigned);
        cache_get_value_name(i,"body",body,sizeof body);cache_get_value_name(i,"resolution",resolution,sizeof resolution);
        CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:ticket",CEF_INT(id),CEF_INT(owner),CEF_INT(status),CEF_INT(assigned==gCharId[playerid]||level==ADMIN_OWNER),CEF_STR(body),CEF_STR(resolution));
    }
    cache_delete(r);CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:betaend",CEF_INT(gBetaRev[playerid]));return 1;
}
stock BetaOpen(playerid,mode)
{
    if(!AdminIdle(playerid))return BetaNotice(playerid,"Once mevcut islemi bitir.");
    gBetaMode[playerid]=mode;
    if(!BetaValid(playerid)){gBetaMode[playerid]=0;return BetaNotice(playerid,"Gecersiz konum veya durum.");}
    return SavanaCefOpenMode(playerid,BETA_MODE);
}
stock BetaFail(playerid,const message[])
{
    InvSQL("ROLLBACK");BetaNotice(playerid,message);return BetaSnapshot(playerid);
}
stock WorkshopAction(playerid,op)
{
    if(!BetaWorkshopNear(playerid)||!gBankReady[playerid]||op<1||op>4)return BetaNotice(playerid,"Atolye islemi gecersiz.");
    if(!InvSQL("START TRANSACTION"))return BetaNotice(playerid,"Veritabani mesgul.");
    new q[320],supplies,packages,finish,cash,bank,amount;
    mysql_format(gDB,q,sizeof q,"INSERT IGNORE INTO rp_workshop(character_id) VALUES(%d)",gCharId[playerid]);
    if(!InvSQL(q)||!WorkshopRead(playerid,supplies,packages,finish))return BetaFail(playerid,"Atolye okunamadi.");
    if(op==1)
    {
        if(supplies>=20||!MarketWallet(playerid,cash,bank)||bank<WORKSHOP_COST||!MarketWriteWallet(playerid,cash,bank-WORKSHOP_COST))return BetaFail(playerid,"Bakiye veya stok limiti yetersiz.");
        supplies++;amount=-WORKSHOP_COST;
    }
    else if(op==2)
    {
        if(!supplies||finish||packages>=20)return BetaFail(playerid,"Aktif uretim veya stok sorunu.");
        supplies--;finish=gettime()+60;
    }
    else if(op==3)
    {
        if(!finish||finish>gettime()||packages>=20)return BetaFail(playerid,"Paket henuz hazir degil.");
        finish=0;packages++;
    }
    else
    {
        if(!packages||!MarketWallet(playerid,cash,bank)||bank>BANK_MAX-WORKSHOP_VALUE||!MarketWriteWallet(playerid,cash,bank+WORKSHOP_VALUE))return BetaFail(playerid,"Satilacak paket yok veya bakiye limiti.");
        packages--;amount=WORKSHOP_VALUE;
    }
    mysql_format(gDB,q,sizeof q,"UPDATE rp_workshop SET supplies=%d,packages=%d,finish_at=%d WHERE character_id=%d",supplies,packages,finish,gCharId[playerid]);
    if(!InvSQL(q,1))return BetaFail(playerid,"Atolye islemi kaydedilemedi.");
    mysql_format(gDB,q,sizeof q,"INSERT INTO rp_workshop_ledger(character_id,operation,amount) VALUES(%d,%d,%d)",gCharId[playerid],op,amount);
    if(!InvSQL(q,1)||!InvSQL("COMMIT"))return BetaFail(playerid,"Atolye islemi kaydedilemedi.");
    if(amount)MarketWalletHUD(playerid,cash,bank+amount);
    BetaNotice(playerid,"Atolye islemi tamamlandi.");return BetaSnapshot(playerid);
}
stock TicketAction(playerid,op,id,const body[])
{
    new q[720],level=AdminLevel(playerid),now=gettime();
    if(op==5)
    {
        if(!PhoneHex(body,320)||strlen(body)<6||now<gBetaReportAt[playerid])return BetaNotice(playerid,"Gecerli mesaj ve 60 saniye bekleme gerekli.");
        // Single game-thread transaction: only one open ticket per character.
        if(!InvSQL("START TRANSACTION"))return BetaNotice(playerid,"Veritabani mesgul.");
        mysql_format(gDB,q,sizeof q,"INSERT INTO support_tickets(character_id,body) SELECT %d,'%e' FROM DUAL WHERE NOT EXISTS(SELECT 1 FROM support_tickets WHERE character_id=%d AND status<2)",gCharId[playerid],body,gCharId[playerid]);
        if(!InvSQL(q,1)||!InvSQL("COMMIT"))return BetaFail(playerid,"Aktif raporun var veya islem kaydedilemedi.");
        gBetaReportAt[playerid]=now+60;
        printf("[SAVANA][SUPPORT] character=%d created",gCharId[playerid]);
        // Avoid an administrator query for every connected player on each report.
        BetaNotice(playerid,"Destek talebi olusturuldu.");return BetaSnapshot(playerid);
    }
    if(!level||id<=0||(op!=6&&op!=7&&op!=8))return BetaNotice(playerid,"Destek yetkisi gerekli.");
    if(op==6)mysql_format(gDB,q,sizeof q,"UPDATE support_tickets SET status=1,assigned_id=%d WHERE id=%d AND status=0 AND character_id<>%d",gCharId[playerid],id,gCharId[playerid]);
    else if(op==8)mysql_format(gDB,q,sizeof q,"UPDATE support_tickets SET status=0,assigned_id=NULL WHERE id=%d AND status=1 AND (assigned_id=%d OR %d=2)",id,gCharId[playerid],level);
    else
    {
        if(!PhoneHex(body,320)||strlen(body)<6)return BetaNotice(playerid,"Cozum metni gerekli.");
        mysql_format(gDB,q,sizeof q,"UPDATE support_tickets SET status=2,resolution='%e' WHERE id=%d AND status=1 AND (assigned_id=%d OR %d=2)",body,id,gCharId[playerid],level);
    }
    if(!InvSQL(q,1))return BetaNotice(playerid,"Talep guncellendi veya yetki yok.");
    printf("[SAVANA][SUPPORT] moderator=%d action=%d ticket=%d",gCharId[playerid],op,id);
    BetaNotice(playerid,"Destek islemi tamamlandi.");return BetaSnapshot(playerid);
}
public SavanaCefBetaEvent(playerid,browserid,op,id,revision,const body[])
{
    if(!SavanaCefValid(playerid,browserid)||gCefMode[playerid]!=BETA_MODE||!gCefPage[playerid]||!BetaValid(playerid))return 1;
    new tick=GetTickCount();
    if(gBetaLast[playerid]&&tick-gBetaLast[playerid]<400)return BetaNotice(playerid,"Biraz bekleyin.");
    gBetaLast[playerid]=tick;
    if(revision!=gBetaRev[playerid]||op==0)return BetaSnapshot(playerid);
    // Invalidate the revision even on failed actions.
    gBetaRev[playerid]++;
    if(gBetaMode[playerid]==1)return WorkshopAction(playerid,op);
    return TicketAction(playerid,op,id,body);
}
public SavanaCefBetaAdminOpen(playerid,browserid,version)
{
    if(version!=1||!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=6||!AdminLevel(playerid))return 1;
    SavanaCefClose(playerid);return BetaOpen(playerid,2);
}
stock BetaFactionRankMax(faction){return faction>0&&faction==gMedicFaction?9:3;}
stock bool:BetaMedicalMember(playerid){return gMedicFaction>0&&gFacId[playerid]==gMedicFaction&&gFacRank[playerid]>0;}
stock bool:BetaMedicalDuty(playerid){return gMedicDuty[playerid]!=0;}
stock bool:BetaMedicOn(playerid)
{
    return AdminTarget(playerid)&&gMedicFaction>0&&gFacId[playerid]==gMedicFaction&&gFacRank[playerid]>0&&gMedicDuty[playerid]&&!MedicalBlocked(playerid)&&!LawRestricted(playerid)&&!JobActive(playerid)&&!ExamActive(playerid);
}
stock BetaMedicDetach(medic)
{
    new p=gMedicPatient[medic]-1;
    if(p>=0&&p<MAX_PLAYERS&&gMedAssigned[p]==medic+1&&gMedAssignGen[p]==gGeneration[medic]&&gMedicPatientGen[medic]==gGeneration[p])
    {gMedAssigned[p]=0;gMedAssignGen[p]=0;}
    gMedicPatient[medic]=0;gMedicPatientGen[medic]=0;
    // Only clear the route owned by the EMS dispatch, not a later phone/job route.
    if(IsPlayerConnected(medic))PropertyGpsStopDispatch(medic);
    return 1;
}
stock BetaMedicOff(playerid)
{
    if(gMedicPatient[playerid])BetaMedicDetach(playerid);
    if(gMedicDuty[playerid]&&gMedicDutySince[playerid])printf("[SAVANA][EMS] duty_end char=%d seconds=%d cases=%d",gCharId[playerid],gettime()-gMedicDutySince[playerid],gMedicDutyCases[playerid]);
    gMedicDutySince[playerid]=0;gMedicDutyCases[playerid]=0;
    new vehicle=gMedicVehicle[playerid];gMedicVehicle[playerid]=0;gMedicDuty[playerid]=0;
    PropertyGpsStopDispatch(playerid);DispatchReset(playerid);
    if(gMedicBay[playerid]){gMedicBayOwner[gMedicBay[playerid]-1]=0;gMedicBay[playerid]=0;}
    if(vehicle>0&&vehicle<=MAX_VEHICLES){gMedicVehicleOwner[vehicle]=0;if(IsValidVehicle(vehicle))DestroyVehicle(vehicle);}
    return 1;
}
stock BetaVehicleDeath(vehicleid)
{
    if(vehicleid<1||vehicleid>MAX_VEHICLES||!gMedicVehicleOwner[vehicleid])return 0;
    new p=gMedicVehicleOwner[vehicleid]-1;
    BetaMedicOff(p);return 1;
}
stock BetaVehicleState(playerid,PLAYER_STATE:newstate)
{
    if(newstate!=PLAYER_STATE_DRIVER)return 1;
    new v=GetPlayerVehicleID(playerid);
    if(v>0&&v<=MAX_VEHICLES&&gMedicVehicleOwner[v]&&gMedicVehicleOwner[v]!=playerid+1)RemovePlayerFromVehicle(playerid);
    return 1;
}
stock BetaPatientClear(playerid)
{
    new medic=gMedAssigned[playerid]-1;
    if(medic>=0&&medic<MAX_PLAYERS&&gMedicPatient[medic]==playerid+1&&gMedAssignGen[playerid]==gGeneration[medic]&&gMedicPatientGen[medic]==gGeneration[playerid])BetaMedicDetach(medic);
    gMedRequest[playerid]=0;gMedAssigned[playerid]=0;gMedAssignGen[playerid]=0;
    return 1;
}
stock BetaReset(playerid)
{
    BetaPatientClear(playerid);BetaMedicOff(playerid);DispatchReset(playerid);BetaRelease(playerid);gBetaLast[playerid]=0;gBetaReportAt[playerid]=0;gBetaGuardLog[playerid]=0;return 1;
}
stock bool:BetaMedicNear(playerid,target)
{
    if(!AdminTarget(target)||playerid==target||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerVirtualWorld(playerid)!=GetPlayerVirtualWorld(target)||GetPlayerInterior(playerid)!=GetPlayerInterior(target))return false;
    new Float:x,Float:y,Float:z;GetPlayerPos(target,x,y,z);
    return IsPlayerInRangeOfPoint(playerid,3.0,x,y,z);
}
stock BetaEMS(playerid,op,target)
{
    if(op==1)
    {
        if(!MedicalIsDown(playerid)||gMedRequest[playerid]||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return BetaNotice(playerid,"Dis mekanda yarali olmali ve aktif cagri olmamali.");
        gMedRequest[playerid]=gMedUntil[playerid];
        new found=DispatchNew(playerid,1);
        if(!found)gMedRequest[playerid]=0;
        return BetaNotice(playerid,found?"Saglik ekibine cagri gonderildi.":"Musait saglik gorevlisi yok.");
    }
    if(op==7){BetaPatientClear(playerid);return BetaNotice(playerid,"Saglik cagrisi iptal edildi.");}
    if(op==2)
    {
        if(gMedicDuty[playerid]){if(!MedicalNear(playerid)||!AdminIdle(playerid))return BetaNotice(playerid,"Mesaiyi hastanede bitir.");BetaMedicOff(playerid);return BetaNotice(playerid,"Saglik gorevi bitti.");}
        if(!AdminIdle(playerid)||!gMedicFaction||gFacId[playerid]!=gMedicFaction||!gFacRank[playerid]||!MedicalNear(playerid))return BetaNotice(playerid,"All Saints hastanesi ve saglik birligi uyeligi gerekli.");
        gMedicDuty[playerid]=1;gMedicDutySince[playerid]=gettime();gMedicDutyCases[playerid]=0;
        printf("[SAVANA][EMS] duty_start char=%d rank=%d",gCharId[playerid],gFacRank[playerid]);return BetaNotice(playerid,"Saglik gorevi basladi.");
    }
    if(!BetaMedicOn(playerid))return BetaNotice(playerid,"Gorevde saglik personeli olmalisin.");
    if(gFacRank[playerid]<2)return BetaNotice(playerid,"Bu islem icin en az EMT rutbesi gerekli.");
    if(op==3)
    {
        if(!AdminIdle(playerid)||!MedicalNear(playerid)||gMedicVehicle[playerid])return BetaNotice(playerid,"Hastanede ve ambulansin olmamali.");
        new bay=-1;
        for(new i;i<sizeof gMedicBayOwner;i++)if(!gMedicBayOwner[i]){bay=i;break;}
        if(bay<0)return BetaNotice(playerid,"Ambulans parkinda yer yok.");
        new vid=CreateVehicle(416,1178.5+float(bay%3)*5.0,-1308.0+float(bay/3)*8.0,13.9,90.0,1,3,-1);
        if(vid<=0||vid>MAX_VEHICLES)return BetaNotice(playerid,"Ambulans olusturulamadi.");
        gMedicVehicle[playerid]=vid;gMedicVehicleOwner[vid]=playerid+1;gMedicBay[playerid]=bay+1;gMedicBayOwner[bay]=playerid+1;SetVehicleParamsEx(vid,1,0,0,0,0,0,0);
        return BetaNotice(playerid,"Ambulans hazir.");
    }
    if(op==6){if(gMedicPatient[playerid])BetaMedicDetach(playerid);return BetaNotice(playerid,"Cagri birakildi.");}
    if(!AdminTarget(target)||target==playerid||!MedicalIsDown(target))return BetaNotice(playerid,"Gecerli yarali hedef gerekli.");
    if(op==4)
    {
        if(!gMedRequest[target]||gMedRequest[target]<=gettime()||gMedAssigned[target]||gMedicPatient[playerid]||GetPlayerVirtualWorld(target)!=0||GetPlayerInterior(target)!=0||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return BetaNotice(playerid,"Cagri artik musait degil.");
        new Float:x,Float:y,Float:z;GetPlayerPos(target,x,y,z);
        if(!PropertyGpsStart(playerid,-4,0,x,y,z))return BetaNotice(playerid,"GPS hedefi olusturulamadi.");
        gMedicPatient[playerid]=target+1;gMedicPatientGen[playerid]=gGeneration[target];gMedAssigned[target]=playerid+1;gMedAssignGen[target]=gGeneration[playerid];
        BetaNotice(target,"Saglik ekibi cagrini kabul etti.");return BetaNotice(playerid,"Yarali haritada isaretlendi.");
    }
    if(!BetaMedicNear(playerid,target)||gMedRespawnPending[target]||gMedicPatient[playerid]!=target+1||gMedicPatientGen[playerid]!=gGeneration[target]||gMedAssigned[target]!=playerid+1||gMedAssignGen[target]!=gGeneration[playerid])return BetaNotice(playerid,"Kabul ettigin yaralinin yaninda olmalisin.");
    new q[192];mysql_format(gDB,q,sizeof q,"INSERT INTO medical_assistance(patient_id,medic_id) VALUES(%d,%d)",gCharId[target],gCharId[playerid]);
    if(!InvSQL("START TRANSACTION"))return BetaNotice(playerid,"Veritabani mesgul.");
    if(!MedicalWrite(target,0,0,20,gMedCause[target])||!InvSQL(q,1)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return BetaNotice(playerid,"Ilk yardim kaydedilemedi.");}
    MedicalFinish(target,20,false);gMedicDutyCases[playerid]++;
    RPChatSend(playerid,RP_ME,"yaraliya ilk yardim uygular.",true);
    BetaPatientClear(target);BetaNotice(target,"Saglik personeli yardim etti. Canin 20.");return BetaNotice(playerid,"Ilk yardim tamamlandi.");
}
stock BetaPolice(playerid,target,op,amount=0)
{
    if(!LawOnDuty(playerid)||!AdminIdle(playerid)||!LawNear(playerid,target)||gLawCuffedBy[target]!=playerid+1||gLawCuffGen[target]!=gGeneration[playerid]||MedicalBlocked(target))return LawNotice(playerid,"Gorevde ve kelepceledigin hedefe yakin olmalisin.");
    if(op==1)
    {
        if(!InvSeedSync(target)||!InvReadRows(target,false))return LawNotice(playerid,"Envanter okunamadi.");
        new model,serial;WeaponInfo(target,model,serial);
        SendClientMessage(playerid,COLOR_INFO,"Arama | Su %d, yiyecek %d, bandaj %d | Ruhsat %d | Silah seri %d | Muhimmat %d",gInvQuantity[target][0],gInvQuantity[target][1],gInvQuantity[target][2],gInvQuantity[target][_:INV_LICENSE],serial,gEquippedAmmo[target]);
        LawNotice(target,"Polis uzerindeki kayitlari kontrol etti.");return 1;
    }
    if(op==2)
    {
        if(amount<1||amount>3000||!LawStation(playerid)||!LawStation(target)||!gLawWanted[target]||!gBankReady[target])return LawNotice(playerid,"Karakolda, sicilli hedef icin 1-3000 dolar.");
        if(!InvSQL("START TRANSACTION"))return LawNotice(playerid,"Veritabani mesgul.");
        new q[384];mysql_format(gDB,q,sizeof q,"INSERT INTO law_fines(character_id,officer_id,record_id,amount,reason) SELECT %d,%d,id,%d,'Idari ceza' FROM law_records WHERE character_id=%d AND action=1 ORDER BY id DESC LIMIT 1",gCharId[target],gCharId[playerid],amount,gCharId[target]);
        if(!InvSQL(q,1)){InvSQL("ROLLBACK");return LawNotice(playerid,"Ceza kaydedilemedi.");}
        if(!InvSQL("INSERT INTO character_bills(kind,asset_id,payer_id,amount,due_at,reason,officer_id) SELECT 3,id,character_id,amount,UNIX_TIMESTAMP(),reason,officer_id FROM law_fines WHERE id=LAST_INSERT_ID()",1)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return LawNotice(playerid,"Ceza faturasi kaydedilemedi.");}
        LawNotice(target,"Idari ceza Telefon > Faturalar uygulamasina eklendi.");return LawNotice(playerid,"Ceza kaydedildi.");
    }
    // Confiscation is an audited in-game record; there is no item spawning.
    WeaponHolster(target);
    if(!InvSQL("START TRANSACTION"))return LawNotice(playerid,"Veritabani mesgul.");
    if(!InvSeedSync(target)||!InvReadRows(target,true)||gInvQuantity[target][_:INV_LICENSE])
    {InvSQL("ROLLBACK");return LawNotice(playerid,"Ruhsatsiz tasinan silah gerekli.");}
    new model,serial,q[192];
    if(!WeaponInfo(target,model,serial)){InvSQL("ROLLBACK");return LawNotice(playerid,"Silah kaydi yok.");}
    mysql_format(gDB,q,sizeof q,"DELETE FROM character_weapons WHERE id=%d AND character_id=%d AND storage_kind=0",serial,gCharId[target]);
    if(!ArmoryLog(serial,playerid,target,"confiscate")||!InvSQL(q,1)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return LawNotice(playerid,"El koyma kaydedilemedi.");}
    WeaponRestoreNative(target);
    LawNotice(target,"Ruhsatsiz silaha el konuldu.");return LawNotice(playerid,"El koyma kaydedildi.");
}
stock BetaCommand(playerid,const cmdtext[])
{
    new cursor,cmd[32],arg[24],op;
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/destek",true)||!strcmp(cmd,"/rapor",true)||!strcmp(cmd,"/raporlar",true))return BetaOpen(playerid,2);
    if(!strcmp(cmd,"/atolye",true))return BetaOpen(playerid,1);
    if(!strcmp(cmd,"/112",true))return BetaEMS(playerid,1,0);
    if(!strcmp(cmd,"/112iptal",true))return BetaEMS(playerid,7,0);
    if(!strcmp(cmd,"/saglikgorev",true)||!strcmp(cmd,"/mesai",true))return BetaEMS(playerid,2,0);
    if(!strcmp(cmd,"/ambulans",true))return BetaEMS(playerid,3,0);
    if(!strcmp(cmd,"/112kabul",true))op=4;
    else if(!strcmp(cmd,"/ilkyardim",true)||!strcmp(cmd,"/mudahale",true))op=5;
    else if(!strcmp(cmd,"/muayene",true))op=10;
    else if(!strcmp(cmd,"/hastasorgula",true))op=11;
    else if(!strcmp(cmd,"/112birak",true))return BetaEMS(playerid,6,0);
    else if(!strcmp(cmd,"/ustara",true))op=7;
    else if(!strcmp(cmd,"/cezakes",true))op=8;
    else if(!strcmp(cmd,"/silahaelkoy",true))op=9;
    else if(!strcmp(cmd,"/performans",true))
    {
        if(!AdminLevel(playerid))return BetaNotice(playerid,"Yetki gerekli.");
        SendClientMessage(playerid,COLOR_INFO,"Savana | Ekonomi turu: oyuncu %d, ortalama %d ms, en yuksek %d ms, duzeltilen envanter %d",gBetaPlayers,gBetaTickCount?gBetaTickSum/gBetaTickCount:0,gBetaTickMax,gBetaGuardCount);return 1;
    }
    else return 0;
    if(!AdminArg(cmdtext,cursor,arg,sizeof arg))return BetaNotice(playerid,"Oyuncu ID gerekli.");
    new target=AdminNumber(arg,MAX_PLAYERS-1),amount;
    if(target<0)return BetaNotice(playerid,"Gecersiz oyuncu ID.");
    if(op==8){if(!AdminArg(cmdtext,cursor,arg,sizeof arg))return BetaNotice(playerid,"Ceza miktari gerekli.");amount=AdminNumber(arg,3000);}
    if(!AdminEnd(cmdtext,cursor))return BetaNotice(playerid,"Gecersiz parametre.");
    if(op<=5)return BetaEMS(playerid,op,target);
    if(op==10)
    {
        if(!BetaMedicOn(playerid)||!AdminIdle(playerid))return BetaNotice(playerid,"Gorevde saglik personeli olmali.");
        return MedicalInspect(playerid,target);
    }
    if(op==11)
    {
        if(!BetaMedicOn(playerid)||gFacRank[playerid]<3||!AdminTarget(target))return BetaNotice(playerid,"En az Paramedic rutbesi ve aktif hasta gerekli.");
        new q[192],count;mysql_format(gDB,q,sizeof q,"SELECT COUNT(*) AS total FROM medical_assistance WHERE patient_id=%d",gCharId[target]);
        new Cache:result=mysql_query(gDB,q);
        if(result==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(result!=MYSQL_INVALID_CACHE)cache_delete(result);return BetaNotice(playerid,"Hasta kaydi okunamadi.");}
        cache_get_value_name_int(0,"total",count);cache_delete(result);
        SendClientMessage(playerid,COLOR_INFO,"Savana | Hasta ID %d | Kayitli ilk yardim: %d",target,count);return 1;
    }
    return BetaPolice(playerid,target,op-6,amount);
}
stock BetaTick(playerid,now,phase)
{
    CityTick(playerid);
    if(gMedicDuty[playerid]&&!BetaMedicOn(playerid))BetaMedicOff(playerid);
    if(gMedRequest[playerid]&&(!MedicalIsDown(playerid)||now>=gMedRequest[playerid]))BetaPatientClear(playerid);
    if(gMedicVehicle[playerid]&&!IsValidVehicle(gMedicVehicle[playerid]))BetaMedicOff(playerid);
    DispatchRefresh(playerid);
    if(gCefMode[playerid]==BETA_MODE&&!BetaValid(playerid))SavanaCefClose(playerid);
    // A bounded, corrective equipment consistency check, not an automatic ban.
    if(phase%3==playerid%3&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT&&!MedicalBlocked(playerid)&&!gCefOpen[playerid]&&!ExamActive(playerid))
    {
        new WEAPON:actual=GetPlayerWeapon(playerid);
        if(!WeaponNativeAllowed(playerid,actual))
        {
            WeaponRestoreNative(playerid);gBetaGuardCount++;
            if(now>=gBetaGuardLog[playerid]){gBetaGuardLog[playerid]=now+30;printf("[SAVANA][GUARD] equipment corrected char=%d",gCharId[playerid]);}
        }
    }
    return 1;
}
stock BetaPerformance(start,players)
{
    new duration=GetTickCount()-start;
    if(duration<0)return 1;
    gBetaPlayers=players;
    if(gBetaTickCount>=60){gBetaTickCount=0;gBetaTickSum=0;gBetaTickMax=0;}
    gBetaTickCount++;gBetaTickSum+=duration;if(duration>gBetaTickMax)gBetaTickMax=duration;
    return 1;
}

