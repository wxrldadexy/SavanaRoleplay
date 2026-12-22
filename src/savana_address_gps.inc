// Phone GPS uses a single red map icon and native checkpoint for all destination types. Job routes have priority.
#define PROPERTY_GPS_ICON (59)
#define PROPERTY_GPS_COLOUR (0xFF3030FF)
#define PROPERTY_GPS_RADIUS (4.0)
new gVehicleGps[MAX_PLAYERS],bool:gPhoneGpsCheckpoint[MAX_PLAYERS];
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
    if(IsPlayerConnected(playerid))
    {
        RemovePlayerMapIcon(playerid,PROPERTY_GPS_ICON);
        RemovePlayerMapIcon(playerid,54);
        if(gPhoneGpsCheckpoint[playerid])DisablePlayerCheckpoint(playerid);
    }
    gVehicleGps[playerid]=0;gPropertyGps[playerid]=0;gPhoneGpsCheckpoint[playerid]=false;return 1;
}
stock bool:PropertyGpsCheckpointAllowed(playerid)
{
    return !JobActive(playerid)&&!ExamActive(playerid)&&!BetaMedicalDuty(playerid)&&GetPlayerInterior(playerid)==0&&GetPlayerVirtualWorld(playerid)==0;
}
stock PropertyGpsShowCheckpoint(playerid)
{
    if(!PropertyGpsCheckpointAllowed(playerid))return 0;
    gPhoneGpsCheckpoint[playerid]=SetPlayerCheckpoint(playerid,gPropertyGpsPos[playerid][0],gPropertyGpsPos[playerid][1],gPropertyGpsPos[playerid][2],PROPERTY_GPS_RADIUS)?true:false;
    return _:gPhoneGpsCheckpoint[playerid];
}
stock bool:PropertyGpsStart(playerid,code,vehicle,Float:x,Float:y,Float:z)
{
    PropertyGpsStop(playerid);
    if(!SetPlayerMapIcon(playerid,PROPERTY_GPS_ICON,x,y,z,0,PROPERTY_GPS_COLOUR,MAPICON_GLOBAL))return false;
    gVehicleGps[playerid]=vehicle;gPropertyGps[playerid]=code;
    gPropertyGpsPos[playerid][0]=x;gPropertyGpsPos[playerid][1]=y;gPropertyGpsPos[playerid][2]=z;
    PropertyGpsShowCheckpoint(playerid);gPropertyGpsTick[playerid]=GetTickCount();
    return true;
}
stock PhoneGpsVehicleMark(playerid,slot)
{
    if(!PropertyGpsCheckpointAllowed(playerid))return 0;
    VehicleCapture(slot,false);
    return _:PropertyGpsStart(playerid,-2,gVehicles[slot][V_DB],gVehicles[slot][V_X],gVehicles[slot][V_Y],gVehicles[slot][V_Z]);
}
stock PropertyGpsShared(playerid,Float:x,Float:y,Float:z)
{
    return _:PropertyGpsStart(playerid,-1,0,x,y,z);
}
stock PropertyGpsReset(playerid)
{
    PropertyGpsStop(playerid);gPropertyGpsTick[playerid]=0;gPropertyGpsSearch[playerid]=0;return 1;
}
stock PropertyGpsEmit(playerid,code)
{
    if(!SavanaCefIsMode(playerid,PHONE_MODE)||!gCefPage[playerid])return 1;
    new name[48],zone[32],Float:v[3],found;
    if(code==-1){found=1;format(name,sizeof name,"Paylasilan konum");AddressZone(gPropertyGpsPos[playerid][0],gPropertyGpsPos[playerid][1],zone,sizeof zone);}
    else if(code==-2){found=1;format(name,sizeof name,"Arac konumu");AddressZone(gPropertyGpsPos[playerid][0],gPropertyGpsPos[playerid][1],zone,sizeof zone);}
    else if(code&&AddressResolve(code,v,name,sizeof name)){found=1;AddressZone(v[0],v[1],zone,sizeof zone);}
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
    if(!PropertyGpsStart(playerid,code,0,v[0],v[1],v[2]))return PhoneNotice(playerid,"GPS hedefi olusturulamadi.");
    SendClientMessage(playerid,COLOR_INFO,"Savana | GPS | Mulk #%d hedef olarak isaretlendi.",code);
    return PropertyGpsEmit(playerid,code);
}
stock PropertyGpsArrive(playerid,code)
{
    PropertyGpsStop(playerid);gPropertyGpsSearch[playerid]=0;
    if(code==-2)SendClientMessage(playerid,COLOR_INFO,"Savana | GPS | Arac konumuna ulastin.");
    else if(code==-1)SendClientMessage(playerid,COLOR_INFO,"Savana | GPS | Paylasilan konuma ulastin.");
    else SendClientMessage(playerid,COLOR_INFO,"Savana | GPS | Hedefe ulastin: #%d.",code);
    return PropertyGpsEmit(playerid,0);
}
stock PropertyGpsUpdate(playerid,bool:force=false)
{
    if(!gPropertyGps[playerid])return 1;
    new now=GetTickCount();
    if(!force&&now-gPropertyGpsTick[playerid]<2000)return 1;
    gPropertyGpsTick[playerid]=now;
    if(!CharacterReady(playerid)||MedicalBlocked(playerid)){PropertyGpsReset(playerid);return 1;}
    new Float:v[3],name[48],code=gPropertyGps[playerid];
    if(code==-1){for(new i;i<3;i++)v[i]=gPropertyGpsPos[playerid][i];}
    else if(code==-2)
    {
        new slot=VehicleById(gVehicleGps[playerid]);
        if(slot<0||gVehicles[slot][V_OWNER]!=gCharId[playerid]||JobActive(playerid)||ExamActive(playerid)||BetaMedicalDuty(playerid)){PropertyGpsStop(playerid);return PropertyGpsEmit(playerid,0);}
        VehicleCapture(slot,false);v[0]=gVehicles[slot][V_X];v[1]=gVehicles[slot][V_Y];v[2]=gVehicles[slot][V_Z];
    }
    else if(!AddressResolve(code,v,name,sizeof name))
    {
        PropertyGpsStop(playerid);gPropertyGpsSearch[playerid]=0;
        SendClientMessage(playerid,COLOR_INFO,"Savana | GPS | Mulk artik aktif degil.");return PropertyGpsEmit(playerid,0);
    }
    if(!PropertyGpsCheckpointAllowed(playerid))
    {
        if(gPhoneGpsCheckpoint[playerid])DisablePlayerCheckpoint(playerid);
        gPhoneGpsCheckpoint[playerid]=false;return 1;
    }
    if(IsPlayerInRangeOfPoint(playerid,PROPERTY_GPS_RADIUS,v[0],v[1],v[2]))return PropertyGpsArrive(playerid,code);
    if(v[0]!=gPropertyGpsPos[playerid][0]||v[1]!=gPropertyGpsPos[playerid][1]||v[2]!=gPropertyGpsPos[playerid][2])
    {
        if(SetPlayerMapIcon(playerid,PROPERTY_GPS_ICON,v[0],v[1],v[2],0,PROPERTY_GPS_COLOUR,MAPICON_GLOBAL))
        {
            for(new i;i<3;i++)gPropertyGpsPos[playerid][i]=v[i];
            PropertyGpsShowCheckpoint(playerid);
        }
    }
    else if(!gPhoneGpsCheckpoint[playerid])PropertyGpsShowCheckpoint(playerid);
    return 1;
}
stock PropertyGpsEnter(playerid)
{
    if(!gPropertyGps[playerid]||!gPhoneGpsCheckpoint[playerid]||!PropertyGpsCheckpointAllowed(playerid))return 0;
    PropertyGpsUpdate(playerid,true);return 1;
}

