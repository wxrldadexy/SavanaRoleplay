// CEF-only inventory / ATM; no classic UI fallback.
#define SAVANA_CEF_FIRST_BROWSER (410)
#define SAVANA_CEF_BROWSER_STRIDE (900)
#define SAVANA_CEF_TIMEOUT_MS (30000)
#define RADIAL_MODE (22)
new bool:gCefReady[MAX_PLAYERS], bool:gCefOpen[MAX_PLAYERS], bool:gCefPage[MAX_PLAYERS], bool:gCefCreated[MAX_PLAYERS], bool:gCefRequested[MAX_PLAYERS];
// One reusable empty browser per player; no hidden app documents or input focus.
new gCefPool[MAX_PLAYERS], bool:gCefPoolReady[MAX_PLAYERS], gCefOpenTick[MAX_PLAYERS], bool:gCefReused[MAX_PLAYERS];
forward SavanaCefPoolReady(playerid,browserid,version);
forward SavanaCefCameraMove(playerid,browserid,direction);
new gCefLastReady[MAX_PLAYERS], gCefLastNearby[MAX_PLAYERS],gCefLastFailureTick[MAX_PLAYERS];
new gCefTimer[MAX_PLAYERS], gCefBrowser[MAX_PLAYERS], gCefFailure[MAX_PLAYERS], gCefMode[MAX_PLAYERS], gCefInitState[MAX_PLAYERS], gCefInitReason[MAX_PLAYERS];
forward SavanaCefTimeout(playerid, generation, browserid);
forward SavanaCefReadyEvent(playerid, browserid, version);
forward SavanaCefCloseEvent(playerid, browserid, version);
forward SavanaCefActionEvent(playerid, browserid, action, item, amount, target);
forward SavanaCefStorageEvent(playerid,browserid,kind,id,item,amount,direction);
forward SavanaCefDocumentEvent(playerid,browserid,target);
forward SavanaCefLicenseEvent(playerid,browserid,target,item);
forward SavanaCefServiceEvent(playerid,browserid,action,value,revision);
forward SavanaCefKeyEvent(playerid,browserid,id,target);
forward SavanaCefRefreshEvent(playerid, browserid, version);
forward SavanaCefNearbyEvent(playerid,browserid,version);
forward SavanaCefBankEvent(playerid, browserid, operation, amount);
forward SavanaCefRadialEvent(playerid,browserid,action,target,kind,part);
forward SavanaCefMdtEvent(playerid,browserid,action,id);

forward SavanaCefPhoneMedia(playerid,browserid,op,a,b,c,const value[]);
forward SavanaCefPhoneEvent(playerid,browserid,action,a,b,revision,const hex[]);
forward SavanaCefPhoneShopEvent(playerid,browserid,product,payment,revision);
forward SavanaCefMarketEvent(playerid,browserid,payment,water,food,bandage,revision);

