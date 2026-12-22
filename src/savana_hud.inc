// Permanent, unfocused HUD browser, separate from focused inventory/ATM browser.
#define HUD_FIRST_BROWSER (1000010)
#define HUD_BROWSER_STRIDE (100)
#define HUD_PENDING_TICKS (20)
#define HUD_RETRY_TICKS (10)
new bool:gPhoneCamera[MAX_PLAYERS];
new bool:gHudRequested[MAX_PLAYERS], bool:gHudPage[MAX_PLAYERS], bool:gHudDisabled[MAX_PLAYERS];
new bool:gHudModalKnown[MAX_PLAYERS], bool:gHudModalHidden[MAX_PLAYERS], bool:gHudModalVisible[MAX_PLAYERS];
new bool:gHudSnapshotKnown[MAX_PLAYERS];
new gHudLastSnapshot[MAX_PLAYERS][8];
new gHudVehicleLast[MAX_PLAYERS][5],gHudVehicleZone[MAX_PLAYERS][32];
new bool:gHudVehicleKnown[MAX_PLAYERS];
new Float:gHudZoneX[MAX_PLAYERS],Float:gHudZoneY[MAX_PLAYERS];
new gHudBrowser[MAX_PLAYERS], gHudPending[MAX_PLAYERS], gHudRetry[MAX_PLAYERS], gHudFailures[MAX_PLAYERS];
forward SavanaHudReadyEvent(playerid,browserid,version);

