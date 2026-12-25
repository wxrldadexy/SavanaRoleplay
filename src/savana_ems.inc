// Savana EMS, server-authoritative roleplay state. Existing NPC medical fallback stays unchanged.
stock EmsInsert(const query[])
{
    new Cache:r=mysql_query(gDB,query);new id;
    if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_affected_rows()==1)id=cache_insert_id();
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    return id;
}
stock bool:EmsLog(actor,target,kind,value,const detail[]="")
{
    new q[400];mysql_format(gDB,q,sizeof q,"INSERT INTO ems_events(actor_id,target_id,kind,value,detail,created_at) VALUES(%d,%d,%d,%d,'%e',UNIX_TIMESTAMP())",gCharId[actor],gCharId[target],kind,value,detail);
    return InvSQL(q,1);
}
stock bool:EmsStart()
{
    gEmsReady=false;
    new Cache:r=mysql_query(gDB,"SELECT rank_no,hourly FROM ems_salary ORDER BY rank_no");
    new count;
    if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==9)
    {
        for(new i;i<9;i++){new rank,rate;cache_get_value_name_int(i,"rank_no",rank);cache_get_value_name_int(i,"hourly",rate);if(rank==i+1&&rate>=0&&rate<=5000){gEmsSalary[rank]=rate;count++;}}
    }
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    // Crash recovery: only previously persisted active seconds are paid.
    if(count==9&&InvSQL("UPDATE ems_sessions SET ended_at=UNIX_TIMESTAMP() WHERE ended_at=0"))gEmsReady=true;
    return gEmsReady;
}
stock bool:EmsStaffLoad(playerid)
{
    new q[224];mysql_format(gDB,q,sizeof q,"INSERT IGNORE INTO ems_staff(character_id) VALUES(%d)",gCharId[playerid]);
    if(!InvSQL(q))return false;
    mysql_format(gDB,q,sizeof q,"SELECT specialty,assignment,warnings FROM ems_staff WHERE character_id=%d",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);new bool:ok=r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1;
    if(ok){cache_get_value_name_int(0,"specialty",gEmsSpecialty[playerid]);cache_get_value_name_int(0,"assignment",gEmsAssignment[playerid]);cache_get_value_name_int(0,"warnings",gEmsWarnings[playerid]);}
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    return ok;
}
stock bool:EmsDutyFlush(playerid,bool:ending=false)
{
    if(!gEmsSession[playerid])return true;
    if(!ending&&gEmsSavedSeconds[playerid]==gEmsSeconds[playerid]&&gEmsSavedCases[playerid]==gMedicDutyCases[playerid])return true;
    new q[320],earned=(gEmsSeconds[playerid]/3600)*gEmsRate[playerid]+(gEmsSeconds[playerid]%3600)*gEmsRate[playerid]/3600;
    mysql_format(gDB,q,sizeof q,"UPDATE ems_sessions SET active_seconds=%d,cases_done=%d,earned=%d,ended_at=%d WHERE id=%d AND character_id=%d AND ended_at=0",gEmsSeconds[playerid],gMedicDutyCases[playerid],earned,ending?gettime():0,gEmsSession[playerid],gCharId[playerid]);
    if(!InvSQL(q))return false;
    gEmsSavedSeconds[playerid]=gEmsSeconds[playerid];gEmsSavedCases[playerid]=gMedicDutyCases[playerid];return true;
}
stock EmsPayClaim(playerid,bool:notify)
{
    if(!gEmsReady||!AdminTarget(playerid)||!gBankReady[playerid])return 0;
    if(!InvSQL("START TRANSACTION"))return 0;
    new q[300],amount,cash,bank;
    mysql_format(gDB,q,sizeof q,"SELECT COALESCE(SUM(earned-paid),0) AS amount FROM ems_sessions WHERE character_id=%d AND earned>paid FOR UPDATE",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);new bool:ok=r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1;
    if(ok)cache_get_value_name_int(0,"amount",amount);
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(!ok||amount<=0){InvSQL("ROLLBACK");if(notify)BetaNotice(playerid,"Odenecek EMS maasi yok.");return 0;}
    if(!MarketWallet(playerid,cash,bank)||bank>BANK_MAX-amount||!GovernmentPost(playerid,-amount,"ems_salary")||!MarketWriteWallet(playerid,cash,bank+amount))
    {InvSQL("ROLLBACK");if(notify)BetaNotice(playerid,"Maas kasada bekliyor; butce veya bakiye sinirini kontrol edin.");return 0;}
    mysql_format(gDB,q,sizeof q,"UPDATE ems_sessions SET paid=earned WHERE character_id=%d AND earned>paid",gCharId[playerid]);
    if(!InvSQL(q)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return 0;}
    MarketWalletHUD(playerid,cash,bank+amount);SendClientMessage(playerid,COLOR_INFO,"Savana | EMS maasin $%d bankana yatirildi.",amount);return amount;
}
stock bool:EmsDutyBegin(playerid)
{
    if(!gEmsReady||!gCharId[playerid]||gFacRank[playerid]<1||gFacRank[playerid]>9||gEmsSession[playerid]||!EmsStaffLoad(playerid))return false;
    new q[256];mysql_format(gDB,q,sizeof q,"INSERT INTO ems_sessions(character_id,rank_no,hourly,started_at) VALUES(%d,%d,%d,UNIX_TIMESTAMP())",gCharId[playerid],gFacRank[playerid],gEmsSalary[gFacRank[playerid]]);
    new id=EmsInsert(q);if(!id)return false;
    gEmsSession[playerid]=id;gEmsSeconds[playerid]=0;gEmsRate[playerid]=gEmsSalary[gFacRank[playerid]];gEmsSavedSeconds[playerid]=0;gEmsSavedCases[playerid]=0;
    // Session-only uniform; supplies are taken from the hospital depot into the normal inventory.
    gEmsUniform[playerid]=gGender[playerid]==0;if(gEmsUniform[playerid])SetPlayerSkin(playerid,274);
    EmsPayClaim(playerid,false);return true;
}
stock EmsStretcherRelease(playerid)
{
    if(gEmsStretcher[playerid])
    {if(IsPlayerConnected(playerid)&&IsPlayerAttachedObjectSlotUsed(playerid,EMS_STRETCHER_SLOT))RemovePlayerAttachedObject(playerid,EMS_STRETCHER_SLOT);gEmsStretcher[playerid]=false;}
    return 1;
}
stock EmsTransportDetach(playerid,bool:place=true)
{
    new v=gEmsTransportVehicle[playerid];if(!v)return 1;
    gEmsTransportVehicle[playerid]=0;gEmsTransportMedic[playerid]=0;gEmsTransportGen[playerid]=0;
    if(IsPlayerConnected(playerid)&&GetPlayerVehicleID(playerid)==v)RemovePlayerFromVehicle(playerid);
    if(MedicalIsDown(playerid)&&gMedLoaded[playerid])
    {
        if(place&&IsPlayerConnected(playerid)&&GetPlayerState(playerid)!=PLAYER_STATE_WASTED){MedicalApply(playerid);}
        MedicalWrite(playerid,MED_DOWN,gMedUntil[playerid],gMedHP[playerid],gMedCause[playerid]);
    }
    return 1;
}
stock EmsVehicleClear(vehicleid)
{
    if(vehicleid<1||vehicleid>MAX_VEHICLES)return 1;
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(gEmsTransportVehicle[i]==vehicleid)EmsTransportDetach(i);
    if(gEmsLampObject[vehicleid]){DestroyObject(gEmsLampObject[vehicleid]-1);gEmsLampObject[vehicleid]=0;}
    gEmsSiren[vehicleid]=false;
    return 1;
}
stock EmsDutyEnd(playerid)
{
    if(gEmsSession[playerid])
    {
        if(!EmsDutyFlush(playerid,true))printf("[SAVANA][EMS] session flush failed char=%d",gCharId[playerid]);
        EmsPayClaim(playerid,false);gEmsSession[playerid]=0;
    }
    gEmsSeconds[playerid]=0;gEmsRate[playerid]=0;gEmsSavedSeconds[playerid]=0;gEmsSavedCases[playerid]=0;
    if(gEmsStretcher[playerid])MedicalCarryDetach(playerid);
    EmsStretcherRelease(playerid);
    if(gEmsUniform[playerid]&&IsPlayerConnected(playerid)&&gActiveSkin[playerid]>0)SetPlayerSkin(playerid,gActiveSkin[playerid]);
    gEmsUniform[playerid]=false;
    return 1;
}
stock EmsReset(playerid)
{
    EmsTransportDetach(playerid,false);EmsStretcherRelease(playerid);
    gEmsOfferMedic[playerid]=0;gEmsOfferGen[playerid]=0;gEmsOfferType[playerid]=0;gEmsOfferUntil[playerid]=0;
    gEmsInterventions[playerid]=0;gEmsSpecialty[playerid]=0;gEmsAssignment[playerid]=0;gEmsWarnings[playerid]=0;
    return 1;
}
stock bool:EmsVehicleStopped(vehicleid)
{
    new Float:x,Float:y,Float:z;GetVehicleVelocity(vehicleid,x,y,z);
    return x*x+y*y+z*z<0.004;
}
stock EmsVehicleSpawn(playerid,kind)
{
    if(!gEmsReady||!BetaMedicOn(playerid)||kind<1||kind>5||gFacRank[playerid]<gEmsFleetRank[kind-1]||!AdminIdle(playerid)||!MedicalNear(playerid)||gMedicVehicle[playerid])return BetaNotice(playerid,"Hastanede gorev, uygun rutbe ve bos arac hakkı gerekli.");
    new bay=-1;
    for(new i;i<sizeof gMedicBayOwner;i++){if(kind==5&&i!=5)continue;if(kind!=5&&i==5)continue;if(!gMedicBayOwner[i]){bay=i;break;}}
    if(bay<0)return BetaNotice(playerid,"EMS parkinda yer yok.");
    new Float:x=1178.5+float(bay%3)*5.0,Float:y=-1308.0+float(bay/3)*8.0;
    if(kind==5){x=1198.0;y=-1308.0;}
    new vid=CreateVehicle(gEmsFleetModel[kind-1],x,y,13.9,90.0,1,3,-1,kind!=5);
    if(vid<=0||vid>MAX_VEHICLES)return BetaNotice(playerid,"Arac olusturulamadi.");
    gMedicVehicle[playerid]=vid;gMedicVehicleOwner[vid]=playerid+1;gMedicBay[playerid]=bay+1;gMedicBayOwner[bay]=playerid+1;
    EmsVehicleClear(vid);
    SetVehicleParamsEx(vid,1,0,0,0,0,0,0);SendClientMessage(playerid,COLOR_INFO,"Savana | %s EMS aracin hazir.",gEmsFleetName[kind-1]);return 1;
}
stock EmsVehicleReturn(playerid)
{
    new v=gMedicVehicle[playerid];if(!BetaMedicOn(playerid)||!MedicalNear(playerid)||!v||!IsValidVehicle(v)||!EmsVehicleStopped(v))return BetaNotice(playerid,"Hastanede, duran EMS aracinla islem yap.");
    new Float:x,Float:y,Float:z;GetVehiclePos(v,x,y,z);if(!IsPlayerInRangeOfPoint(playerid,20.0,x,y,z))return BetaNotice(playerid,"EMS aracina yaklas.");
    EmsVehicleClear(v);gMedicVehicleOwner[v]=0;gMedicVehicle[playerid]=0;DestroyVehicle(v);
    if(gMedicBay[playerid]){gMedicBayOwner[gMedicBay[playerid]-1]=0;gMedicBay[playerid]=0;}
    return BetaNotice(playerid,"EMS araci iade edildi.");
}
stock EmsNearbyAmbulance(playerid)
{
    if(GetPlayerVirtualWorld(playerid)||GetPlayerInterior(playerid))return 0;
    new best,Float:distance=8.0,Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
    for(new i;i<sizeof gMedicBayOwner;i++)
    {
        new p=gMedicBayOwner[i]-1;if(p<0||p>=MAX_PLAYERS)continue;
        new v=gMedicVehicle[p];if(!v||!IsValidVehicle(v)||GetVehicleModel(v)!=416||!EmsVehicleStopped(v))continue;
        new Float:d=GetVehicleDistanceFromPoint(v,x,y,z);if(d<distance){best=v;distance=d;}
    }
    return best;
}
stock EmsSiren(playerid,bool:lights)
{
    new v=GetPlayerVehicleID(playerid);
    if(!BetaMedicOn(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_DRIVER||!v||v!=gMedicVehicle[playerid]||GetVehicleModel(v)==487)return BetaNotice(playerid,"Gorevli EMS surucusu ve kara araci gerekli.");
    if(lights)
    {
        if(gEmsLampObject[v]){DestroyObject(gEmsLampObject[v]-1);gEmsLampObject[v]=0;}
        else
        {
            new obj=CreateObject(19620,0.0,0.0,-100.0,0.0,0.0,0.0);
            if(obj==INVALID_OBJECT_ID)return BetaNotice(playerid,"Tepe lambasi olusturulamadi.");
            new model=GetVehicleModel(v);new Float:height=model==416?1.4:model==426?0.9:1.1;
            AttachObjectToVehicle(obj,v,0.0,0.0,height,0.0,0.0,0.0);gEmsLampObject[v]=obj+1;
        }
    }
    else {gEmsSiren[v]=!gEmsSiren[v];SetVehicleParamsSirenState(v,gEmsSiren[v]);}
    return BetaNotice(playerid,lights?"Tepe lambasi degistirildi.":"Siren durumu degistirildi.");
}
stock EmsAid(playerid,target,kind,part)
{
    if(!gEmsReady||!BetaMedicOn(playerid)||!AdminIdle(playerid)||kind<1||kind>6||part<0||part>=MED_WOUND_PARTS||gFacRank[playerid]<(kind>=5?3:2)||!AdminTarget(target)||!MedicalIsDown(target)||!BetaMedicNear(playerid,target)||gMedRespawnPending[target]||gEmsTransportVehicle[target]||gMedCarriedBy[target]||LawRestricted(target))return BetaNotice(playerid,"Yakinda uygun yarali ve yetkili EMS gorevlisi gerekli.");
    if(gMedAssigned[target]&&gMedAssigned[target]!=playerid+1)return BetaNotice(playerid,"Vaka baska bir ekipte.");
    if(gEmsInterventions[target]&(1<<(kind-1)))return BetaNotice(playerid,"Bu vakada ayni mudahale zaten yapildi.");
    new bool:revive=kind==1||kind==6;
    new q[240];mysql_format(gDB,q,sizeof q,"INSERT INTO medical_assistance(patient_id,medic_id) VALUES(%d,%d)",gCharId[target],gCharId[playerid]);
    if(!InvSQL("START TRANSACTION"))return BetaNotice(playerid,"Veritabani mesgul.");
    if((revive&&!MedicalWrite(target,0,0,20,gMedCause[target]))||!InvSQL(q,1)||!EmsLog(playerid,target,1,kind*10+part)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return BetaNotice(playerid,"Mudahale kaydedilemedi.");}
    gEmsInterventions[target]|=1<<(kind-1);
    if(revive){MedicalFinish(target,20,false);gMedicDutyCases[playerid]++;BetaPatientClear(target);}
    RPChatSend(playerid,RP_ME,"yaraliya tibbi mudahalede bulunur.",true);
    BetaNotice(target,revive?"EMS ilk yardimi tamamlandi. Canin 20.":"EMS mudahalesi kaydedildi. Yaralanma suren degismedi.");
    return BetaNotice(playerid,"Mudahale kaydedildi.");
}
stock EmsStretcherStart(playerid,target)
{
    if(!BetaMedicOn(playerid)||!AdminIdle(playerid)||!MedicalCarryReady(playerid,target)||GetPlayerVirtualWorld(playerid)||GetPlayerInterior(playerid)||IsPlayerAttachedObjectSlotUsed(playerid,EMS_STRETCHER_SLOT))return BetaNotice(playerid,"Yakinda tasinacak yarali gerekli.");
    if(!SetPlayerAttachedObject(playerid,EMS_STRETCHER_SLOT,1997,1,0.10,1.15,-0.65,0.0,0.0,0.0))return BetaNotice(playerid,"Sedye gosterilemedi.");
    gEmsStretcher[playerid]=true;MedicalCarryStart(playerid,target);
    if(gMedCarryTarget[playerid]!=target+1){EmsStretcherRelease(playerid);return 1;}
    EmsLog(playerid,target,2,0);return BetaNotice(playerid,"Sedye ile tasiyorsun. /yaralibirak veya /hastasevk ID");
}
stock EmsTransport(playerid,target)
{
    if(!BetaMedicOn(playerid)||gFacRank[playerid]<2||!AdminTarget(target)||target==playerid||!MedicalIsDown(target)||!BetaMedicNear(playerid,target)||gMedRespawnPending[target]||gEmsTransportVehicle[target]||LawRestricted(target)||GetPlayerVirtualWorld(playerid)||GetPlayerInterior(playerid))return BetaNotice(playerid,"Yakinda uygun yarali gerekli.");
    if(gMedCarriedBy[target]&&gMedCarriedBy[target]!=playerid+1)return BetaNotice(playerid,"Yarali baska oyuncu tarafindan tasiniyor.");
    new v=EmsNearbyAmbulance(playerid);if(!v)return BetaNotice(playerid,"Duran ambulans gerekli.");
    new seat=2;
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(IsPlayerConnected(i)&&GetPlayerVehicleID(i)==v&&GetPlayerVehicleSeat(i)==seat)seat=3;
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(IsPlayerConnected(i)&&GetPlayerVehicleID(i)==v&&GetPlayerVehicleSeat(i)==seat)return BetaNotice(playerid,"Ambulans hasta koltugu dolu.");
    if(gMedCarriedBy[target])MedicalCarryDetach(target);
    new owner=gMedicVehicleOwner[v]-1;
    if(owner<0||owner>=MAX_PLAYERS)return BetaNotice(playerid,"Ambulans gorev disi.");
    gEmsTransportMedic[target]=owner+1;gEmsTransportGen[target]=gGeneration[owner];gEmsTransportVehicle[target]=v;
    ClearAnimations(target,SYNC_ALL);if(!PutPlayerInVehicle(target,v,seat)){EmsTransportDetach(target);return BetaNotice(playerid,"Hasta ambulansa alinamadi.");}
    TogglePlayerControllable(target,false);EmsLog(playerid,target,3,0);
    return BetaNotice(playerid,"Hasta ambulansa alindi. Hastanede /hastacikar ID.");
}
stock EmsTransportUnload(playerid,target)
{
    if(!BetaMedicOn(playerid)||gFacRank[playerid]<2||!AdminTarget(target)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||!gEmsTransportVehicle[target]||gEmsTransportVehicle[target]!=EmsNearbyAmbulance(playerid))return BetaNotice(playerid,"Yakinda duran hasta ambulansi gerekli.");
    EmsTransportDetach(target);EmsLog(playerid,target,4,0);return BetaNotice(playerid,"Hasta ambulans disina alindi.");
}
stock bool:EmsTreatmentValid(medic,patient,kind)
{
    return gEmsReady&&BetaMedicOn(medic)&&gFacRank[medic]>= (kind==6?4:3)&&AdminIdle(medic)&&(MedicalNear(medic)||HospitalTreatmentArea(medic))&&AdminTarget(patient)&&patient!=medic&&(MedicalNear(patient)||HospitalTreatmentArea(patient))&&BetaMedicNear(medic,patient)&&gMedLoaded[patient]&&gMedCode[patient]!=MED_CK&&gMedCode[patient]!=MED_TREAT&&!LawRestricted(patient)&&!gMedRespawnPending[patient]&&!gMedCarriedBy[patient]&&!gEmsTransportVehicle[patient]&&(MedicalIsDown(patient)?kind>1:AdminIdle(patient));
}
stock EmsTreatmentOffer(medic,patient,kind)
{
    if(kind<1||kind>6||!EmsTreatmentValid(medic,patient,kind))return BetaNotice(medic,"Hasta ve yetkili personel hastanede olmali; ameliyat Senior Paramedic+.");
    if(gEmsOfferUntil[patient]>gettime())return BetaNotice(medic,"Hasta zaten bir onay bekliyor.");
    new Float:hp;GetPlayerHealth(patient,hp);
    if(!MedicalIsDown(patient)&&kind>1&&hp>=100.0)return BetaNotice(medic,"Hastanin tedaviye ihtiyaci yok.");
    gEmsOfferMedic[patient]=medic+1;gEmsOfferGen[patient]=gGeneration[medic];gEmsOfferType[patient]=kind;gEmsOfferUntil[patient]=gettime()+30;
    new prompt[240];format(prompt,sizeof prompt,"%s: %s\nSure: %d saniye\nBanka faturasi: $%d\nOnaylarsan tedavi ve fatura baslar.",gCharName[medic],gEmsTreatmentName[kind-1],gEmsTreatmentTime[kind-1],gEmsTreatmentPrice[kind-1]);
    ShowPlayerDialog(patient,EMS_DIALOG,DIALOG_STYLE_MSGBOX,"All Saints | Tedavi onayi",prompt,"Onayla","Reddet");
    return BetaNotice(medic,"Hastanin onayi bekleniyor.");
}
stock EmsTreatmentReply(patient,bool:accept)
{
    new medic=gEmsOfferMedic[patient]-1,kind=gEmsOfferType[patient],expires=gEmsOfferUntil[patient],gen=gEmsOfferGen[patient];
    gEmsOfferMedic[patient]=0;gEmsOfferType[patient]=0;gEmsOfferUntil[patient]=0;gEmsOfferGen[patient]=0;
    if(medic<0||medic>=MAX_PLAYERS||kind<1||kind>6||expires<=gettime()||!AdminTarget(medic)||gGeneration[medic]!=gen)return BetaNotice(patient,"Gecerli tedavi teklifi yok.");
    if(!accept){BetaNotice(medic,"Hasta tedaviyi reddetti.");return BetaNotice(patient,"Tedavi reddedildi.");}
    if(!EmsTreatmentValid(medic,patient,kind))return BetaNotice(patient,"Konum veya yetki degisti. Teklif iptal.");
    new Float:hp;GetPlayerHealth(patient,hp);new health=MedicalIsDown(patient)?20:floatround(hp);
    if(health<1)health=1;if(health>100)health=100;
    if(kind>1&&health>=100)return BetaNotice(patient,"Tedavi gerekli degil.");
    new ends=gettime()+gEmsTreatmentTime[kind-1],fee=gEmsTreatmentPrice[kind-1],cause=kind==1?EMS_EXAM_CAUSE:0,q[512];
    if(!InvSQL("START TRANSACTION"))return BetaNotice(patient,"Veritabani mesgul.");
    mysql_format(gDB,q,sizeof q,"INSERT INTO ems_treatments(patient_id,medic_id,treatment,fee,started_at,ends_at) VALUES(%d,%d,%d,%d,UNIX_TIMESTAMP(),%d)",gCharId[patient],gCharId[medic],kind,fee,ends);
    new id=EmsInsert(q);if(!id){InvSQL("ROLLBACK");return BetaNotice(patient,"Tedavi kaydedilemedi.");}
    MedicalCapture(patient);
    mysql_format(gDB,q,sizeof q,"INSERT INTO character_bills(kind,asset_id,payer_id,due_at,amount,reason,officer_id) VALUES(5,%d,%d,UNIX_TIMESTAMP(),%d,'%e',%d)",id,gCharId[patient],fee,gEmsTreatmentName[kind-1],gCharId[medic]);
    if(!InvSQL(q,1)||!MedicalWrite(patient,MED_TREAT,ends,health,cause)||!EmsLog(medic,patient,5,kind)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return BetaNotice(patient,"Tedavi ve fatura kaydedilemedi.");}
    MedicalClose(patient);MedicalGhost(patient,false);
    gMedCode[patient]=MED_TREAT;gMedUntil[patient]=ends;gMedHP[patient]=health;gMedCause[patient]=cause;MedicalWoundClear(patient);MedicalApply(patient);
    gMedicDutyCases[medic]++;
    SendClientMessage(patient,COLOR_INFO,"Savana | %s basladi. %d saniye. $%d banka faturasi.",gEmsTreatmentName[kind-1],gEmsTreatmentTime[kind-1],fee);
    return BetaNotice(medic,"Tedavi basladi, fatura hastanin bankasina gonderildi.");
}
stock EmsTreatmentDialog(playerid,dialogid,response)
{
    if(dialogid!=EMS_DIALOG)return 0;
    EmsTreatmentReply(playerid,response!=0);return 1;
}
stock EmsTreatmentClosed(playerid)
{
    if(!gEmsReady||!gCharId[playerid])return 1;
    new q[256];mysql_format(gDB,q,sizeof q,"UPDATE ems_treatments SET status=IF(ends_at<=UNIX_TIMESTAMP(),1,2),finished_at=UNIX_TIMESTAMP() WHERE patient_id=%d AND status=0",gCharId[playerid]);
    InvSQL(q);return 1;
}
stock EmsJsonText(const input[],output[],size)
{
    new n;output[0]=EOS;
    for(new i;input[i]&&n+2<size;i++)
    {
        if(input[i]=='"'||input[i]=='\\'){if(n+3>=size)break;output[n++]='\\';output[n++]=input[i];}
        else if(input[i]<32)continue;
        else output[n++]=input[i];
    }
    output[n]=EOS;
    return 1;
}
stock EmsPatientRecordSave(playerid,target,const recordText[])
{
    if(!BetaMedicOn(playerid)||gFacRank[playerid]<3||!AdminTarget(target)||target==playerid||strlen(recordText)<3||strlen(recordText)>255||!gCharId[target])return BetaNotice(playerid,"Paramedic+ ve gecerli aktif hasta gerekli.");
    new q[512];mysql_format(gDB,q,sizeof q,"INSERT INTO ems_patient_records(patient_id,created_by,updated_by,record_text,created_at,updated_at) VALUES(%d,%d,%d,'%e',UNIX_TIMESTAMP(),UNIX_TIMESTAMP()) ON DUPLICATE KEY UPDATE updated_by=VALUES(updated_by),record_text=VALUES(record_text),updated_at=UNIX_TIMESTAMP()",gCharId[target],gCharId[playerid],gCharId[playerid],recordText);
    if(!InvSQL("START TRANSACTION"))return BetaNotice(playerid,"Veritabani mesgul.");
    if(!InvSQL(q,1)||!EmsLog(playerid,target,10,0,recordText)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return BetaNotice(playerid,"Hasta kaydi kaydedilemedi.");}
    EmsPatientHistoryEmit(playerid,target);
    return BetaNotice(playerid,"Hasta kaydi olusturuldu veya guncellendi.");
}
stock EmsPatientHistoryEmit(playerid,target)
{
    if(!BetaMedicOn(playerid)||gFacRank[playerid]<3||!AdminTarget(target)||!gCharId[target])return BetaNotice(playerid,"Paramedic+ ve gecerli hasta gerekli.");
    new q[320],body[2600],row[220],recordText[256],name[25],safeName[96],safeRecord[512];
    mysql_format(gDB,q,sizeof q,"SELECT record_text FROM ems_patient_records WHERE patient_id=%d LIMIT 1",gCharId[target]);
    new Cache:r=mysql_query(gDB,q);
    new bool:exists=false;
    if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows())
    {
        exists=true;
        cache_get_value_name(0,"record_text",recordText,sizeof recordText);
    }
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    CharDisplayName(gCharName[target],name,sizeof name);EmsJsonText(name,safeName,sizeof safeName);EmsJsonText(recordText,safeRecord,sizeof safeRecord);
    format(body,sizeof body,"{\"patient\":%d,\"name\":\"%s\",\"record\":\"%s\",\"treatments\":[",gCharId[target],safeName,exists?safeRecord:"");
    mysql_format(gDB,q,sizeof q,"SELECT t.id,t.treatment,t.fee,t.status,t.medic_id FROM ems_treatments t WHERE t.patient_id=%d ORDER BY t.id DESC LIMIT 10",gCharId[target]);
    r=mysql_query(gDB,q);
    new count;
    if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0)
    {
        for(new i,rows=cache_num_rows();i<rows;i++)
        {
            new id,kind,fee,status,medic;
            cache_get_value_name_int(i,"id",id);cache_get_value_name_int(i,"treatment",kind);
            cache_get_value_name_int(i,"fee",fee);cache_get_value_name_int(i,"status",status);cache_get_value_name_int(i,"medic_id",medic);
            if(kind<1||kind>6)continue;
            format(row,sizeof row,"%s{\"id\":%d,\"treatment\":%d,\"fee\":%d,\"status\":%d,\"medic\":%d}",count?",":"",id,kind,fee,status,medic);
            strcat(body,row,sizeof body);count++;
        }
    }
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    strcat(body,"]}",sizeof body);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:patienthistory",CEF_STR(body));
    return 1;
}
stock EmsPatientHistory(playerid,target)
{
    if(!BetaMedicOn(playerid)||gFacRank[playerid]<3||!AdminTarget(target))return BetaNotice(playerid,"Paramedic+ ve aktif hasta gerekli.");
    new q[320],body[1440],line[128];mysql_format(gDB,q,sizeof q,"SELECT t.id,t.treatment,t.fee,t.status,t.medic_id FROM ems_treatments t WHERE t.patient_id=%d ORDER BY t.id DESC LIMIT 10",gCharId[target]);
    new Cache:r=mysql_query(gDB,q);
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return BetaNotice(playerid,"Hasta kaydi okunamadi.");}
    format(body,sizeof body,"%s | Karakter #%d\n\n",gCharName[target],gCharId[target]);
    for(new i,rows=cache_num_rows();i<rows;i++)
    {
        new id,kind,fee,status,medic;cache_get_value_name_int(i,"id",id);cache_get_value_name_int(i,"treatment",kind);cache_get_value_name_int(i,"fee",fee);cache_get_value_name_int(i,"status",status);cache_get_value_name_int(i,"medic_id",medic);
        if(kind<1||kind>6)continue;
        format(line,sizeof line,"#%d %s $%d | Personel #%d | %s\n",id,gEmsTreatmentName[kind-1],fee,medic,status==1?"Tamamlandi":status==2?"Erken sonlandi":"Devam ediyor");strcat(body,line,sizeof body);
    }
    cache_delete(r);
    mysql_format(gDB,q,sizeof q,"SELECT COUNT(*) AS total FROM medical_assistance WHERE patient_id=%d",gCharId[target]);r=mysql_query(gDB,q);
    if(r!=MYSQL_INVALID_CACHE)
    {
        if(mysql_errno(gDB)==0&&cache_num_rows()==1)
        {
            new count;
            cache_get_value_name_int(0,"total",count);
            format(line,sizeof line,"\nKayitli saha mudahalesi: %d",count);
            strcat(body,line,sizeof body);
        }
        cache_delete(r);
    }
    ShowPlayerDialog(playerid,4984,DIALOG_STYLE_MSGBOX,"All Saints | Hasta sicili",body,"Kapat","");
    return 1;
}
stock EmsStaffChange(playerid,target,op,value,const reason[])
{
    new required=op==1?4:5;
    if(!BetaMedicOn(playerid)||gFacRank[playerid]<required||!BetaMedicalMember(target)||!AdminTarget(target)||target==playerid||gFacRank[target]>=gFacRank[playerid]||value<0||value>5)return BetaNotice(playerid,"Alt rutbeli EMS personeli ve uygun yetki gerekli.");
    if(op==3&&(!reason[0]||strlen(reason)>96))return BetaNotice(playerid,"Uyari nedeni gerekli.");
    if(!EmsStaffLoad(target)||!InvSQL("START TRANSACTION"))return BetaNotice(playerid,"Personel kaydi okunamadi.");
    new q[320];
    if(op==1)mysql_format(gDB,q,sizeof q,"UPDATE ems_staff SET specialty=%d,trained_at=UNIX_TIMESTAMP() WHERE character_id=%d",value,gCharId[target]);
    else if(op==2)mysql_format(gDB,q,sizeof q,"UPDATE ems_staff SET assignment=%d WHERE character_id=%d",value,gCharId[target]);
    else mysql_format(gDB,q,sizeof q,"UPDATE ems_staff SET warnings=warnings+1 WHERE character_id=%d",gCharId[target]);
    if(!InvSQL(q)||!EmsLog(playerid,target,5+op,value,reason)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return BetaNotice(playerid,"Personel degisikligi kaydedilemedi.");}
    EmsStaffLoad(target);BetaNotice(target,"EMS personel kaydin guncellendi.");return BetaNotice(playerid,"Personel islemi tamamlandi.");
}
stock EmsSalarySet(playerid,rank,rate)
{
    if(!BetaMedicOn(playerid)||gFacRank[playerid]<8||rank<1||rank>9||rate<0||rate>5000)return BetaNotice(playerid,"Deputy Chief+ ve 0-5000 maas gerekli.");
    new q[224];mysql_format(gDB,q,sizeof q,"UPDATE ems_salary SET hourly=%d WHERE rank_no=%d",rate,rank);
    if(!InvSQL("START TRANSACTION"))return BetaNotice(playerid,"Veritabani mesgul.");
    if(!InvSQL(q)||!EmsLog(playerid,playerid,9,rank*10000+rate)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return BetaNotice(playerid,"Maas kaydedilemedi.");}
    gEmsSalary[rank]=rate;return BetaNotice(playerid,"Maas yeni mesailer icin guncellendi.");
}
stock EmsFacet(playerid,output[],size)
{
    if(!gEmsSession[playerid]&&gEmsReady)EmsStaffLoad(playerid);
    new v=gMedicVehicle[playerid];
    new dutyState=gMedicDuty[playerid]?1:0;
    if(dutyState&&gMedicPatient[playerid]){dutyState=2;new patient=gMedicPatient[playerid]-1;if(AdminTarget(patient)&&BetaMedicNear(playerid,patient))dutyState=3;}
    if(v>0)for(new i,limit=PlayerSlotLimit();i<limit;i++)if(gEmsTransportVehicle[i]==v){dutyState=4;break;}
    format(output,size,",\"ems\":{\"state\":%d,\"seconds\":%d,\"rate\":%d,\"cases\":%d,\"vehicle\":%d,\"specialty\":%d,\"assignment\":%d,\"warnings\":%d}",dutyState,gEmsSeconds[playerid],gEmsRate[playerid],gMedicDutyCases[playerid],v,gEmsSpecialty[playerid],gEmsAssignment[playerid],gEmsWarnings[playerid]);
    return 1;
}
stock EmsTick(playerid,now)
{
    if(gEmsOfferUntil[playerid]&&now>=gEmsOfferUntil[playerid]){gEmsOfferUntil[playerid]=0;gEmsOfferMedic[playerid]=0;}
    if(gEmsSession[playerid]&&BetaMedicOn(playerid))
    {
        if(gEmsSeconds[playerid]<604800)gEmsSeconds[playerid]++;
        if(gEmsUniform[playerid]&&GetPlayerSkin(playerid)!=274)SetPlayerSkin(playerid,274);
        if(gEmsSeconds[playerid]%30==0&&EmsDutyFlush(playerid)&&gEmsSeconds[playerid]%3600==0)EmsPayClaim(playerid,false);
    }
    new v=gEmsTransportVehicle[playerid];
    if(v)
    {
        new medic=gEmsTransportMedic[playerid]-1;
        if(!MedicalIsDown(playerid)||!AdminTarget(medic)||gGeneration[medic]!=gEmsTransportGen[playerid]||!BetaMedicOn(medic)||!IsValidVehicle(v)||GetPlayerVehicleID(playerid)!=v){EmsTransportDetach(playerid);return 1;}
        new Float:x,Float:y,Float:z,Float:a;GetVehiclePos(v,x,y,z);GetVehicleZAngle(v,a);
        gMedPos[playerid][0]=x+floatcos(a,degrees)*2.2;gMedPos[playerid][1]=y+floatsin(a,degrees)*2.2;gMedPos[playerid][2]=z;gMedPos[playerid][3]=a;gMedWorld[playerid]=0;gMedInterior[playerid]=0;
        if(now%5==playerid%5)MedicalWrite(playerid,MED_DOWN,gMedUntil[playerid],gMedHP[playerid],gMedCause[playerid]);
    }
    return 1;
}
stock EmsCommand(playerid,const cmdtext[])
{
    new cursor,cmd[24],arg[24],value,extra,target,op;
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/tedavikabul",true))return EmsTreatmentReply(playerid,true);
    if(!strcmp(cmd,"/tedavireddet",true))return EmsTreatmentReply(playerid,false);
    if(!strcmp(cmd,"/emsmaasal",true)){if(!AdminIdle(playerid))return BetaNotice(playerid,"Once acik islemleri bitir.");EmsPayClaim(playerid,true);return 1;}
    if(!strcmp(cmd,"/emsarac",true))op=1;
    else if(!strcmp(cmd,"/emsaraciade",true))return EmsVehicleReturn(playerid);
    else if(!strcmp(cmd,"/emssiren",true))return EmsSiren(playerid,false);
    else if(!strcmp(cmd,"/emslamba",true))return EmsSiren(playerid,true);
    else if(!strcmp(cmd,"/sedye",true))op=3;
    else if(!strcmp(cmd,"/hastasevk",true))op=4;
    else if(!strcmp(cmd,"/hastacikar",true))op=5;
    else if(!strcmp(cmd,"/tedavi",true))op=6;
    else if(!strcmp(cmd,"/mudahale",true))op=7;
    else if(!strcmp(cmd,"/emsuzmanlik",true))op=8;
    else if(!strcmp(cmd,"/emsgorevata",true))op=9;
    else if(!strcmp(cmd,"/emsuyari",true))op=10;
    else if(!strcmp(cmd,"/emsmaas",true))op=11;
    else if(!strcmp(cmd,"/hastasorgula",true))op=12;
    else return 0;
    if(!AdminTarget(playerid))return 1;
    if(!AdminArg(cmdtext,cursor,arg,sizeof arg))
    {
        if(op==3){if(!BetaMedicOn(playerid))return BetaNotice(playerid,"EMS mesaisi gerekli.");if(gMedCarryTarget[playerid])return MedicalCarryDetach(playerid);for(new i,limit=PlayerSlotLimit();i<limit;i++)if(AdminTarget(i)&&MedicalIsDown(i)&&BetaMedicNear(playerid,i))return EmsStretcherStart(playerid,i);return BetaNotice(playerid,"/sedye [yarali ID]");}
        if(op==11){if(!BetaMedicalMember(playerid))return BetaNotice(playerid,"EMS uyeligi gerekli.");for(new i=1;i<=9;i++)SendClientMessage(playerid,COLOR_INFO,"EMS rutbe %d | Saatlik $%d",i,gEmsSalary[i]);return 1;}
        return BetaNotice(playerid,"Gecerli ID/deger gir.");
    }
    target=AdminNumber(arg,MAX_PLAYERS-1);if(target<0)return BetaNotice(playerid,"Gecersiz deger.");
    if(op==1&&AdminEnd(cmdtext,cursor))return EmsVehicleSpawn(playerid,target);
    if(op==3&&AdminEnd(cmdtext,cursor))return EmsStretcherStart(playerid,target);
    if(op==4&&AdminEnd(cmdtext,cursor))return EmsTransport(playerid,target);
    if(op==5&&AdminEnd(cmdtext,cursor))return EmsTransportUnload(playerid,target);
    if(op==12&&AdminEnd(cmdtext,cursor))return EmsPatientHistory(playerid,target);
    if(op==10){while(cmdtext[cursor]==' ')cursor++;if(!cmdtext[cursor]||strlen(cmdtext[cursor])>96)return BetaNotice(playerid,"/emsuyari ID neden");return EmsStaffChange(playerid,target,3,0,cmdtext[cursor]);}
    if(!AdminArg(cmdtext,cursor,arg,sizeof arg))
    {
        if(op==7)return EmsAid(playerid,target,1,0);
        return BetaNotice(playerid,"Gecerli ikinci deger gir.");
    }
    value=AdminNumber(arg,op==11?5000:6);
    if(value<0)return BetaNotice(playerid,"Gecersiz deger.");
    if(op==7)
    {
        if(AdminArg(cmdtext,cursor,arg,sizeof arg))
        {
            extra=AdminNumber(arg,7);
            if(extra<0)return BetaNotice(playerid,"Bolge 0-7 olmali.");
        }
        if(AdminEnd(cmdtext,cursor))return EmsAid(playerid,target,value,extra);
    }
    if(!AdminEnd(cmdtext,cursor))return BetaNotice(playerid,"Gecersiz parametre.");
    if(op==6)return EmsTreatmentOffer(playerid,target,value);
    if(op==8||op==9)return EmsStaffChange(playerid,target,op==8?1:2,value,"");
    if(op==11)return EmsSalarySet(playerid,target,value);
    return BetaNotice(playerid,"Gecersiz parametre.");
}
