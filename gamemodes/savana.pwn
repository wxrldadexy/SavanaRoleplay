#include <open.mp>
#include <a_mysql>
#include <bcrypt>
#include <cef>

#include <savana_config>
#include <savana_texts>
#include <savana_database>
#include <savana_sessions>
#include <savana_scene>
#include <savana_auth>
#include <savana_skin_catalog>
// Character, position and CEF hooks reference the wardrobe before its implementation.
forward bool:LawRestricted(playerid);
forward DispatchNew(source,kind);
forward DispatchCommands(playerid,const cmdtext[]);
forward BetaFactionRankMax(faction);
forward PropertyGpsStopDispatch(playerid);
forward DispatchShot(playerid);
forward DispatchRefresh(playerid,force=0);
forward DispatchReset(playerid);
forward PropertyGpsStop(playerid);
forward bool:PropertyGpsStart(playerid,code,vehicle,Float:x,Float:y,Float:z,bool:unknownZ=false);
forward bool:AmmuPosition(world,interior,Float:x,Float:y,Float:z);
forward bool:TransitionActive(playerid);
forward bool:TransitionDamage(playerid,issuerid,Float:amount);
forward bool:BillingRestricted(kind,id,owner);
forward bool:LockpickValid(playerid);
forward bool:LawOnDuty(playerid);
forward LawDutyOff(playerid);
forward LawUncuff(playerid);
forward bool:LawPosition(world,interior,Float:x,Float:y,Float:z);
forward TaxiResetPlayer(playerid);
forward TaxiPhoneAction(playerid,action,a,b);
forward bool:TaxiPhoneInCar(playerid);
forward TaxiHud(playerid);
forward bool:FacValid(playerid);
forward bool:AdminIdle(target);
forward SavanaCefFactionEvent(playerid,browserid,op,target,value,extra,revision,const name[]);
forward SavanaCefFactionAdminOpen(playerid,browserid,version);
forward FacOpen(playerid);
forward AnimCommand(playerid,const cmdtext[]);
forward EmsTreatmentOffer(medic,patient,kind);
forward bool:BincoLoad(playerid);
forward bool:BincoPosition(world,interior,Float:x,Float:y,Float:z);
forward bool:BincoValid(playerid);
forward bool:AccessoryEditing(playerid);
forward bool:PhoneFitEditing(playerid);
forward PhoneFitCancel(playerid,bool:cancelNative=true);
forward bool:BincoSaveTransform(playerid,category,model,const Float:values[],bool:defaults=false);
forward bool:AdminAudit(playerid,target,const action[],amount=0,item=0,const detail[]="");
forward bool:WeaponInfo(playerid,&model,&serial);
forward bool:ArmoryLog(serial,actor,target,const action[],kind=0,id=0);
forward bool:ArmoryCanMove(item);
forward bool:ArmoryStorageRead(kind,id,&serial,&model,&ammo);
forward bool:ArmoryEmpty(kind,id);
forward ArmoryGive(playerid,target,item,amount);
forward ArmoryMove(playerid,kind,id,slot,item,amount,direction);
forward ArmoryRefresh(kind,id,actor);
forward bool:BetaValid(playerid);
forward bool:CityValid(playerid);
forward CitySnapshot(playerid);
forward CityRefresh(playerid);
forward CityVehicleFit(slot);
forward bool:CityCanDrive(playerid);
forward CityCommand(playerid,const cmdtext[]);
forward CityTick(playerid);
forward BetaSnapshot(playerid);
forward BetaRelease(playerid);
forward BetaMedicOff(playerid);
forward bool:HospitalPosition(world,interior,Float:x,Float:y,Float:z);
forward bool:HospitalClientReady(playerid);
forward bool:HospitalEnsurePlayerMap(playerid);
forward HospitalExteriorPosition(&Float:x,&Float:y,&Float:z,&Float:a);
forward bool:HospitalDutyNear(playerid);
forward bool:HospitalMenuValid(playerid);
forward HospitalMenuSnapshot(playerid);
forward SavanaCefHospitalEvent(playerid,browserid,action);
forward bool:HospitalTreatmentArea(playerid);
forward bool:HospitalDepotNear(playerid);
forward HospitalDepotTransfer(playerid,id,item,amount,direction);
forward bool:EmsStart();
forward bool:EmsDutyBegin(playerid);
forward EmsDutyEnd(playerid);
forward EmsReset(playerid);
forward EmsTick(playerid,now);
forward EmsVehicleClear(vehicleid);
forward EmsVehicleSpawn(playerid,kind);
forward EmsCommand(playerid,const cmdtext[]);
forward EmsTreatmentDialog(playerid,dialogid,response);
forward EmsStretcherRelease(playerid);
forward EmsTransportDetach(playerid,bool:place=true);
forward EmsTreatmentClosed(playerid);
forward EmsPatientHistory(playerid,target);
forward EmsAid(playerid,target,kind,part);
forward EmsFacet(playerid,output[],size);
forward bool:BetaMedicalMember(playerid);
forward bool:BetaMedicalDuty(playerid);
forward BetaCommand(playerid,const cmdtext[]);
forward BetaPatientClear(playerid);
forward BetaTick(playerid,now,phase);
forward BetaPerformance(start,players);
forward SavanaCefBetaEvent(playerid,browserid,op,id,revision,const body[]);
forward SavanaCefBetaAdminOpen(playerid,browserid,version);
forward bool:ExamActive(playerid);
forward bool:WeaponSpendShot(playerid,WEAPON:weaponid);
forward Float:ExamSpeed(vehicleid);
forward bool:ServiceValid(playerid);
forward bool:VehicleNeedsRepair(slot);
forward SalePost(playerid,id,price);
forward bool:VehicleTesting(playerid);
forward bool:JobActive(playerid);
forward bool:EcoValid(playerid);
forward bool:EcoBusinessPosition(world,interior,Float:x,Float:y,Float:z);
forward SavanaCefAdminBizEvent(playerid,browserid,op,id,value,preset,const name[]);
forward EcoJobCancel(playerid,const message[]="");
forward SavanaCefEcoEvent(playerid,browserid,action,amount,revision);
forward WeaponHolster(playerid,bool:emote=false);
forward DocumentShow(playerid,target,item=5);
forward bool:AdminFlyActive(playerid);
#include <savana_ems_state>
#include <savana_characters>
#include <savana_rpchat>
#include <savana_needs>
#include <savana_itemanim>
#include <savana_inventory>
#include <savana_government>
#include <savana_address_zones>
#include <savana_property>
#include <savana_bank>
#include <savana_market>
#include <savana_position>
#include <savana_vehicle>
#include <savana_fuel_protection>
#define ANIM_MODE (11)
forward bool:AnimValid(playerid);
forward bool:AnimNear(playerid,target,bool:allowMenu=false);
forward SavanaCefAnimAction(playerid,browserid,action,id,arg,revision);
forward SavanaCefAnimSearch(playerid,browserid,page,revision,const query[]);
#include <savana_cef>
#include <savana_hud>
#include <savana_admin>
#include <savana_house>
#include <savana_documents>
#include <savana_phone>
#include <savana_medical>
#include <savana_calls>
#include <savana_binco>
#include <savana_anim_catalog>
#include <savana_anim>
#include <savana_phone_fit>
#include <savana_services>
#include <savana_factions>
#include <savana_law>
#include <savana_economy>
#include <savana_armory>
#include <savana_beta>
#include <savana_city>
#include <savana_mapedit>
#include <savana_address_gps>
#include <savana_dispatch>
#include <savana_fly>
#include <savana_transition>
#include <savana_billing>
#include <savana_ems>
#include <savana_hospital>
#include <savana_vehicle_extra>
#include <savana_garage_edit>
#include <savana_vehicle_market>
#include <savana_news>
#include <savana_tolls>
#include <savana_help>
#include <savana_ui_input>
#include <savana_lockpick>