forward SavanaCefVehicleOrbitEvent(playerid,browserid,heading,revision);
forward SavanaCefVehicleSelectEvent(playerid,browserid,cat,color,revision);
forward SavanaCefVehicleBuyEvent(playerid,browserid,payment,revision);
forward SavanaCefVehicleTestEvent(playerid,browserid,revision);
forward SavanaCefVehicleControlEvent(playerid,browserid,action,item,amount,revision);
forward SavanaCefAdminEvent(playerid,browserid,operation,target,generation,amount,item);
forward SavanaCefAdminHouseEvent(playerid,browserid,operation,id,value);
forward SavanaCefBincoAction(playerid,browserid,action,category,model,revision);
forward SavanaCefBincoOrbit(playerid,browserid,heading,revision);
forward SavanaCefHouseEvent(playerid,browserid,action,value);
forward SavanaCefNewsEvent(playerid,browserid,op,id,const hex[]);
forward bool:NewsValid(playerid);
forward NewsSnapshot(playerid,bool:admin=false);
forward HelpSnapshot(playerid);
stock SavanaCefMenuBusy(playerid,mode=0)
{
    return (gCefOpen[playerid] && (!mode || gCefMode[playerid]!=mode)) ? 1 : 0;
}
stock SavanaCefIsMode(playerid,mode)
{
    return gCefMode[playerid]==mode ? 1 : 0;
}
stock SavanaCefPoolDrop(playerid)
{
    if(gCefPool[playerid]&&IsPlayerConnected(playerid)&&CEF_PlayerHasPlugin(playerid))CEF_DestroyBrowser(playerid,gCefPool[playerid]);
    gCefPool[playerid]=0;gCefPoolReady[playerid]=false;return 1;
}
stock SavanaCefNextId(playerid)
{
    new first=SAVANA_CEF_FIRST_BROWSER+playerid*SAVANA_CEF_BROWSER_STRIDE;
    if(gCefBrowser[playerid]<first||gCefBrowser[playerid]>=first+SAVANA_CEF_BROWSER_STRIDE-1)gCefBrowser[playerid]=first;
    else gCefBrowser[playerid]++;
    return gCefBrowser[playerid];
}
stock SavanaCefPrewarm(playerid)
{
    if(!CharacterReady(playerid)||gCefOpen[playerid]||gCefPool[playerid]||!gCefReady[playerid]||!CEF_PlayerHasPlugin(playerid))return 1;
    gCefPool[playerid]=SavanaCefNextId(playerid);gCefPoolReady[playerid]=false;
    CEF_CreateBrowser(playerid,gCefPool[playerid],"http://cef/savana055/menu-idle.html",false,true);
    return 1;
}
public SavanaCefPoolReady(playerid,browserid,version)
{
    if(playerid<0||playerid>=MAX_PLAYERS||version!=1||!CharacterReady(playerid)||!gCefPool[playerid]||gCefPool[playerid]!=browserid)return 1;
    CEF_FocusBrowser(playerid,browserid,false);
    CEF_SetBrowserVisible(playerid,browserid,false);
    gCefPoolReady[playerid]=true;return 1;
}
stock SavanaCefInit()
{
    CEF_AddResource("savana055");
    CEF_RegisterEvent("savana:hospitalaction","SavanaCefHospitalEvent",Argument_Integer);
    CEF_RegisterEvent("savana:poolready","SavanaCefPoolReady",Argument_Integer);
    CEF_RegisterEvent("savana:cameramove","SavanaCefCameraMove",Argument_Integer);
    CEF_RegisterEvent("savana:animaction","SavanaCefAnimAction",Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:animsearch","SavanaCefAnimSearch",Argument_Integer,Argument_Integer,Argument_String);
    CEF_RegisterEvent("savana:adminbusiness","SavanaCefAdminBizEvent",Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer,Argument_String);
    CEF_RegisterEvent("savana:adminhouse","SavanaCefAdminHouseEvent",Argument_Integer,Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:bincoaction","SavanaCefBincoAction",Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:bincoorbit","SavanaCefBincoOrbit",Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:newsaction","SavanaCefNewsEvent",Argument_Integer,Argument_Integer,Argument_String);
    CEF_RegisterEvent("savana:houseaction","SavanaCefHouseEvent",Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:adminaction","SavanaCefAdminEvent",Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:hudready","SavanaHudReadyEvent",Argument_Integer);
    CEF_RegisterEvent("savana:ready","SavanaCefReadyEvent",Argument_Integer);
    CEF_RegisterEvent("savana:close","SavanaCefCloseEvent",Argument_Integer);
    CEF_RegisterEvent("savana:action","SavanaCefActionEvent",Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:storage","SavanaCefStorageEvent",Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:docshow","SavanaCefDocumentEvent",Argument_Integer);
    CEF_RegisterEvent("savana:licenseshow","SavanaCefLicenseEvent",Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:factionaction","SavanaCefFactionEvent",Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer,Argument_String);
    CEF_RegisterEvent("savana:mdtaction","SavanaCefMdtEvent",Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:factionadmin","SavanaCefFactionAdminOpen",Argument_Integer);
    CEF_RegisterEvent("savana:betaaction","SavanaCefBetaEvent",Argument_Integer,Argument_Integer,Argument_Integer,Argument_String);
    CEF_RegisterEvent("savana:betaadmin","SavanaCefBetaAdminOpen",Argument_Integer);
    CEF_RegisterEvent("savana:economyaction","SavanaCefEcoEvent",Argument_Integer,Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:bizrename","SavanaCefBizRename",Argument_Integer,Argument_String);
    CEF_RegisterEvent("savana:bizfocus","SavanaCefBizFocus",Argument_Integer);
    CEF_RegisterEvent("savana:editinput","SavanaCefEditInput",Argument_Integer);
    CEF_RegisterEvent("savana:gpsroute","SavanaGpsRouteEvent",Argument_Integer,Argument_String);
    CEF_RegisterEvent("savana:lockstep","SavanaCefLockStep",Argument_Integer,Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:serviceaction","SavanaCefServiceEvent",Argument_Integer,Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:keygive","SavanaCefKeyEvent",Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:refresh","SavanaCefRefreshEvent",Argument_Integer);
    CEF_RegisterEvent("savana:nearby","SavanaCefNearbyEvent",Argument_Integer);
    CEF_RegisterEvent("savana:media","SavanaCefPhoneMedia",Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer,Argument_String);
    CEF_RegisterEvent("savana:phoneaction","SavanaCefPhoneEvent",Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer,Argument_String);
    CEF_RegisterEvent("savana:phonebuy","SavanaCefPhoneShopEvent",Argument_Integer,Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:marketbuy","SavanaCefMarketEvent",Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:vehorbit","SavanaCefVehicleOrbitEvent",Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:vehselect","SavanaCefVehicleSelectEvent",Argument_Integer,Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:vehbuy","SavanaCefVehicleBuyEvent",Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:vehtest","SavanaCefVehicleTestEvent",Argument_Integer);
    CEF_RegisterEvent("savana:vehcontrol","SavanaCefVehicleControlEvent",Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:bank","SavanaCefBankEvent",Argument_Integer,Argument_Integer);
    CEF_RegisterEvent("savana:radialaction","SavanaCefRadialEvent",Argument_Integer,Argument_Integer,Argument_Integer,Argument_Integer);
}
new gCefEditField[MAX_PLAYERS],gCefEditBrowser[MAX_PLAYERS];
forward SavanaCefEditInput(playerid,browserid,field);
forward SavanaCefLockStep(playerid,browserid,token,step,result);
stock SavanaCefClose(playerid)
{
    gCefEditField[playerid]=0;
    if (gCefTimer[playerid]) KillTimer(gCefTimer[playerid]);
    gCefTimer[playerid] = 0;
    gCefLastReady[playerid] = 0;
    gCefLastNearby[playerid] = 0;
    new bool:wasRequested = gCefRequested[playerid], bool:wasOpen = gCefOpen[playerid], bool:wasPhone = gCefMode[playerid]==9;
    new bool:canReuse=gCefPage[playerid]&&gCefCreated[playerid]&&!gCefFailure[playerid]&&CharacterReady(playerid);
    gCefRequested[playerid] = false;
    gCefOpen[playerid] = false;
    gCefPage[playerid] = false;
    gCefCreated[playerid] = false;
    if(gCefMode[playerid]==4)gVehicleMode[playerid]=0;
    if(gCefMode[playerid]==BUYBACK_MODE)gVehicleMode[playerid]=0;
    if(gCefMode[playerid]==8)DocumentRelease(playerid);
    if(gCefMode[playerid]==9)PhoneRelease(playerid);
    if(gCefMode[playerid]==BINCO_MODE)BincoRelease(playerid);
    if(gCefMode[playerid]==ANIM_MODE)AnimRelease(playerid);
    if(gCefMode[playerid]==SERVICE_MODE)ServiceRelease(playerid);
    if(gCefMode[playerid]==ECO_MODE)EcoRelease(playerid);
    if(gCefMode[playerid]==LOCKPICK_MODE)LockpickRelease(playerid);
    if(gCefMode[playerid]==BETA_MODE)BetaRelease(playerid);
    gCefMode[playerid] = 0;
    if (wasRequested && IsPlayerConnected(playerid) && CEF_PlayerHasPlugin(playerid))
    {
        CEF_SetEscapeMenuMode(playerid, CEF_ESCAPE_MENU_GTA);
        CEF_FocusBrowser(playerid,gCefBrowser[playerid],false);
        if(canReuse)
        {
            SavanaCefPoolDrop(playerid);
            gCefPool[playerid]=gCefBrowser[playerid];gCefPoolReady[playerid]=false;
            CEF_SetBrowserVisible(playerid,gCefPool[playerid],false);
            CEF_LoadUrl(playerid,gCefPool[playerid],"http://cef/savana055/menu-idle.html");
        }
        else CEF_DestroyBrowser(playerid,gCefBrowser[playerid]);
    }
    if(wasOpen&&!wasRequested&&gCefReused[playerid]&&IsPlayerConnected(playerid)&&CEF_PlayerHasPlugin(playerid))CEF_DestroyBrowser(playerid,gCefBrowser[playerid]);
    gCefReused[playerid]=false;
    if (wasOpen) HudModalState(playerid,false);
    if(wasPhone && CallMode(playerid)){CallPoseUpdate(playerid);CallEmit(playerid);}
    return 1;
}
stock SavanaCefBankClose(playerid)
{
    if (gCefMode[playerid] == 2) SavanaCefClose(playerid);
    return 1;
}
stock SavanaCefReset(playerid)
{
    SavanaCefClose(playerid);
    SavanaCefPoolDrop(playerid);
    gCefReady[playerid] = false;
    gCefInitState[playerid] = 0;
    gCefInitReason[playerid] = -1;
    gCefFailure[playerid] = 0;
    gCefLastFailureTick[playerid]=0;
}
stock SavanaCefBeginSession(playerid)
{
    // On some client builds the CEF callback can precede Pawn connect setup.
    // Keep only a genuinely negotiated plugin state; never infer resource readiness.
    new init=gCefInitState[playerid],reason=gCefInitReason[playerid],bool:ready=gCefReady[playerid];
    new bool:negotiated=CEF_PlayerHasPlugin(playerid);
    SavanaCefReset(playerid);
    if(negotiated&&init==1){gCefInitState[playerid]=init;gCefInitReason[playerid]=reason;gCefReady[playerid]=ready;}
    return 1;
}
stock SavanaCefNotice(playerid,const message[])
{
    new custom[180];SavanaText(message,message,custom,sizeof custom);
    if (gCefOpen[playerid] && gCefPage[playerid]) CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:notice",CEF_STR(custom));
    return 1;
}
stock SavanaCefNearList(playerid,data[],size)
{
    format(data,size,"[");
    new count,entry[96],name[25];
    for (new i, slotLimit = PlayerSlotLimit(); i < slotLimit && count<12;i++)
    {
        if(!InvNearPlayer(playerid,i))continue;
        CharDisplayName(gCharName[i],name,sizeof name);
        for(new j;name[j];j++)
            if(!((name[j]>='A'&&name[j]<='Z')||(name[j]>='a'&&name[j]<='z')||name[j]==' '||name[j]=='_'))name[j]='?';
        format(entry,sizeof entry,"%s{\"id\":%d,\"name\":\"%s\"}",count?",":"",i,name);
        strcat(data,entry,size);count++;
    }
    strcat(data,"]",size);
    return 1;
}
stock SavanaCefSnapshot(playerid)
{
    if (!gCefOpen[playerid] || !gCefPage[playerid] || gCefMode[playerid] != 1) return 1;
    new data[5200], entry[256], nearby[768],model,serial;
    if(gInvQuantity[playerid][_:INV_WEAPON])WeaponInfo(playerid,model,serial);
    format(data,sizeof data,"{\"id\":%d,\"q\":[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d],\"weaponModel\":%d,\"serial\":%d,\"equipped\":%d,\"weight\":%d,\"cash\":%d,\"near\":",gCharId[playerid],
        gInvQuantity[playerid][0],gInvQuantity[playerid][1],gInvQuantity[playerid][2],gInvQuantity[playerid][3],gInvQuantity[playerid][4],gInvQuantity[playerid][5],gInvQuantity[playerid][6],gInvQuantity[playerid][7],gInvQuantity[playerid][8],gInvQuantity[playerid][9],gInvQuantity[playerid][10],gInvQuantity[playerid][11],model,serial,WeaponEquipped(playerid),InvWeight(playerid),gBankCash[playerid]);
    SavanaCefNearList(playerid,nearby,sizeof nearby);
    strcat(data,nearby,sizeof data);
    new kind,id,qty[INV_ITEMS],stashSerial,stashModel,stashAmmo;
    for(new i;i<INV_ITEMS;i++)qty[i]=0;
    if(InvStorageRead(playerid,kind,id,qty)<0){InvNotice(playerid,"Depo okunamadi. Envanteri yeniden ac.");return InvClose(playerid);}
    gInvStorageKind[playerid]=kind;gInvStorageId[playerid]=id;
    format(entry,sizeof entry,",\"storage\":{\"kind\":%d,\"id\":%d,",kind,id);strcat(data,entry,sizeof data);
    if(kind==3)
    {
        format(entry,sizeof entry,"\"q\":[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]}",qty[0],qty[1],qty[2],qty[3],qty[4],qty[5],qty[6],qty[7],qty[8],qty[9],qty[10],qty[11]);strcat(data,entry,sizeof data);
    }
    else
    {
    if(!ArmoryStorageRead(kind,id,stashSerial,stashModel,stashAmmo)){InvNotice(playerid,"Ekipman deposu okunamadi.");return InvClose(playerid);}
    format(entry,sizeof entry,"\"q\":[%d,%d,%d,0,0,0,0,%d,%d],\"serial\":%d,\"model\":%d}",qty[0],qty[1],qty[2],stashSerial?1:0,stashAmmo,stashSerial,stashModel);strcat(data,entry,sizeof data);
    }
    format(entry,sizeof entry,",\"badge\":%d",DocumentBadge(playerid));strcat(data,entry,sizeof data);
    HouseInventoryKeys(playerid,data,sizeof data);strcat(data,"}",sizeof data);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:inventory",CEF_STR(data));
    return 1;
}
stock SavanaCefBankSnapshot(playerid)
{
    if (!gCefOpen[playerid] || !gCefPage[playerid] || gCefMode[playerid] != 2) return 1;
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:wallet",CEF_INT(gBankCash[playerid]),CEF_INT(gBankBalance[playerid]));
    return 1;
}
stock SavanaCefSendCurrent(playerid)
{
    if (!gCefOpen[playerid] || !gCefPage[playerid]) return 1;
    switch (gCefMode[playerid])
    {
        case 1: return SavanaCefSnapshot(playerid);
        case 2: return SavanaCefBankSnapshot(playerid);
        case 3: return MarketSnapshot(playerid);
        case 4,5,BUYBACK_MODE: return VehicleSnapshot(playerid);
        case 6: return AdminPanelSnapshot(playerid);
        case 7: return HouseSnapshot(playerid);
        case 8: return DocumentSnapshot(playerid);
        case 9: return PhoneSnapshot(playerid);
        case MDT_MODE: return MdtSnapshot(playerid);
        case BINCO_MODE: return BincoSnapshot(playerid);
        case ANIM_MODE: return AnimSnapshot(playerid);
        case SERVICE_MODE: return ServiceSnapshot(playerid);
        case ECO_MODE: return EcoSnapshot(playerid);
        case FAC_MODE: return FacSnapshot(playerid);
        case BETA_MODE: return BetaSnapshot(playerid);
        case CITY_MODE: return CitySnapshot(playerid);
        case NEWS_MODE: return NewsSnapshot(playerid);
        case HELP_MODE: return HelpSnapshot(playerid);
        case LOCKPICK_MODE: return LockpickSnapshot(playerid);
        case HOSPITAL_MENU_MODE: return HospitalMenuSnapshot(playerid);
    }
    return 1;
}
stock SavanaCefOpenMode(playerid,mode)
{
    if (gCefOpen[playerid] && gCefMode[playerid] == mode)
    {
        SavanaCefSendCurrent(playerid);
        return 1;
    }
    if(mode!=ANIM_MODE)AnimInterrupt(playerid,true);
    if(mode!=1)WeaponHolster(playerid);
    SavanaCefClose(playerid);
    gCefOpen[playerid] = true;
    gCefMode[playerid] = mode;
    HudModalState(playerid,true);
    if(gCefInitState[playerid]==-1)return SavanaCefFail(playerid,1);
    gCefFailure[playerid] = 0;
    gCefOpenTick[playerid]=GetTickCount();gCefReused[playerid]=false;
    if(gCefPool[playerid]&&gCefPoolReady[playerid]&&mode!=9&&mode!=7&&mode!=5&&mode!=ECO_MODE&&mode!=LOCKPICK_MODE)
    {
        gCefBrowser[playerid]=gCefPool[playerid];gCefPool[playerid]=0;gCefPoolReady[playerid]=false;gCefReused[playerid]=true;
    }
    else {SavanaCefPoolDrop(playerid);SavanaCefNextId(playerid);}
    printf("[SAVANA][CEF] player=%d mode=%d browser=%d",playerid,mode,gCefBrowser[playerid]);
    gCefTimer[playerid] = SetTimerEx("SavanaCefTimeout",SAVANA_CEF_TIMEOUT_MS,false,"iii",playerid,gGeneration[playerid],gCefBrowser[playerid]);
    if (!gCefTimer[playerid]) return SavanaCefFail(playerid,3);
    return SavanaCefTryCreate(playerid);
}
stock bool:SavanaCefValid(playerid,browserid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !gCefOpen[playerid] || browserid != gCefBrowser[playerid] || !CharacterReady(playerid)) return false;
    if(MedicalBlocked(playerid)&&gCefMode[playerid]!=6)return false;
    if(gCefMode[playerid]==HOSPITAL_MENU_MODE)return HospitalMenuValid(playerid);
    if(gCefMode[playerid]==RADIAL_MODE)return CharacterReady(playerid)&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT&&!MedicalBlocked(playerid)&&!LawRestricted(playerid)&&FacValid(playerid);
    if(gCefMode[playerid]==LOCKPICK_MODE)return LockpickValid(playerid);
    if (gCefMode[playerid] == SERVICE_MODE) return ServiceValid(playerid);
    if (gCefMode[playerid] == ECO_MODE) return EcoValid(playerid);
    if (gCefMode[playerid] == FAC_MODE) return FacValid(playerid);
    if (gCefMode[playerid] == MDT_MODE) return FacValid(playerid)&&BetaMedicalMember(playerid);
    if (gCefMode[playerid] == BETA_MODE) return BetaValid(playerid);
    if(gCefMode[playerid]==NEWS_MODE)return NewsValid(playerid);
    if(gCefMode[playerid]==HELP_MODE)return CharacterReady(playerid);
    if (gCefMode[playerid] == CITY_MODE) return CityValid(playerid);
    if (gCefMode[playerid] == BINCO_MODE) return BincoValid(playerid);
    if (gCefMode[playerid] == ANIM_MODE) return AnimValid(playerid);
    if (gCefMode[playerid] == 9) return PhoneValid(playerid)!=0;
    if (gCefMode[playerid] == 8) return DocumentValid(playerid)!=0;
    if (gCefMode[playerid] == 7) return HouseModalValid(playerid)!=0;
    if (gCefMode[playerid] == 6) return AdminLevel(playerid)>0 && GetPlayerState(playerid)==PLAYER_STATE_ONFOOT;
    if (gCefMode[playerid] == 1) return gInvState[playerid] == INV_OPEN && InvCanOpenPersonal(playerid);
    if (gCefMode[playerid] == 3) return MarketValid(playerid);
    if (gCefMode[playerid] == 4 || gCefMode[playerid] == 5 || gCefMode[playerid]==BUYBACK_MODE) return VehicleModalValid(playerid,gCefMode[playerid]);
    return gCefMode[playerid] == 2 && gBankPhase[playerid] == BANK_MENU && BankNear(playerid);
}
stock SavanaCefTryCreate(playerid)
{
    if (!gCefOpen[playerid] || gCefRequested[playerid]) return 1;
    if (gCefInitState[playerid] == -1) return SavanaCefFail(playerid,1);
    if (!gCefReady[playerid] || !CEF_PlayerHasPlugin(playerid)) return 1;
    if (!SavanaCefValid(playerid,gCefBrowser[playerid])) return SavanaCefEnd(playerid);
    gCefRequested[playerid] = true;
    printf("[SAVANA][CEF] player=%d request browser=%d",playerid,gCefBrowser[playerid]);
    new url[96];
    if(gCefMode[playerid]==HOSPITAL_MENU_MODE)format(url,sizeof url,"%s","http://cef/savana055/hospital.html");
    else if(gCefMode[playerid]==MDT_MODE)format(url,sizeof url,"%s","http://cef/savana055/mdt.html");
    else if(gCefMode[playerid]==RADIAL_MODE)format(url,sizeof url,"%s","http://cef/savana055/radial.html");
    else if(gCefMode[playerid]==LOCKPICK_MODE)format(url,sizeof url,"%s","http://cef/savana055/lockpick.html");
    else if(gCefMode[playerid]==HELP_MODE)format(url,sizeof url,"%s","http://cef/savana055/help.html");
    else if(gCefMode[playerid]==NEWS_MODE)format(url,sizeof url,"%s","http://cef/savana055/news.html");
    else if (gCefMode[playerid] == CITY_MODE) format(url,sizeof url,"%s","http://cef/savana055/city.html");
    else if (gCefMode[playerid] == BETA_MODE) format(url,sizeof url,"%s","http://cef/savana055/beta.html");
    else if (gCefMode[playerid] == FAC_MODE) format(url,sizeof url,"%s","http://cef/savana055/faction.html");
    else if (gCefMode[playerid] == ECO_MODE) format(url,sizeof url,"%s","http://cef/savana055/economy.html");
    else if (gCefMode[playerid] == SERVICE_MODE) format(url,sizeof url,"%s","http://cef/savana055/service.html");
    else if (gCefMode[playerid] == ANIM_MODE) format(url,sizeof url,"%s","http://cef/savana055/anim.html");
    else if (gCefMode[playerid] == BINCO_MODE) format(url,sizeof url,"%s","http://cef/savana055/binco.html");
    else if (gCefMode[playerid] == 9) format(url,sizeof url,"%s","http://cef/savana055/phone.html");
    else if (gCefMode[playerid] == 8) format(url,sizeof url,"%s","http://cef/savana055/document.html");
    else if (gCefMode[playerid] == 7) format(url,sizeof url,"%s","http://cef/savana055/house.html");
    else if (gCefMode[playerid] == 6) format(url,sizeof url,"%s","http://cef/savana055/admin.html");
    else if (gCefMode[playerid]==BUYBACK_MODE)format(url,sizeof url,"%s","http://cef/savana055/buyback.html");
    else if (gCefMode[playerid] == 4 || gCefMode[playerid] == 5) format(url,sizeof url,"%s",gCefMode[playerid]==4 ? "http://cef/savana055/gallery.html" : "http://cef/savana055/vehicle.html");
    else if (gCefMode[playerid] == 3) format(url,sizeof url,"%s","http://cef/savana055/market.html");
    else format(url,sizeof url,"%s",gCefMode[playerid] == 1 ? "http://cef/savana055/index.html" : "http://cef/savana055/bank.html");
    if(gCefReused[playerid])
    {
        gCefCreated[playerid]=true;
        CEF_LoadUrl(playerid,gCefBrowser[playerid],url);
    }
    else CEF_CreateBrowser(playerid,gCefBrowser[playerid],url,true,true);
    return 1;
}
stock SavanaCefRecover(playerid)
{
    // v1.4.2 has no native to start a client network handshake. Only recover
    // local UI state when the component confirms both handshake and resources.
    if(!CEF_PlayerHasPlugin(playerid)||!gCefReady[playerid])
    {
        printf("[SAVANA][CEF] recovery player=%d generation=%d init=%d reason=%d plugin=%d ready=%d",playerid,gGeneration[playerid],gCefInitState[playerid],gCefInitReason[playerid],_:CEF_PlayerHasPlugin(playerid),_:gCefReady[playerid]);
        if(gCefInitState[playerid]==-1)
            return SendClientMessage(playerid,COLOR_ERROR,"Savana | CEF baglantisi yok. GTA'yi tamamen kapatip tekrar baglanin.");
        return SendClientMessage(playerid,COLOR_INFO,"Savana | CEF kaynaklari bekleniyor. Hazir olunca tekrar deneyin.");
    }
    if(gBankPhase[playerid]==BANK_WRITING)return SendClientMessage(playerid,COLOR_INFO,"Savana | Once islemin tamamlanmasini bekleyin.");
    if(gCefOpen[playerid])SavanaCefEnd(playerid);
    SavanaCefPoolDrop(playerid);
    HudReset(playerid);
    gCefFailure[playerid]=0;
    gCefLastFailureTick[playerid]=0;
    CEF_SetEscapeMenuMode(playerid,CEF_ESCAPE_MENU_GTA);
    CEF_ToggleSpawnScreen(playerid,false);
    HudTick(playerid);
    return SendClientMessage(playerid,COLOR_INFO,"Savana | CEF arayuzleri yenilendi. Menunu tekrar ac.");
}
stock SavanaCefShow(playerid) { return SavanaCefOpenMode(playerid,1); }
stock SavanaCefBankShow(playerid) { return SavanaCefOpenMode(playerid,2); }
stock SavanaCefRadialOpen(playerid)
{
    if(!CharacterReady(playerid)||gCefOpen[playerid]||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||MedicalBlocked(playerid)||LawRestricted(playerid)||!AdminIdle(playerid)||!FacValid(playerid))
        return SendClientMessage(playerid,COLOR_INFO,"Savana | Radial menuyu acmak icin yaya ve uygun durumda olmalisin.");
    return SavanaCefOpenMode(playerid,RADIAL_MODE);
}
public SavanaCefRadialEvent(playerid,browserid,action,target,kind,part)
{
    if(!SavanaCefValid(playerid,browserid)||gCefMode[playerid]!=RADIAL_MODE||!gCefPage[playerid])return 1;
    if(action==2)
    {
        SavanaCefClose(playerid);
        return AnimCommand(playerid,"/anim");
    }
    if(action==3)
    {
        if(target<0||target>=MAX_PLAYERS||kind<1||kind>6)return SavanaCefNotice(playerid,"Gecersiz hasta veya tedavi secimi.");
        SavanaCefClose(playerid);
        return EmsTreatmentOffer(playerid,target,kind);
    }
    if(action==4)
    {
        if(target<0||target>=MAX_PLAYERS||kind<1||kind>6||part<0||part>7)return SavanaCefNotice(playerid,"Gecersiz hasta, mudahale veya bolge secimi.");
        SavanaCefClose(playerid);
        return EmsAid(playerid,target,kind,part);
    }
    return 1;
}
stock SavanaCefEnd(playerid)
{
    if(gCefMode[playerid]==HOSPITAL_MENU_MODE||gCefMode[playerid]==LOCKPICK_MODE||gCefMode[playerid]==HELP_MODE||gCefMode[playerid]==NEWS_MODE||gCefMode[playerid]==CITY_MODE||gCefMode[playerid]==BETA_MODE||gCefMode[playerid]==FAC_MODE||gCefMode[playerid]==MDT_MODE||gCefMode[playerid]==ECO_MODE||gCefMode[playerid]==SERVICE_MODE||gCefMode[playerid]==ANIM_MODE||gCefMode[playerid]==BINCO_MODE||gCefMode[playerid]==RADIAL_MODE)return SavanaCefClose(playerid);
    if (gCefMode[playerid] == 6 || gCefMode[playerid] == 7 || gCefMode[playerid] == 8 || gCefMode[playerid] == 9) return SavanaCefClose(playerid);
    if (gCefMode[playerid] == 4 || gCefMode[playerid] == 5 || gCefMode[playerid]==BUYBACK_MODE) return VehicleClose(playerid);
    if (gCefMode[playerid] == 3) return MarketClose(playerid);
    if (gCefMode[playerid] == 2) return BankClose(playerid);
    return InvClose(playerid);
}
stock SavanaCefFail(playerid,failure)
{
    gCefFailure[playerid] = failure;
    new now=GetTickCount();
    if(!gCefLastFailureTick[playerid]||now-gCefLastFailureTick[playerid]>=5000)
    {
        gCefLastFailureTick[playerid]=now;
        printf("[SAVANA][CEF] player=%d generation=%d fail=%d init=%d reason=%d plugin=%d",playerid,gGeneration[playerid],failure,gCefInitState[playerid],gCefInitReason[playerid],_:CEF_PlayerHasPlugin(playerid));
        if(failure==1&&gCefInitState[playerid]==-1)SendClientMessage(playerid,COLOR_ERROR,"Savana | CEF baglantisi kurulamadi. GTA'yi tamamen kapatip tekrar girin.");
        else SendClientMessage(playerid,COLOR_ERROR,"Savana | CEF yuklenemedi (kod %d). /cefyenile ile kontrol edin.",failure);
    }
    return SavanaCefEnd(playerid);
}
public SavanaCefTimeout(playerid,generation,browserid)
{
    if (!SessionMatches(playerid,generation,AUTH_READY) || !gCefOpen[playerid] || gCefBrowser[playerid] != browserid) return 1;
    gCefTimer[playerid] = 0;
    if (!gCefPage[playerid]) return SavanaCefFail(playerid,!gCefRequested[playerid] ? 1 : (gCefCreated[playerid] ? 4 : 3));
    return 1;
}
public OnCefInitialize(playerid,bool:success,E_CEF_INIT_REASON:reason,const message[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    if(IsPlayerNPC(playerid))return 1;
    gCefInitState[playerid] = success ? 1 : -1;
    gCefInitReason[playerid] = _:reason;
    printf("[SAVANA][CEF] player=%d generation=%d initialize=%d reason=%d message=%s",playerid,gGeneration[playerid],gCefInitState[playerid],_:reason,message);
    if (!success)
    {
        gCefReady[playerid] = false;
        SavanaCefPoolDrop(playerid);
        HudStop(playerid);
        if (gCefOpen[playerid]) return SavanaCefFail(playerid,1);
    }
    return 1;
}
public OnCefReady(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    if(IsPlayerNPC(playerid))return 1;
    if(!CEF_PlayerHasPlugin(playerid))return 1;
    new bool:wasReady=gCefReady[playerid];
    gCefReady[playerid] = true;
    gCefInitState[playerid] = 1;
    gCefInitReason[playerid] = _:CEF_INIT_OK;
    gCefLastFailureTick[playerid]=0;
    if(!wasReady){HudReset(playerid);printf("[SAVANA][CEF] player=%d generation=%d resources ready",playerid,gGeneration[playerid]);}
    CEF_ToggleSpawnScreen(playerid,false);
    SavanaCefTryCreate(playerid);
    return HudTick(playerid);
}
public OnCefBrowserCreated(playerid,browserid,bool:success,E_CEF_CREATE_STATUS:code,const reason[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    if (HudBrowserCreated(playerid,browserid,success)) return 1;
    if(gCefPool[playerid]&&gCefPool[playerid]==browserid){if(!success)SavanaCefPoolDrop(playerid);else CEF_SetBrowserVisible(playerid,browserid,false);return 1;}
    if (!gCefOpen[playerid] || !gCefRequested[playerid] || gCefBrowser[playerid] != browserid) return 1;
    printf("[SAVANA][CEF] player=%d browser=%d created=%d status=%d reason=%s",playerid,browserid,success,_:code,reason);
    if (!success) return SavanaCefFail(playerid,2);
    gCefCreated[playerid] = true;
    return 1;
}
public SavanaCefReadyEvent(playerid,browserid,version)
{
    if (!SavanaCefValid(playerid,browserid) || !gCefRequested[playerid] || version != 1) return 1;
    // A page may retry readiness if the initial snapshot is delayed. Coalesce
    // bursts per player without blocking the next legitimate retry.
    new now=GetTickCount();
    if (gCefPage[playerid] && now-gCefLastReady[playerid]<750) return 1;
    gCefLastReady[playerid]=now;
    new bool:firstPage=!gCefPage[playerid];
    if (firstPage)
    {
        CEF_SetEscapeMenuMode(playerid, CEF_ESCAPE_MENU_CUSTOM);
        CEF_SetBrowserVisible(playerid,browserid,true);
        CEF_FocusBrowser(playerid,browserid,true);
        printf("[SAVANA][CEF] player=%d page ready browser=%d mode=%d ms=%d reused=%d",playerid,browserid,gCefMode[playerid],now-gCefOpenTick[playerid],_:gCefReused[playerid]);
    }
    gCefPage[playerid] = true;
    gCefReady[playerid] = true;
    gCefCreated[playerid] = true;
    if (gCefTimer[playerid]) KillTimer(gCefTimer[playerid]);
    gCefTimer[playerid] = 0;
    new start=GetTickCount(),result=SavanaCefSendCurrent(playerid);
    if(firstPage)printf("[SAVANA][CEF] player=%d initial snapshot ms=%d",playerid,GetTickCount()-start);
    return result;
}
public SavanaCefCloseEvent(playerid,browserid,version)
{
    if (version != 1 || playerid < 0 || playerid >= MAX_PLAYERS || !gCefOpen[playerid] || gCefBrowser[playerid] != browserid) return 1;
    if (gBankPhase[playerid] != BANK_WRITING) SavanaCefEnd(playerid);
    return 1;
}
public SavanaCefActionEvent(playerid,browserid,action,item,amount,target)
{
    if (!SavanaCefValid(playerid,browserid) || !gCefPage[playerid] || gCefMode[playerid] != 1) return 1;
    return InvAction(playerid,action,item,amount,target);
}
public SavanaCefDocumentEvent(playerid,browserid,target)
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=1)return 1;
    return DocumentShow(playerid,target);
}
public SavanaCefLicenseEvent(playerid,browserid,target,item)
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=1|| (item!=6&&item!=7&&item!=10&&item!=11))return 1;
    return DocumentShow(playerid,target,item);
}
public SavanaCefKeyEvent(playerid,browserid,id,target)
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=1)return 1;
    return VehicleKeyTransfer(playerid,id,target);
}
public SavanaCefStorageEvent(playerid,browserid,kind,id,item,amount,direction)
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=1)return 1;
    return InvStorageTransfer(playerid,kind,id,item,amount,direction);
}
public SavanaCefRefreshEvent(playerid,browserid,version)
{
    if (version != 1 || !SavanaCefValid(playerid,browserid) || !gCefPage[playerid]) return 1;
    if(gCefMode[playerid]==CITY_MODE)return CityRefresh(playerid);
    if(gCefMode[playerid]!=1)return 1;
    if (!InvReadRows(playerid,false)) return InvClose(playerid);
    return SavanaCefSnapshot(playerid);
}
public SavanaCefNearbyEvent(playerid,browserid,version)
{
    if(version!=1||!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=1)return 1;
    new now=GetTickCount();
    if(gCefLastNearby[playerid] && now-gCefLastNearby[playerid]<1500)return 1;
    gCefLastNearby[playerid]=now;
    new data[768];SavanaCefNearList(playerid,data,sizeof data);
    CEF_EmitEvent(playerid,browserid,"savana:nearby",CEF_STR(data));
    return 1;
}
public SavanaCefBankEvent(playerid,browserid,operation,amount)
{
    if (!SavanaCefValid(playerid,browserid) || !gCefPage[playerid] || gCefMode[playerid] != 2) return 1;
    if ((operation != 1 && operation != 2) || amount < 1 || amount > BANK_MAX)
    {
        SavanaCefBankSnapshot(playerid);
        return SavanaCefNotice(playerid,"Gecersiz tutar.");
    }
    gBankDeposit[playerid] = operation == 1;
    return BankWrite(playerid,amount);
}


stock SavanaCefMarketShow(playerid) { return SavanaCefOpenMode(playerid,3); }
stock SavanaCefMarketClose(playerid)
{
    if (gCefMode[playerid] == 3) SavanaCefClose(playerid);
    return 1;
}
stock SavanaCefMarketSend(playerid,const data[])
{
    if (gCefOpen[playerid] && gCefPage[playerid] && gCefMode[playerid] == 3)
        CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:market",CEF_STR(data));
    return 1;
}
public SavanaCefMarketEvent(playerid,browserid,payment,water,food,bandage,revision)
{
    if (!SavanaCefValid(playerid,browserid) || gCefMode[playerid] != 3 || !gCefPage[playerid]) return 1;
    return MarketBuy(playerid,payment,water,food,bandage,revision);
}

stock SavanaCefVehicleShow(playerid,mode) { return SavanaCefOpenMode(playerid,mode); }
stock SavanaCefVehicleClose(playerid)
{
    if (gCefMode[playerid]==4 || gCefMode[playerid]==5 || gCefMode[playerid]==BUYBACK_MODE) SavanaCefClose(playerid);
    return 1;
}
stock SavanaCefVehicleSend(playerid,const data[])
{
    if (gCefOpen[playerid] && gCefPage[playerid] && (gCefMode[playerid]==4 || gCefMode[playerid]==5 || gCefMode[playerid]==BUYBACK_MODE))
        CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:vehicle",CEF_STR(data));
    return 1;
}
public SavanaCefVehicleOrbitEvent(playerid,browserid,heading,revision)
{
    if (!SavanaCefValid(playerid,browserid) || !gCefPage[playerid] || gCefMode[playerid]!=4) return 1;
    return VehicleOrbit(playerid,heading,revision);
}
public SavanaCefVehicleSelectEvent(playerid,browserid,cat,color,revision)
{
    if (!SavanaCefValid(playerid,browserid) || !gCefPage[playerid] || gCefMode[playerid]!=4) return 1;
    return VehicleSelect(playerid,cat,color,revision);
}
public SavanaCefVehicleBuyEvent(playerid,browserid,payment,revision)
{
    if (!SavanaCefValid(playerid,browserid) || !gCefPage[playerid] || gCefMode[playerid]!=4) return 1;
    return VehicleBuy(playerid,payment,revision);
}
public SavanaCefVehicleTestEvent(playerid,browserid,revision)
{
    if (!SavanaCefValid(playerid,browserid) || !gCefPage[playerid] || gCefMode[playerid]!=4) return 1;
    return VehicleTestStart(playerid,revision);
}
public SavanaCefVehicleControlEvent(playerid,browserid,action,item,amount,revision)
{
    if (!SavanaCefValid(playerid,browserid) || !gCefPage[playerid]) return 1;
    if(gCefMode[playerid]==BUYBACK_MODE)
    {
        if(action!=17||revision!=gVehRevision[playerid])return VehicleSnapshot(playerid);
        gVehRevision[playerid]++;
        return VehicleSystemSell(playerid,gVehManaged[playerid]);
    }
    if(gCefMode[playerid]!=5)return 1;
    return VehicleControl(playerid,action,item,amount,revision);
}

public SavanaCefHouseEvent(playerid,browserid,action,value)
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=7)return 1;
    return HouseAction(playerid,action,value);
}

public SavanaCefCameraMove(playerid,browserid,direction)
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=9)return 1;
    return PhoneCameraMove(playerid,direction);
}
public SavanaCefPhoneMedia(playerid,browserid,op,a,b,c,const value[])
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=9)return 1;
    return PhoneMediaEvent(playerid,op,a,b,c,value);
}
public SavanaCefPhoneEvent(playerid,browserid,action,a,b,revision,const hex[])
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=9)return 1;
    return PhoneAction(playerid,action,a,b,revision,hex);
}
public SavanaCefPhoneShopEvent(playerid,browserid,product,payment,revision)
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=3)return 1;
    return PhoneShopBuy(playerid,product,payment,revision);
}

public SavanaCefBincoAction(playerid,browserid,action,category,model,revision)
{
    if(!SavanaCefValid(playerid,browserid) || !gCefPage[playerid] || gCefMode[playerid]!=BINCO_MODE)return 1;
    return BincoAction(playerid,action,category,model,revision);
}
public SavanaCefBincoOrbit(playerid,browserid,heading,revision)
{
    if(!SavanaCefValid(playerid,browserid) || !gCefPage[playerid] || gCefMode[playerid]!=BINCO_MODE)return 1;
    return BincoOrbit(playerid,heading,revision);
}