stock TaxiSearchRow(playerid,const name[],const zone[],code,Float:x,Float:y)
{
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:taxiresult",CEF_STR(name),CEF_STR(zone),CEF_INT(code),CEF_INT(floatround(x)),CEF_INT(floatround(y)));
    return 1;
}
stock TaxiSearch(playerid,const hex[])
{
    if(!PhoneHex(hex,96)||strlen(hex)<2)return PhoneNotice(playerid,"Gecerli arama metni gir.");
    new query[49];for(new i;i<strlen(hex)/2;i++)
    {
        new a=hex[i*2],b=hex[i*2+1];
        a=(a>='a')?a-'a'+10:(a>='A')?a-'A'+10:a-'0';
        b=(b>='a')?b-'a'+10:(b>='A')?b-'A'+10:b-'0';
        query[i]=a*16+b;if(query[i]<32||query[i]>126)return PhoneNotice(playerid,"Gecerli arama metni gir.");
    }
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:taxisearchstart",CEF_INT(1));
    new code=0,bool:numeric=true;
    for(new i;query[i];i++)
    {
        if(query[i]<'0'||query[i]>'9'){numeric=false;break;}
        code=code*10+query[i]-'0';
        if(code>ADDRESS_MAX){numeric=false;break;}
    }
    new Float:v[3],label[48],zone[32],count;
    if(numeric)
    {
        if(AddressResolve(code,v,label,sizeof label)){AddressZone(v[0],v[1],zone,sizeof zone);TaxiSearchRow(playerid,label,zone,code,v[0],v[1]);}
    }
    else
    {
        if(strfind("hastane all saints hospital",query,true)!=-1){TaxiSearchRow(playerid,"Hastane","Los Santos",0,gMedMarker[0],gMedMarker[1]);count++;}
        if(strfind("polis karakol police lspd",query,true)!=-1){TaxiSearchRow(playerid,"Polis Departmani","Pershing Square",0,LAW_X,LAW_Y);count++;}
        if(strfind("ehliyet surucu kursu",query,true)!=-1){TaxiSearchRow(playerid,"Ehliyet Kursu","Conference Center",0,EXAM_X,EXAM_Y);count++;}
        for(new k=1;k<=ADDRESS_MAX&&count<25;k++)if(gAddressKind[k]&&gAddressKind[k]!=ADDRESS_HOUSE&&AddressResolve(k,v,label,sizeof label))
        {
            AddressZone(v[0],v[1],zone,sizeof zone);
            if(strfind(label,query,true)<0&&strfind(zone,query,true)<0)continue;
            TaxiSearchRow(playerid,label,zone,k,v[0],v[1]);count++;
        }
    }
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:taxisearchend",CEF_INT(1));
    return 1;
}
