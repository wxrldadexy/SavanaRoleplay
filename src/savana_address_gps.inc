// Phone-only property lookup. One reserved map icon, never takes another system's checkpoint.
#define PROPERTY_GPS_ICON (59)
new gPropertyGps[MAX_PLAYERS],gPropertyGpsTick[MAX_PLAYERS],gPropertyGpsSearch[MAX_PLAYERS];
new Float:gPropertyGpsPos[MAX_PLAYERS][3];
stock bool:AddressResolve(code,Float:v[3],name[],size)
{
    if(!gAddressReady||code<1||code>ADDRESS_MAX||!gAddressKind[code])return false;
    new entity=gAddressEntity[code];
    switch(gAddressKind[code])
    {
        case ADDRESS_HOUSE:
        {
            new s=HouseFind(entity);
            if(s<0||gHouse[s][H_ADDRESS]!=code)return false;
            v[0]=gHouse[s][H_X];v[1]=gHouse[s][H_Y];v[2]=gHouse[s][H_Z];format(name,size,"Konut");
        }
        case ADDRESS_BUSINESS:
        {
            new b=EcoBizFind(entity);
            if(!EcoBizSlot(b)||gEcoBiz[b][EB_ADDRESS]!=code)return false;
            v[0]=gEcoBiz[b][EB_X];v[1]=gEcoBiz[b][EB_Y];v[2]=gEcoBiz[b][EB_Z];format(name,size,"%s",gEcoBizName[b]);
        }
        case ADDRESS_MARKET,ADDRESS_BINCO,ADDRESS_AMMU:
        {
            new kind=gAddressKind[code]==ADDRESS_MARKET?0:gAddressKind[code]==ADDRESS_BINCO?1:6,index=entity-1;
            if(!PublicPointActive(kind,index)||gPublicAddress[kind][index]!=code)return false;
            for(new j;j<3;j++)v[j]=gPublicPos[kind][index][j];
            format(name,size,"%s",kind==0?"Devlet Marketi":kind==1?"BINCO":"Ammu-Nation");
        }
        default:return false;
    }
    return true;
}
stock PropertyGpsStop(playerid)
{
    if(gPropertyGps[playerid]&&IsPlayerConnected(playerid))RemovePlayerMapIcon(playerid,PROPERTY_GPS_ICON);
    gPropertyGps[playerid]=0;return 1;
}
stock PropertyGpsReset(playerid)
{
    PropertyGpsStop(playerid);gPropertyGpsTick[playerid]=0;gPropertyGpsSearch[playerid]=0;return 1;
}
stock PropertyGpsEmit(playerid,code)
{
    if(!SavanaCefIsMode(playerid,PHONE_MODE)||!gCefPage[playerid])return 1;
    new name[48],zone[32],Float:v[3],found;
    if(code&&AddressResolve(code,v,name,sizeof name)){found=1;AddressZone(v[0],v[1],zone,sizeof zone);}
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:propertygps",CEF_INT(code),CEF_INT(found),CEF_STR(zone),CEF_STR(name),CEF_INT(gPropertyGps[playerid]));
    return 1;
}
stock PhoneGpsAction(playerid,action,code)
{
    if(action==23){PropertyGpsStop(playerid);gPropertyGpsSearch[playerid]=0;return PropertyGpsEmit(playerid,0);}
    if(action==24)return PropertyGpsEmit(playerid,gPropertyGps[playerid]);
    new Float:v[3],name[48];
    if(action==21)
    {
        gPropertyGpsSearch[playerid]=AddressResolve(code,v,name,sizeof name)?code:0;
        return PropertyGpsEmit(playerid,code>=1&&code<=ADDRESS_MAX?code:0);
    }
    if(action!=22||gPropertyGpsSearch[playerid]!=code||!AddressResolve(code,v,name,sizeof name))return PhoneNotice(playerid,"Once gecerli bir mulk ara.");
    if(!SetPlayerMapIcon(playerid,PROPERTY_GPS_ICON,v[0],v[1],v[2],0,0x71E4D3FF,MAPICON_GLOBAL))return PhoneNotice(playerid,"GPS hedefi olusturulamadi.");
    gPropertyGps[playerid]=code;for(new i;i<3;i++)gPropertyGpsPos[playerid][i]=v[i];
    SendClientMessage(playerid,COLOR_INFO,"Savana | GPS | Mulk #%d hedef olarak isaretlendi.",code);
    return PropertyGpsEmit(playerid,code);
}
stock PropertyGpsUpdate(playerid)
{
    if(!gPropertyGps[playerid])return 1;
    new now=GetTickCount();
    if(now-gPropertyGpsTick[playerid]<2000)return 1;
    gPropertyGpsTick[playerid]=now;
    if(!CharacterReady(playerid)||MedicalBlocked(playerid)){PropertyGpsReset(playerid);return 1;}
    new Float:v[3],name[48],code=gPropertyGps[playerid];
    if(!AddressResolve(code,v,name,sizeof name))
    {
        PropertyGpsStop(playerid);gPropertyGpsSearch[playerid]=0;
        SendClientMessage(playerid,COLOR_INFO,"Savana | GPS | Mulk artik aktif degil.");return PropertyGpsEmit(playerid,0);
    }
    if(GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return 1;
    if(IsPlayerInRangeOfPoint(playerid,5.0,v[0],v[1],v[2]))
    {
        PropertyGpsStop(playerid);gPropertyGpsSearch[playerid]=0;
        SendClientMessage(playerid,COLOR_INFO,"Savana | GPS | Hedefe ulastin: #%d.",code);return PropertyGpsEmit(playerid,0);
    }
    if(v[0]!=gPropertyGpsPos[playerid][0]||v[1]!=gPropertyGpsPos[playerid][1]||v[2]!=gPropertyGpsPos[playerid][2])
    {
        if(SetPlayerMapIcon(playerid,PROPERTY_GPS_ICON,v[0],v[1],v[2],0,0x71E4D3FF,MAPICON_GLOBAL))
            for(new i;i<3;i++)gPropertyGpsPos[playerid][i]=v[i];
    }
    return 1;
}
