// Native input fallback for text fields when the CEF client does not deliver keyboard events.
#define SAVANA_INPUT_DIALOG (18501)
stock bool:SavanaInputAllowed(playerid,field)
{
    if(!SavanaCefValid(playerid,gCefBrowser[playerid])||!gCefPage[playerid])return false;
    if(field==3)
    {
        new s=HouseModalSlot(playerid);
        return gCefMode[playerid]==7&&s>=0&&HouseOwner(playerid,s)&&GetPlayerVirtualWorld(playerid)==HOUSE_WORLD+gHouse[s][H_ID];
    }
    if(field==4){
        new slot=gVehManaged[playerid];
        return gCefMode[playerid]==5&&VehicleModalValid(playerid,5)&&slot>=0&&slot<VEH_LIMIT&&gVehicles[slot][V_OWNER]==gCharId[playerid]&&GetPlayerState(playerid)==PLAYER_STATE_DRIVER&&GetPlayerVehicleID(playerid)==gVehicles[slot][V_ID];
    }
    if(field!=1&&field!=2)return false;
    new b=gEcoMenu[playerid]-3;
    return gCefMode[playerid]==ECO_MODE&&EcoBizSlot(b)&&EcoBizInside(playerid,b)&&gEcoBiz[b][EB_OWNER]==gCharId[playerid];
}
public SavanaCefEditInput(playerid,browserid,field)
{
    if(!SavanaCefValid(playerid,browserid)||!SavanaInputAllowed(playerid,field)||gCefEditField[playerid])return 1;
    gCefEditField[playerid]=field;gCefEditBrowser[playerid]=browserid;
    CEF_FocusBrowser(playerid,browserid,false);
    CEF_SetBrowserVisible(playerid,browserid,false);
    ShowPlayerDialog(playerid,SAVANA_INPUT_DIALOG,DIALOG_STYLE_INPUT,field==1?"Is yeri adi":field==2?"Giris ucreti":field==4?"Arac satis fiyati":"Gunluk kira",field==1?"Yeni is yeri adini yazin.":field==2?"100 - 500 dolar arasinda tutar girin.":field==4?"100 - 1000000 dolar arasinda tutar girin.":"0 - 1000000 dolar arasinda tutar girin.","Tamam","Iptal");
    return 1;
}
stock SavanaCefInputDialog(playerid,dialogid,response,const inputtext[])
{
    if(dialogid!=SAVANA_INPUT_DIALOG)return 0;
    new field=gCefEditField[playerid],browserid=gCefEditBrowser[playerid];gCefEditField[playerid]=0;
    if(!field||!gCefOpen[playerid]||browserid!=gCefBrowser[playerid])return 1;
    CEF_SetBrowserVisible(playerid,browserid,true);CEF_FocusBrowser(playerid,browserid,true);
    if(!response||!SavanaInputAllowed(playerid,field))return 1;
    if(field==1&&!EcoBizNameValid(inputtext))return SavanaCefNotice(playerid,"Gecersiz is yeri adi.");
    if(field!=1)
    {
        new value=AdminNumber(inputtext,field==2?500:1000000);
        if(value<0||((field==2||field==4)&&value<100))return SavanaCefNotice(playerid,"Gecersiz tutar.");
    }
    CEF_EmitEvent(playerid,browserid,"savana:inputdraft",CEF_INT(field),CEF_STR(inputtext));
    return 1;
}