stock HudNative(playerid,bool:visible)
{
    if (!IsPlayerConnected(playerid) || !CEF_PlayerHasPlugin(playerid)) return 1;
    // Money, radar, weapon, ammo and wanted stars remain original GTA HUD.
    CEF_ToggleHudComponent(playerid,HUD_COMPONENT_HEALTH,visible);
    CEF_ToggleHudComponent(playerid,HUD_COMPONENT_ARMOUR,visible);
    return 1;
}
stock HudStop(playerid)
{
    new bool:hadBrowser = gHudRequested[playerid];
    new bool:hadPage = gHudPage[playerid];
    gHudRequested[playerid] = false;
    gHudPage[playerid] = false;
    gHudSnapshotKnown[playerid]=false;gHudVehicleKnown[playerid]=false;
    gHudModalKnown[playerid] = false;
    gHudPending[playerid] = 0;
    if (hadBrowser && IsPlayerConnected(playerid) && CEF_PlayerHasPlugin(playerid))
        CEF_DestroyBrowser(playerid,gHudBrowser[playerid]);
    if (hadPage) HudNative(playerid,true);
    return 1;
}
stock HudReset(playerid)
{
    HudStop(playerid);
    gHudDisabled[playerid] = false;
    gHudRetry[playerid] = 0;
    gHudFailures[playerid] = 0;
}
stock HudModalState(playerid,bool:hidden)
{
    if (gHudRequested[playerid] && gHudPage[playerid] && CEF_PlayerHasPlugin(playerid))
    {
        if(gHudModalKnown[playerid]&&gHudModalHidden[playerid]&&!hidden){gHudSnapshotKnown[playerid]=false;gHudVehicleKnown[playerid]=false;}
        new bool:visible = !gPhoneCamera[playerid] && (!hidden || CallMode(playerid)!=0);
        if (!gHudModalKnown[playerid] || gHudModalVisible[playerid] != visible)
            CEF_SetBrowserVisible(playerid,gHudBrowser[playerid],visible);
        if (!gHudModalKnown[playerid] || gHudModalHidden[playerid] != hidden)
            CEF_EmitEvent(playerid,gHudBrowser[playerid],"savana:hudmodal",CEF_INT(_:hidden),CEF_INT(_:(gCefMode[playerid]==9 && gCefOpen[playerid])));
        gHudModalKnown[playerid] = true;
        gHudModalHidden[playerid] = hidden;
        gHudModalVisible[playerid] = visible;
    }
    return 1;
}
stock HudSnapshot(playerid)
{
    if (!gHudPage[playerid] || gCefOpen[playerid] || !NeedsActive(playerid) || !CEF_PlayerHasPlugin(playerid)) return 1;
    new Float:hp;
    GetPlayerHealth(playerid,hp);
    return HudPublish(playerid,hp);
}
stock HudVehicle(playerid)
{
    new vals[5],slot=-1,zone[32];
    if(GetPlayerState(playerid)==PLAYER_STATE_DRIVER)slot=gVehDriverSlot[playerid];
    if(slot>=0&&slot<VEH_LIMIT&&gVehicles[slot][V_ID]==GetPlayerVehicleID(playerid))
    {
        vals[0]=1;vals[1]=floatround(ExamSpeed(gVehicles[slot][V_ID]));
        vals[2]=floatround(gVehicles[slot][V_FUEL]);vals[3]=floatround(gVehicles[slot][V_HP]/10.0,floatround_floor);
    }
    else if(ExamActive(playerid)&&GetPlayerState(playerid)==PLAYER_STATE_DRIVER)
    {
        vals[0]=2;vals[1]=floatround(ExamSpeed(GetPlayerVehicleID(playerid)));vals[2]=80;
    }
    if(vals[0])
    {
        new Float:x,Float:y,Float:z,Float:a;
        GetPlayerPos(playerid,x,y,z);
        GetVehicleZAngle(GetPlayerVehicleID(playerid),a);
        vals[4]=floatround(a);
        if(gHudVehicleKnown[playerid]&&gHudVehicleLast[playerid][0]&&gHudZoneX[playerid]==x&&gHudZoneY[playerid]==y)format(zone,sizeof zone,"%s",gHudVehicleZone[playerid]);
        else {AddressZone(x,y,zone,sizeof zone);gHudZoneX[playerid]=x;gHudZoneY[playerid]=y;}
    }
    new bool:changed=!gHudVehicleKnown[playerid]||strcmp(zone,gHudVehicleZone[playerid],false)!=0;
    format(gHudVehicleZone[playerid],32,"%s",zone);
    for(new i;!changed&&i<sizeof vals;i++)changed=vals[i]!=gHudVehicleLast[playerid][i];
    if(!changed)return 1;
    gHudVehicleKnown[playerid]=true;for(new i;i<sizeof vals;i++)gHudVehicleLast[playerid][i]=vals[i];
    CEF_EmitEvent(playerid,gHudBrowser[playerid],"savana:vehhud",CEF_INT(vals[0]),CEF_INT(vals[1]),CEF_INT(vals[2]),CEF_INT(vals[3]),CEF_INT(vals[4]),CEF_STR(zone));return 1;
}
stock HudPublish(playerid,Float:hp)
{
    HudVehicle(playerid);TaxiHud(playerid);
    new name[25], hour, minute, second, Float:armour;
    gettime(hour,minute,second);
    GetPlayerArmour(playerid,armour);
    new health = MedicalIsDown(playerid) ? 1 : floatround(hp), shield = floatround(armour);
    if (health < 0) health = 0;
    if (health > 100) health = 100;
    if (shield < 0) shield = 0;
    if (shield > 100) shield = 100;
    new vals[8];vals[0]=gCharId[playerid];vals[1]=hour;vals[2]=minute;vals[3]=health;vals[4]=shield;vals[5]=NeedsPercent(gNeedsHunger[playerid],NEED_HUNGER_STEP);vals[6]=NeedsPercent(gNeedsThirst[playerid],NEED_THIRST_STEP);vals[7]=gNeedsBreath[playerid];
    new bool:changed=!gHudSnapshotKnown[playerid];
    for(new i;!changed && i<sizeof vals;i++)changed=vals[i]!=gHudLastSnapshot[playerid][i];
    if(!changed)return 1;
    CharDisplayName(gCharName[playerid],name,sizeof name);
    for(new i;i<sizeof vals;i++)gHudLastSnapshot[playerid][i]=vals[i];
    gHudSnapshotKnown[playerid]=true;
    CEF_EmitEvent(playerid,gHudBrowser[playerid],"savana:hud",CEF_STR(name),CEF_INT(playerid),CEF_INT(hour),CEF_INT(minute),CEF_INT(health),CEF_INT(shield),CEF_INT(vals[5]),CEF_INT(vals[6]),CEF_INT(vals[7]));
    return 1;
}
stock HudFail(playerid)
{
    HudStop(playerid);
    gHudFailures[playerid]++;
    gHudRetry[playerid] = HUD_RETRY_TICKS;
    printf("[SAVANA][HUD] player=%d failure=%d",playerid,gHudFailures[playerid]);
    if (gHudFailures[playerid] >= 3) SendClientMessage(playerid,COLOR_INFO,"Savana | HUD yuklenemedi. GTA HUD aktif; /hud ile tekrar deneyin.");
    return 1;
}
stock HudTick(playerid,Float:health=-1.0)
{
    if (!NeedsActive(playerid) || !gCefReady[playerid] || !CEF_PlayerHasPlugin(playerid) || gHudDisabled[playerid]) return 1;
    if (gHudPage[playerid])
    {
        if (gCefOpen[playerid]) return 1;
        if (health < 0.0) GetPlayerHealth(playerid,health);
        return HudPublish(playerid,health);
    }
    if (gHudRequested[playerid])
    {
        if (--gHudPending[playerid] <= 0) return HudFail(playerid);
        return 1;
    }
    if (gCefOpen[playerid] || gHudFailures[playerid] >= 3) return 1;
    if (gHudRetry[playerid] > 0 && --gHudRetry[playerid] > 0) return 1;
    new first=HUD_FIRST_BROWSER+playerid*HUD_BROWSER_STRIDE;
    if (gHudBrowser[playerid] < first || gHudBrowser[playerid]>=first+HUD_BROWSER_STRIDE-1) gHudBrowser[playerid] = first;
    else gHudBrowser[playerid]++;
    gHudRequested[playerid] = true;
    gHudPending[playerid] = HUD_PENDING_TICKS;
    // First boolean is input focus, not visibility. HUD must never capture game input.
    CEF_CreateBrowser(playerid,gHudBrowser[playerid],"http://cef/savana055/hud.html",false,false);
    CEF_SetBrowserLayer(playerid,gHudBrowser[playerid],-10);
    return 1;
}
stock HudBrowserCreated(playerid,browserid,bool:success)
{
    if (browserid < HUD_FIRST_BROWSER) return 0;
    if (gHudRequested[playerid] && browserid == gHudBrowser[playerid] && !success) HudFail(playerid);
    return 1;
}
public SavanaHudReadyEvent(playerid,browserid,version)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || version != 1 || !NeedsActive(playerid) || !gHudRequested[playerid] || browserid != gHudBrowser[playerid] || !CEF_PlayerHasPlugin(playerid)) return 1;
    if (!gHudPage[playerid]) printf("[SAVANA][HUD] player=%d page ready browser=%d",playerid,browserid);
    gHudPage[playerid] = true;
    gHudSnapshotKnown[playerid]=false;gHudVehicleKnown[playerid]=false;
    gHudPending[playerid] = 0;
    gHudFailures[playerid] = 0;
    HudNative(playerid,false);
    HudModalState(playerid,gCefOpen[playerid]);
    SavanaCefPrewarm(playerid);
    DispatchRefresh(playerid,1);
    return HudSnapshot(playerid);
}
stock HudToggle(playerid)
{
    if (!CharacterReady(playerid)) return 1;
    if (!NeedsActive(playerid) && !NeedsLoad(playerid))
        return SendClientMessage(playerid,COLOR_ERROR,"Savana | Ihtiyac verisi yuklenemedi.");
    if (gHudPage[playerid] || (gHudRequested[playerid] && !gHudDisabled[playerid]))
    {
        gHudDisabled[playerid] = true;
        HudStop(playerid);
        return SendClientMessage(playerid,COLOR_INFO,"Savana | GTA HUD etkin. /hud ile geri ac.");
    }
    gHudDisabled[playerid] = false;
    gHudFailures[playerid] = 0;
    gHudRetry[playerid] = 0;
    return HudTick(playerid);
}