// Reserve bounded headroom for CEF string events and nested SQL/list callbacks.
#pragma dynamic 32768

main() {}

public OnGameModeInit()
{
    SetGameModeText("Savana Roleplay v0.56");
    SavanaTextLoad();
    DisableInteriorEnterExits();
    print("[SAVANA] Vanilla interior markers disabled=1");
    ShowPlayerMarkers(PLAYER_MARKERS_MODE_OFF);
    EnableStuntBonusForAll(false);
    AddPlayerClass(0, SCENE_X, SCENE_Y+SCENE_GROUP_RADIUS, SCENE_Z, 0.0, WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);
    printf("[SAVANA] NPC ready=%d", SceneNPCSmoke());
    SavanaCefInit();
    DatabaseStart();
    printf("[SAVANA] ADDRESS ready=%d",AddressStart());
    printf("[SAVANA] MAPEDIT ready=%d",MapEditLoad());
    printf("[SAVANA] ATM ready=%d", BankSetup());
    printf("[SAVANA] BINCO ready=%d",BincoStart());
    printf("[SAVANA] ANIM ready=%d",AnimStart());
    printf("[SAVANA] MARKET ready=%d", MarketSetup());
    printf("[SAVANA] POSITION ready=%d", PositionStart());
    printf("[SAVANA] VEHICLES ready=%d",VehicleStart());
    printf("[SAVANA] SAFE PUMPS ready=%d",FuelProtectionStart());
    printf("[SAVANA] ADMIN ready=%d",AdminStart());
    printf("[SAVANA] HOUSES ready=%d",HouseStart());
    printf("[SAVANA] BILLING ready=%d",BillingStart());
    printf("[SAVANA] DOCUMENTS ready=%d",DocumentStart());
    printf("[SAVANA] SERVICES ready=%d",ServiceStart());
    printf("[SAVANA] ECONOMY ready=%d",EcoStart());
    printf("[SAVANA] LAW ready=%d",LawStart());
    printf("[SAVANA] BETA ready=%d",BetaStart());
    printf("[SAVANA] CITY ready=%d",CityStart());
    printf("[SAVANA] AUTO MARKET ready=%d",SaleStart());
    printf("[SAVANA] NEWS ready=%d",NewsLoad());
    printf("[SAVANA] TOLLS ready=%d",TollStart());
    PhonePropStart();
    printf("[SAVANA] PHONEFIT ready=%d",PhoneFitLoad());
    printf("[SAVANA] PHONE ready=%d",DatabaseReady());
    printf("[SAVANA] MEDICAL ready=%d",MedicalStart());
    printf("[SAVANA] HOSPITAL ready=%d",HospitalStart());
    printf("[SAVANA] CALLS ready=%d",CallStart());
    printf("[SAVANA] GROUND disabled=1");
    printf("[SAVANA] NEEDS ready=%d", NeedsStart());
    printf("[SAVANA] CORE v0.56 | DB ready=%d", DatabaseReady());
    return 1;
}
public OnGameModeExit()
{
    EcoStop();
    CallStop();
    MedicalStop();
    DocumentStop();
    HouseStop();
    TollStop();SaleStop();BillingStop();VehicleStop();
    PositionStop();
    MarketStop();
    NeedsStop();
    for (new i, slotLimit = PlayerSlotLimit(); i < slotLimit; i++)
    {
        if (!IsPlayerConnected(i) || IsPlayerNPC(i)) continue;
        BetaReset(i);ExamEnd(i,false,"");WeaponHolster(i);
        PhoneFitCancel(i);
        DocumentAbort(i);
        VehicleReset(i);
        MarketReset(i);
        InvClose(i);
        BankReset(i);
        SavanaCefReset(i);
        HudStop(i);
        ItemAnimStop(i,true);
        AnimReset(i);
        CharacterReset(i);
        SessionEnd(i);
    }
    HospitalStop();
    DatabaseStop();
    return 1;
}
public OnPlayerConnect(playerid)
{
    if (IsPlayerNPC(playerid)) return 1;
    // Remove Sprunk world and interior vending model instances once per connection.
    RemoveBuildingForPlayer(playerid,955,0.0,0.0,0.0,6000.0);
    RemoveBuildingForPlayer(playerid,1775,0.0,0.0,0.0,6000.0);
    FuelProtectionPlayer(playerid);VehicleRemoveVanillaGarageDoors(playerid);MapEditReset(playerid);BankAtmEditCancel(playerid);GarageCancel(playerid);PropertyGpsReset(playerid);
    CityReset(playerid);BetaReset(playerid);EcoReset(playerid);
    LawReset(playerid);FacReset(playerid);
    ExamEnd(playerid,false,"");WeaponClearNative(playerid);ServiceRelease(playerid);
    DisablePlayerCheckpoint(playerid);
    DisablePlayerRaceCheckpoint(playerid);
    NeedsReset(playerid);
    HudReset(playerid);
    ItemAnimStop(playerid,false);
    AdminFlyStop(playerid,false);
    PositionReset(playerid);
    VehicleReset(playerid);
    SessionStart(playerid);
    PhoneFitCancel(playerid);
    AnimReset(playerid);
    printf("[SAVANA][SESSION] connect player=%d gen=%d",playerid,gGeneration[playerid]);
    MedicalReset(playerid);
    HouseOfferReset(playerid);
    TransitionStop(playerid,false);VehicleTimedCancel(playerid,false);
    RPChatReset(playerid);gTollPendingId[playerid]=0;gTollPendingVehicle[playerid]=0;gTollPendingFee[playerid]=0;
    CallReset(playerid);gCallLast[playerid]=0;
    gPhoneCustomReady[playerid]=false;
    HospitalPlayerReset(playerid);
    PhoneReset(playerid);
    MarketReset(playerid);
    InvClose(playerid);
    SavanaCefBeginSession(playerid);
    BincoReset(playerid);
    BankReset(playerid);
    CharacterReset(playerid);
    SetPlayerVirtualWorld(playerid, SCENE_WORLD_BASE + playerid);
    SetPlayerPos(playerid, SCENE_X, SCENE_Y+SCENE_GROUP_RADIUS, SCENE_Z);
    SetSpawnInfo(playerid, NO_TEAM, 0, SCENE_X, SCENE_Y+SCENE_GROUP_RADIUS, SCENE_Z, 0.0, WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);
    TogglePlayerSpectating(playerid, true);
    SceneLoginCamera(playerid);
    AuthStart(playerid);
    return 1;
}
public OnPlayerFinishedDownloading(playerid, virtualworld)
{
    if(!IsPlayerNPC(playerid) && (gPhoneCustomEnabled||gPhoneCallCustomEnabled) && !gPhoneCustomReady[playerid])
    {
        gPhoneCustomReady[playerid]=true;
        printf("[SAVANA][PHONE] player=%d models ready world=%d",playerid,virtualworld);
    }
    return 1;
}
public OnPlayerDisconnect(playerid, reason)
{
    if (IsPlayerNPC(playerid)) return 1;
    EmsTransportDetach(playerid,false);MedicalCarryDetach(playerid);RPChatReset(playerid);AdminFlyStop(playerid,false);BankAtmEditCancel(playerid);GarageCancel(playerid);PropertyGpsReset(playerid);
    printf("[SAVANA][SESSION] disconnect player=%d reason=%d gen=%d char=%d med=%d pending=%d",playerid,reason,gGeneration[playerid],gCharId[playerid],gMedCode[playerid],_:gMedRespawnPending[playerid]);
    TransitionStop(playerid,false);VehicleTimedCancel(playerid,false);
    CityReset(playerid);BetaReset(playerid);EcoReset(playerid);
    LawReset(playerid);FacReset(playerid);
    ExamEnd(playerid,false,"");WeaponClearNative(playerid);
    PhoneFitCancel(playerid);
    AnimReset(playerid);
    CallFinish(playerid,4);
    MedicalSave(playerid);
    DocumentAbort(playerid);
    VehiclePlayerLeave(playerid);
    PositionSave(playerid);
    HospitalPlayerReset(playerid);
    BincoReset(playerid);
    PositionReset(playerid);
    ItemAnimStop(playerid,false);
    HudReset(playerid);
    NeedsReset(playerid);
    MarketReset(playerid);
    if(gPepperTimer[playerid]){KillTimer(gPepperTimer[playerid]);gPepperTimer[playerid]=0;}
    InvClose(playerid);
    SavanaCefReset(playerid);
    BankReset(playerid);
    CharacterReset(playerid);
    MedicalReset(playerid);
    HouseOfferReset(playerid);
    SessionEnd(playerid);
    return 1;
}
public OnPlayerRequestClass(playerid, classid)
{
    if (IsPlayerNPC(playerid)) return 1;
    #pragma unused classid
    MedicalHideSpawn(playerid);
    if(CharacterReady(playerid)&&gMedCode[playerid])
    {
        MedicalPrepareSpawn(playerid);
        if(GetPlayerSkin(playerid)!=gActiveSkin[playerid])SetPlayerSkin(playerid,gActiveSkin[playerid]);
        MedicalReleaseSpawnInput(playerid);MedicalQueueRespawn(playerid);
    }
    return 0; // Human character selection is controlled by Savana, never the native class menu.
}
public OnPlayerRequestSpawn(playerid)
{
    if (IsPlayerNPC(playerid)) return 1;
    MedicalHideSpawn(playerid);
    if(CharacterReady(playerid)&&gMedCode[playerid]){MedicalPrepareSpawn(playerid);MedicalReleaseSpawnInput(playerid);MedicalQueueRespawn(playerid);}
    return SessionReady(playerid) && gCharPhase[playerid] == CHAR_STAGE;
}
public OnPlayerSpawn(playerid)
{
    if (IsPlayerNPC(playerid)) return 1;
    if (SessionReady(playerid) && gCharPhase[playerid] == CHAR_STAGE) return CharStageSpawn(playerid);
    if (!CharacterReady(playerid))
    {
        TogglePlayerSpectating(playerid, true);
        return 1;
    }
    WeaponHolster(playerid);
    new bool:initial=!gMedLoaded[playerid];
    MedicalCancelRespawn(playerid);
    if(!initial&&gMedCode[playerid]&&gMedCode[playerid]!=MED_CK)
    {
        printf("[SAVANA][MED] resume player=%d gen=%d char=%d code=%d",playerid,gGeneration[playerid],gCharId[playerid],gMedCode[playerid]);
        MedicalReleaseSpawnInput(playerid);
        SetPlayerSpecialAction(playerid,SPECIAL_ACTION_NONE);
        SetPlayerSkin(playerid,gActiveSkin[playerid]);
        AccessoriesRefresh(playerid);
        ResetPlayerWeapons(playerid);
        MedicalApply(playerid);
        SetCameraBehindPlayer(playerid);
        if(!gBankReady[playerid])BankLoad(playerid,false);
        else BankHUD(playerid);
        HudTick(playerid);
        return 1;
    }
    ItemAnimStop(playerid,true);
    SetPlayerSpecialAction(playerid,SPECIAL_ACTION_NONE);
    PositionSpawn(playerid);
    SetPlayerTime(playerid, 12, 0);
    ResetPlayerWeapons(playerid);
    SetPlayerSkin(playerid, gActiveSkin[playerid]);
    AccessoriesRefresh(playerid);
    SetCameraBehindPlayer(playerid);
    TogglePlayerControllable(playerid, true);
    BankReset(playerid);
    ResetPlayerMoney(playerid);
    BankLoad(playerid, false);
    if(!EcoLoad(playerid))EcoNotice(playerid,"Ekonomi verisi yuklenemedi; /ekonomi ile yeniden dene.");
    if (!NeedsLoad(playerid)) SendClientMessage(playerid,COLOR_ERROR,"Savana | Ihtiyac verisi yuklenemedi. /hud ile yeniden deneyin.");
    if(!DocumentSeed(gCharId[playerid]))SendClientMessage(playerid,COLOR_ERROR,"Savana | Kimlik kaydi hazirlanamadi.");
    ItemAnimPreload(playerid);
    HudTick(playerid);
    SetPlayerMapIcon(playerid,35,VEH_DEALER_X,VEH_DEALER_Y,VEH_DEALER_Z,55,0,MAPICON_LOCAL);
    ServiceIcons(playerid);
    MapEditIcons(playerid);
    printf("[SAVANA][CEF] spawn player=%d init=%d ready=%d hud=%d",playerid,gCefInitState[playerid],_:gCefReady[playerid],gHudBrowser[playerid]);
    if(!MedicalLoad(playerid)){printf("[SAVANA][MED] load failed player=%d gen=%d char=%d",playerid,gGeneration[playerid],gCharId[playerid]);SendClientMessage(playerid,COLOR_ERROR,"Savana | Saglik kaydi acilamadi.");Kick(playerid);return 1;}
    if(initial){AnimLoad(playerid);if(!FacLoad(playerid)||!LawLoad(playerid)||!CityLoad(playerid)){SendClientMessage(playerid,COLOR_ERROR,"Savana | Birlik/sicil kaydi okunamadi.");Kick(playerid);return 1;}}
    if(!gMedCode[playerid])WeaponRestoreNative(playerid);
    BillingNotify(playerid);
    if(initial&&!gMedCode[playerid])SendClientMessage(playerid,COLOR_INFO,"Savana | Karakteriniz ile Los Santos'a hos geldiniz.");
    return 1;
}
public OnPlayerDeath(playerid, killerid, WEAPON:reason)
{
    if (IsPlayerNPC(playerid)) return 1;
    #pragma unused killerid
    HospitalBedRelease(playerid,false);
    EmsTransportDetach(playerid);MedicalCarryDetach(playerid);AdminFlyStop(playerid,false);GarageCancel(playerid);
    AnimInterrupt(playerid,false);
    AccessoryCancelEdit(playerid);
    if(CharacterReady(playerid))MedicalHideSpawn(playerid);
    CallFinish(playerid,4);
    new bool:dispatchOfficer=CharacterReady(playerid)&&LawOnDuty(playerid);
    if(CharacterReady(playerid) && !MedicalDown(playerid,_:reason)){SendClientMessage(playerid,COLOR_ERROR,"Savana | Yaralanma kaydedilemedi.");Kick(playerid);return 1;}
    if(dispatchOfficer&&MedicalIsDown(playerid))DispatchNew(playerid,3);
    DocumentAbort(playerid);
    // Keep the existing passive HUD browser; avoid a destroy/create race on respawn.
    if(gCefOpen[playerid])SavanaCefClose(playerid);
    if (gItemAnimTimer[playerid]) ClearAnimations(playerid,SYNC_ALL);
    ItemAnimStop(playerid,false);
    NeedsSave(playerid);
    VehiclePlayerLeave(playerid);
    if(CharacterReady(playerid))PositionSave(playerid);
    MarketReset(playerid);
    InvClose(playerid);
    // Keep the wallet for the same character. BankClose invalidates in-flight operations.
    if (gBankPhase[playerid] != BANK_CLOSED) BankClose(playerid);
    if(CharacterReady(playerid)&&gMedCode[playerid]){gMedPose[playerid]=false;MedicalReleaseSpawnInput(playerid);MedicalQueueRespawn(playerid);}
    if (SessionReady(playerid) && !CharacterReady(playerid))
        return AuthClose(playerid, "Sahne oturumu sonlandi. Tekrar baglanin.");
    return 1;
}
public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    if(HospitalDoorDialog(playerid,dialogid,response,listitem))return 1;
    if(SavanaCefInputDialog(playerid,dialogid,response,inputtext))return 1;
    if(TollDialog(playerid,dialogid,response))return 1;
    if(VehicleFuelDialog(playerid,dialogid,response,listitem))return 1;
    if(VehicleSellDialog(playerid,dialogid,response))return 1;
    if(MapEditDialog(playerid,dialogid,response,listitem))return 1;
    if(BankAtmAdminDialog(playerid,dialogid,response))return 1;
    if(PhoneFitDialog(playerid,dialogid,response,listitem))return 1;
    if(EmsTreatmentDialog(playerid,dialogid,response))return 1;
    if(MedicalDialog(playerid,dialogid,response))return 1;
    if (AuthDialog(playerid, dialogid, response, inputtext)) return 1;
    return CharDialog(playerid, dialogid, response, listitem, inputtext);
}
public OnPlayerText(playerid, text[])
{
    if (CharacterReady(playerid)) RPChatSend(playerid, RP_IC, text);
    return 0;
}
public OnPlayerCommandText(playerid, cmdtext[])
{
    if(gBincoPending[playerid])return 1;
    if(TransitionActive(playerid))return 1;
    if (!SessionReady(playerid)) return 1;
    if(MedicalCarryActive(playerid))
    {
        if(!strcmp(cmdtext,"/sedye",true))return MedicalCarryDetach(playerid);
        if(!strcmp(cmdtext,"/hastasevk ",true,11)&&EmsCommand(playerid,cmdtext))return 1;
        if(MedicalPlayerCommand(playerid,cmdtext)||RPChatCommand(playerid,cmdtext))return 1;
        return AdminNotice(playerid,"Once /yaralibirak kullanin.");
    }
    if(gAdminFly[playerid]){if(AdminFlyCommand(playerid,cmdtext))return 1;return AdminNotice(playerid,"Once /fly kapatin.");}
    if(gVehicleMode[playerid]==4 || gVehTest[playerid])
    {
        if(!strcmp(cmdtext,"/galericik",true))
        {
            if(gVehTest[playerid])return VehicleTestEnd(playerid,true);
            return VehicleClose(playerid);
        }
        return VehicleNotice(playerid,"Once galeri veya test surusunu bitir. /galericik");
    }
    if(ExamActive(playerid))
    {
        if(!strcmp(cmdtext,"/sinaviptal",true))return ServicePlayerCommand(playerid,cmdtext);
        return ServiceNotice(playerid,"Once direksiyon sinavini bitir veya /sinaviptal yaz.");
    }
    if(gAtmEditId[playerid])
    {
        if(!strcmp(cmdtext,"/atmiptal",true)){BankAtmEditCancel(playerid);return AdminNotice(playerid,"ATM duzenleme iptal.");}
        return AdminNotice(playerid,"Once ATM duzenleyiciyi bitir veya /atmiptal yaz.");
    }
    if(GarageEditing(playerid))
    {
        if(!strcmp(cmdtext,"/kapiiptal",true))
        {
            GarageCancel(playerid);
            return AdminNotice(playerid,"Kapi duzenleme iptal.");
        }
        return AdminNotice(playerid,"Once kapi duzenlemeyi bitir veya /kapiiptal yaz.");
    }
    if(PhoneFitEditing(playerid))
    {
        if(!strcmp(cmdtext,"/telefonayariptal",true)||gPhoneFitPreview[playerid]){if(PhoneFitCommand(playerid,cmdtext))return 1;}
        return PhoneFitNotice(playerid,"Once telefon ayarini bitir veya /telefonayariptal yaz.");
    }
    if(AccessoryEditing(playerid))
    {
        if(!strcmp(cmdtext,"/aksesuariptal",true))return AccessoryCancelEdit(playerid);
        SendClientMessage(playerid,COLOR_INFO,"Binco | Once aksesuar ayarini bitir veya /aksesuariptal yaz.");
        return 1;
    }
    if(HospitalCommand(playerid,cmdtext))return 1;
    if(EmsCommand(playerid,cmdtext))return 1;
    if(DispatchCommands(playerid,cmdtext))return 1;
    if(BetaCommand(playerid,cmdtext))return 1;
    if(MedicalAdminCommand(playerid,cmdtext))return 1;
    if(LawCommand(playerid,cmdtext))return 1;
    if(LawRestricted(playerid)){if(RPChatCommand(playerid,cmdtext))return 1;return LawNotice(playerid,"Kelepceli veya hapisteyken bu islem yapilamaz.");}
    if(MedicalPlayerCommand(playerid,cmdtext))return 1;
    if(MedicalBlocked(playerid))
    {
        if(RPChatCommand(playerid,cmdtext))return 1;
        if(!strcmp(cmdtext,"/admin",true)&&AdminLevel(playerid)>0)return AdminCommand(playerid,cmdtext);
        SendClientMessage(playerid,COLOR_ERROR,"Savana | Yarali veya tedavideyken bu islemi yapamazsin.");return 1;
    }
    if (!strcmp(cmdtext,"/radial",true)) return SavanaCefRadialOpen(playerid);
    if(NewsCommand(playerid,cmdtext)||TollCommand(playerid,cmdtext)||HelpCommand(playerid,cmdtext))return 1;
    if (CityCommand(playerid,cmdtext))return 1;
    if (FacCommand(playerid,cmdtext))return 1;
    if (EcoCommand(playerid,cmdtext)) return 1;
    if (ServicePlayerCommand(playerid,cmdtext)) return 1;
    if (PhoneFitCommand(playerid,cmdtext)) return 1;
    if (AnimCommand(playerid,cmdtext)) return 1;
    if (PhoneCommand(playerid,cmdtext)) return 1;
    if (DocumentCommand(playerid,cmdtext)) return 1;
    if (HouseRentalCommand(playerid,cmdtext)) return 1;
    if (HouseAdminCommand(playerid,cmdtext)) return 1;
    if (AdminFlyCommand(playerid,cmdtext)) return 1;
    if (MapEditCommand(playerid,cmdtext)) return 1;
    if (GarageCommand(playerid,cmdtext)) return 1;
    if (BankAtmAdmin(playerid,cmdtext)) return 1;
    if (AdminCommand(playerid,cmdtext)) return 1;
    if (!strcmp(cmdtext,"/evim",true)) return HouseOpen(playerid);
    if (!strcmp(cmdtext, "/envanter", true) || !strcmp(cmdtext, "/i", true))
    {
        if (gCefOpen[playerid] && gCefMode[playerid]!=1) return InvNotice(playerid,"Once acik menuyu kapatin.");
        if (gVehicleMode[playerid] || gVehTest[playerid]) return VehicleNotice(playerid,"Once arac islemini bitirin.");
        if (gMarketBiz[playerid]) return MarketNotice(playerid,"Once marketi kapatin.");
        if (gBankPhase[playerid] != BANK_CLOSED)
        {
            SendClientMessage(playerid, COLOR_ERROR, "Savana | Banka islemi devam ediyor.");
            return 1;
        }
        return InvOpen(playerid);
    }
    if (!strcmp(cmdtext, "/hud", true)) return HudToggle(playerid);
    if (!strcmp(cmdtext, "/cefyenile", true)) return SavanaCefRecover(playerid);
    if (!strcmp(cmdtext, "/cefkontrol", true))
    {
        SendClientMessage(playerid, COLOR_INFO, "Savana | CEF init=%d reason=%d ready=%d sent=%d created=%d page=%d fail=%d", gCefInitState[playerid], gCefInitReason[playerid], gCefReady[playerid], gCefRequested[playerid], gCefCreated[playerid], gCefPage[playerid], gCefFailure[playerid]);
        SendClientMessage(playerid,COLOR_INFO,"Savana | CEF plugin=%d generation=%d browser=%d hud=%d",_:CEF_PlayerHasPlugin(playerid),gGeneration[playerid],gCefBrowser[playerid],gHudBrowser[playerid]);
        return 1;
    }
    if (VehicleCommand(playerid,cmdtext)) return 1;
    if (BankCommand(playerid, cmdtext)) return 1;
    if (RPChatCommand(playerid, cmdtext)) return 1;
    if (!strcmp(cmdtext, "/sahnetest", true) && !CharacterReady(playerid))
    {
        if (gSceneStarted[playerid])
        {
            new missing = SceneReport(playerid);
            new msg[96];
            format(msg, sizeof msg, "Savana | Sahne tanisi: gorunurluk bekleyen NPC=%d. Konsol logunu kontrol edin.", missing);
            SendClientMessage(playerid, COLOR_INFO, msg);
        }
        return 1;
    }
    if (!strcmp(cmdtext, "/sahnekontrol", true) && !CharacterReady(playerid))
    {
        if (gCharPhase[playerid] == CHAR_MENU || gCharPhase[playerid] == CHAR_PREVIEW)
        {
            SceneReset(playerid);
            gSceneControl[playerid] = !gSceneControl[playerid];
            SendClientMessage(playerid, COLOR_INFO, gSceneControl[playerid] ? "Savana | Alternatif eski cati - kontrol." : "Savana | Varsayilan gece terasi.");
            if (gCharPhase[playerid] == CHAR_MENU) return CharMenu(playerid);
            return CharPreview(playerid);
        }
        return 1;
    }
    if (!strcmp(cmdtext, "/sahneyenile", true) && !CharacterReady(playerid))
    {
        if (gCharPhase[playerid] == CHAR_MENU || gCharPhase[playerid] == CHAR_PREVIEW)
        {
            SceneReset(playerid);
            if (gCharPhase[playerid] == CHAR_MENU) return CharMenu(playerid);
            return CharPreview(playerid);
        }
        return 1;
    }
    if (!strcmp(cmdtext, "/karakter", true) && !CharacterReady(playerid))
    {
        if (gCharPhase[playerid] == CHAR_MENU) CharMenu(playerid);
        else if (gCharPhase[playerid] == CHAR_PREVIEW) CharPreview(playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/durum", true))
    {
        SendClientMessage(playerid, COLOR_INFO, "Savana v0.30 | Oturum ve whitelist dogrulandi.");
        if (CharacterReady(playerid)) SendClientMessage(playerid, COLOR_INFO, gCharName[playerid]);
        return 1;
    }
    SendClientMessage(playerid, COLOR_INFO, "Bu komut v0.30'de kullanilamiyor.");
    return 1;
}

public OnPlayerClickTextDraw(playerid, Text:clickedid)
{
    if (clickedid == Text:INVALID_TEXT_DRAW)
    {
        return CharCursorCancelled(playerid);
    }
    return 0;
}
public OnPlayerClickPlayerTextDraw(playerid, PlayerText:playertextid)
{
    return CharClick(playerid, playertextid);
}

public OnPlayerStreamIn(playerid, forplayerid)
{
    if (IsPlayerNPC(playerid)) ShowPlayerNameTagForPlayer(forplayerid, playerid, false);
    return 1;
}

public OnPlayerStateChange(playerid, PLAYER_STATE:newstate, PLAYER_STATE:oldstate)
{
    if (IsPlayerNPC(playerid)) return 1;
    if(newstate!=PLAYER_STATE_ONFOOT&&(MedicalCarryActive(playerid)||gMedCarriedBy[playerid]))MedicalCarryDetach(playerid);
    if(oldstate==PLAYER_STATE_DRIVER&&newstate!=PLAYER_STATE_DRIVER)VehicleTimedCancel(playerid,newstate!=PLAYER_STATE_WASTED);
    if(newstate==PLAYER_STATE_WASTED)TransitionStop(playerid,false);
    if(newstate!=PLAYER_STATE_ONFOOT){WeaponHolster(playerid);AnimInterrupt(playerid,true);}
    if(newstate==PLAYER_STATE_DRIVER||newstate==PLAYER_STATE_PASSENGER)VehicleEntryInfo(playerid);
    if(ExamActive(playerid)&&ExamDriving(playerid)&&newstate!=PLAYER_STATE_DRIVER)ExamEnd(playerid,newstate!=PLAYER_STATE_WASTED,"Sinav iptal edildi: aractan indin.");
    if(!ExamBoard(playerid,newstate))return ServiceNotice(playerid,"Bu arac icin gecerli sinav basvurusu gerekli.");
    if(CharacterReady(playerid)&&newstate==PLAYER_STATE_DRIVER&&!CityCanDrive(playerid)){RemovePlayerFromVehicle(playerid);CityNotice(playerid,"Ehliyet askida.");return 1;}
    BetaVehicleState(playerid,newstate);
    LawState(playerid,newstate);
    EcoJobState(playerid,newstate,oldstate);
    VehiclePlayerState(playerid,newstate,oldstate);
    CallPoseUpdate(playerid);
    if (newstate != PLAYER_STATE_ONFOOT) AccessoryCancelEdit(playerid);
    if (newstate != PLAYER_STATE_ONFOOT && (gCefMode[playerid]==HOSPITAL_MENU_MODE || gCefMode[playerid]==LOCKPICK_MODE || gCefMode[playerid]==NEWS_MODE || gCefMode[playerid]==ANIM_MODE || gCefMode[playerid]==BINCO_MODE || gCefMode[playerid]==RADIAL_MODE || gCefMode[playerid]==6 || gCefMode[playerid]==7 || gCefMode[playerid]==9 || gCefMode[playerid]==SERVICE_MODE || gCefMode[playerid]==ECO_MODE || gCefMode[playerid]==FAC_MODE || gCefMode[playerid]==BETA_MODE || gCefMode[playerid]==CITY_MODE)) SavanaCefClose(playerid);
    if (newstate != PLAYER_STATE_ONFOOT && gMarketBiz[playerid]) MarketClose(playerid);
    if (newstate != PLAYER_STATE_ONFOOT) ItemAnimStop(playerid,false);
    if (newstate != PLAYER_STATE_ONFOOT && gInvState[playerid] != INV_CLOSED) InvClose(playerid);
    if (newstate != PLAYER_STATE_ONFOOT && (gBankPhase[playerid] == BANK_MENU)) BankClose(playerid);
    TaxiPassengerState(playerid,newstate);
    return 1;
}


public OnPlayerKeyStateChange(playerid, KEY:newkeys, KEY:oldkeys)
{
    if(gPhoneCameraKeysMode[playerid]&&(newkeys & KEY_YES)&&!(oldkeys & KEY_YES))return PhoneCameraKeyboard(playerid,false);
    if(MedicalCarryKeys(playerid,newkeys))return 1;
    if(gBincoPending[playerid])return 1;
    if(TransitionActive(playerid)||VehicleTimedBusy(playerid)||GarageEditing(playerid))return 1;
    if(gAdminFly[playerid])return 1;
    if (IsPlayerNPC(playerid) || LawRestricted(playerid) || ExamActive(playerid) || AccessoryEditing(playerid) || CallKeys(playerid,newkeys,oldkeys)) return 1;
    if(AnimKeys(playerid,newkeys,oldkeys))return 1;
    if ((newkeys & KEY_YES) && !(oldkeys & KEY_YES))
    {
        if(gCefOpen[playerid] || MedicalBlocked(playerid))return 1;
        if(DispatchKey(playerid))return 1;
        if(HospitalInteract(playerid))return 1;
        if(MedicalInteract(playerid))return 1;
        if(HospitalKey(playerid))return 1;
        if(TollInteract(playerid)||NewsInteract(playerid))return 1;
        if(JobActive(playerid))return EcoJobKey(playerid);
        if(BetaWorkshopNear(playerid))return BetaOpen(playerid,1);
        if (EcoInteract(playerid)) return 1;
        if (ServiceInteract(playerid)) return 1;
        if (BincoInteract(playerid)) return 1;
        if (!HouseOpen(playerid) && !VehicleInteract(playerid)) MarketInteract(playerid);
    }
    return 1;
}
public OnPlayerUpdate(playerid)
{
    if(GetPlayerState(playerid)==PLAYER_STATE_DRIVER)VehicleSafetyCheck(GetPlayerVehicleID(playerid));
    if(!IsPlayerNPC(playerid)){LockpickTick(playerid);PhoneCameraNativeKeys(playerid);if(AdminFlyUpdate(playerid))return 1;if(VehicleRepairZoneGuard(playerid))return 1;PhoneFitTick(playerid);AnimUpdate(playerid);MapEditTick(playerid);BankAtmEditTick(playerid);GarageTick(playerid);PropertyGpsUpdate(playerid);}
    if(!IsPlayerNPC(playerid))HospitalGuard(playerid);
    if (gPositionArmed[playerid]) PositionCapture(playerid);
    return 1;
}

public OnPlayerClickMap(playerid,Float:fX,Float:fY,Float:fZ)
{
    return PropertyGpsMapMark(playerid,fX,fY,fZ);
}

public OnPlayerEnterCheckpoint(playerid)
{
    if(JobActive(playerid))return EcoJobProgress(playerid);
    if(ExamActive(playerid))return ExamEnter(playerid);
    if(PropertyGpsEnter(playerid))return 1;
    return ExamEnter(playerid);
}

public OnVehicleDamageStatusUpdate(vehicleid,playerid)
{
    #pragma unused playerid
    VehicleSafetyCheck(vehicleid);return 1;
}
public OnVehicleSpawn(vehicleid)
{
    return VehicleSpawn(vehicleid);
}
public OnVehicleDeath(vehicleid,killerid)
{
    #pragma unused killerid
    if(BetaVehicleDeath(vehicleid)||EcoVehicleDeath(vehicleid))return 1;
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(ExamActive(i)&&ExamVehicle(i)==vehicleid)return ExamEnd(i,true,"Sinav araci hasar nedeniyle kullanilamaz durumda.");
    new examIndex=ExamFleetIndex(vehicleid);if(examIndex>=0)return ExamFleetReset(examIndex);
    for (new i, slotLimit = PlayerSlotLimit(); i < slotLimit; i++)
    {
        if (gVehTest[i]==vehicleid) return VehicleTestEnd(i,IsPlayerConnected(i) && GetPlayerState(i)!=PLAYER_STATE_WASTED);
    }
    return VehicleDeath(vehicleid);
}

public OnPlayerEditAttachedObject(playerid, EDIT_RESPONSE:response, index, modelid, boneid,
    Float:fOffsetX, Float:fOffsetY, Float:fOffsetZ, Float:fRotX, Float:fRotY, Float:fRotZ,
    Float:fScaleX, Float:fScaleY, Float:fScaleZ)
{
    if(index==PHONE_ANIM_SLOT||PhoneFitEditing(playerid))return PhoneFitEdited(playerid,response,index,modelid,boneid,fOffsetX,fOffsetY,fOffsetZ,fRotX,fRotY,fRotZ,fScaleX,fScaleY,fScaleZ);
    return AccessoryEdited(playerid,response,index,modelid,boneid,fOffsetX,fOffsetY,fOffsetZ,
        fRotX,fRotY,fRotZ,fScaleX,fScaleY,fScaleZ);
}


public OnPlayerSelectObject(playerid, SELECT_OBJECT:type, objectid, modelid, Float:fX, Float:fY, Float:fZ)
{
    #pragma unused fX,fY,fZ
    if(type==SELECT_OBJECT_GLOBAL_OBJECT)return 0;
    return HospitalDoorSelected(playerid,objectid,modelid);
}
public OnPlayerEditObject(playerid, playerobject, objectid, EDIT_RESPONSE:response,
    Float:fX, Float:fY, Float:fZ, Float:fRotX, Float:fRotY, Float:fRotZ)
{
    if(GarageEditing(playerid))return GarageEdited(playerid,playerobject,objectid,response,fX,fY,fZ,fRotX,fRotY,fRotZ);
    return BankAtmEdited(playerid,playerobject,objectid,response,fX,fY,fZ,fRotZ);
}

public RPChatAnimate(playerid)
{
    if(!gRPAnimStyle[playerid]||!AdminIdle(playerid)||TransitionActive(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerSpecialAction(playerid)!=SPECIAL_ACTION_NONE)return 0;
    new Float:x,Float:y,Float:z;GetPlayerVelocity(playerid,x,y,z);if(x*x+y*y+z*z>0.001)return 0;
    if(gRPAnimStyle[playerid]==1)ApplyAnimation(playerid,"PED","IDLE_CHAT",4.1,false,false,false,false,1800);
    else if(gRPAnimStyle[playerid]==2)ApplyAnimation(playerid,"GANGS","prtial_gngtlkA",4.1,false,false,false,false,1800);
    else ApplyAnimation(playerid,"GANGS","prtial_gngtlkB",4.1,false,false,false,false,1800);
    return 1;
}