// ASCII numeric wire format avoids legacy code-page conversion inside CEF bridge.
// RPChatTurkish normalizes UTF-8 Turkish sequences into CP1254 before this step.
stock HudEncodeRoleplay(const line[],data[],size)
{
    new part[8], cp;
    for (new i; line[i]; i++)
    {
        cp=line[i] & 0xFF;
        switch(cp)
        {
            case 0xD0: cp=0x011E;
            case 0xF0: cp=0x011F;
            case 0xDD: cp=0x0130;
            case 0xFD: cp=0x0131;
            case 0xDE: cp=0x015E;
            case 0xFE: cp=0x015F;
            case 0x80: cp=0x20AC;
            case 0x91,0x92: cp=39;
            case 0x93,0x94: cp=34;
        }
        format(part,sizeof part,"%s%d",i ? "," : "",cp);
        strcat(data,part,size);
    }
}
stock HudRoleplay(playerid,const line[],bool:isDo,data[],size)
{
    if (!gHudPage[playerid] || !CEF_PlayerHasPlugin(playerid)) return 0;
    if (!data[0]) HudEncodeRoleplay(line,data,size);
    CEF_EmitEvent(playerid,gHudBrowser[playerid],"savana:rpchat",CEF_STR(data),CEF_INT(_:isDo));
    return 1;
}
