// Public service registry. Legacy market and Binco world IDs remain retired.
#define MAPEDIT_DIALOG (4933)
#define MAPEDIT_DELETE_DIALOG (4935)
#define MAPEDIT_ICON_COUNT (40)
#define MAPEDIT_LIST_LIMIT (PUBLIC_ACTIVE_LIMIT+2)
new bool:gMapEditReady;
new gPublicCount,gMapEditRevision;
new gPointPickup[7][PUBLIC_SLOT_LIMIT],gPointLabel[7][PUBLIC_SLOT_LIMIT];
new gPointInsidePickup[7][PUBLIC_SLOT_LIMIT][2],gPointInsideLabel[7][PUBLIC_SLOT_LIMIT][2];
new gMapEditKind[MAX_PLAYERS],gMapEditIndex[MAX_PLAYERS],gMapEditGen[MAX_PLAYERS],gMapEditRev[MAX_PLAYERS];
new gMapListCount[MAX_PLAYERS],gMapListIds[MAX_PLAYERS][MAPEDIT_LIST_LIMIT];
new gMapIconIds[MAX_PLAYERS][MAPEDIT_ICON_COUNT],gMapIconVersion[MAX_PLAYERS],gMapIconTick[MAX_PLAYERS];
new const gMapEditNames[][]={"market","binco","benzin","polis","hastane","tamirhane","ammunation"};
new const gMapEditAdd[][]={"/marketekle","/bincoekle","/benzinekle","","","/tamirekle","/ammunationekle"};
new const gMapEditDelete[][]={"/marketsil","/bincosil","/benzinsil","","","/tamirsil","/ammunationsil"};
new const gMapEditMove[][]={"/marketduzenle","/bincoduzenle","/benzinduzenle","","","/tamirduzenle","/ammunationduzenle"};

stock bool:MapEditDynamic(kind){return kind==0||kind==1||kind==2||kind==5||kind==6;}
stock MapEditReserved(kind){return kind==0?14:kind==1?4:0;}
stock MapEditCount(kind){return MapEditDynamic(kind)?PUBLIC_SLOT_LIMIT:(kind==3||kind==4?1:0);}
stock bool:MapEditCoords(kind,index,Float:out[3])
{
    if(index<0||index>=MapEditCount(kind))return false;
    if(MapEditDynamic(kind)&&!PublicPointActive(kind,index))return false;
    for(new j;j<3;j++)
    {
        if(kind==3)out[j]=gLawMarker[j];
        else if(kind==4)out[j]=gMedMarker[j];
        else out[j]=gPublicPos[kind][index][j];
    }
    return true;
}
stock MapEditAssign(kind,index,const Float:v[3])
{
    for(new j;j<3;j++)
    {
        if(kind==3)gLawMarker[j]=v[j];
        else if(kind==4)gMedMarker[j]=v[j];
        else gPublicPos[kind][index][j]=v[j];
    }
    return 1;
}
stock MapEditReset(playerid)
{
    gMapEditKind[playerid]=0;gMapEditGen[playerid]=0;gMapListCount[playerid]=0;
    gMapIconVersion[playerid]=-1;gMapIconTick[playerid]=0;
    for(new j;j<MAPEDIT_ICON_COUNT;j++)gMapIconIds[playerid][j]=0;
    return 1;
}
stock MapEditClearVisual(&pickup,&label)
{
    if(pickup){DestroyPickup(pickup-1);pickup=0;}
    if(label){Delete3DTextLabel(Text3D:(label-1));label=0;}
    return 1;
}
stock bool:MapEditMakeVisual(model,Float:x,Float:y,Float:z,Float:labelZ,const title[],colour,Float:distance,world,&pickup,&label)
{
    new p=CreatePickup(model,1,x,y,z,world);
    if(p==-1)return false;
    new Text3D:l=Create3DTextLabel(title,colour,x,y,labelZ,distance,world);
    if(l==Text3D:INVALID_3DTEXT_ID){DestroyPickup(p);return false;}
    pickup=p+1;label=_:l+1;
    return true;
}
stock bool:MapEditMakeExterior(kind,index,const Float:v[3],&pickup,&label,code=0)
{
    new title[180],zone[32],caption[80],model=1239,colour=0xD2B578FF,Float:z=v[2]-0.5,Float:height=v[2]+0.5,Float:distance=18.0;
    if(kind==0||kind==1||kind==6)
    {
        if(!code)code=gPublicAddress[kind][index];
        if(!code)return false;
        model=ADDRESS_PUBLIC_PICKUP;colour=0x7EC8FFFF;distance=4.0;height=v[2]+0.3;AddressZone(v[0],v[1],zone,sizeof zone);
    }
    switch(kind)
    {
        case 0:{SavanaText("marker.market","Devlet Marketi",caption,sizeof caption);format(title,sizeof title,"{E8E5DE}%s {7EC8FF}#%d\n{E8E5DE}%s\nSahip: Devlet\n{86C79A}Acik | Y ile gir",zone,code,caption);}
        case 1:{SavanaText("marker.binco","BINCO",caption,sizeof caption);format(title,sizeof title,"{E8E5DE}%s {7EC8FF}#%d\n{E8E5DE}%s\nSahip: Devlet\n{86C79A}Acik | Y ile gir",zone,code,caption);}
        case 2:
        {
            SavanaText("marker.fuel","Benzin pompasi",caption,sizeof caption);format(title,sizeof title,"%s #%d | /benzinal",caption,index+1);
            new Text3D:l=Create3DTextLabel(title,colour,v[0],v[1],v[2]+1.55,7.0,0);
            if(l==Text3D:INVALID_3DTEXT_ID)return false;
            pickup=0;label=_:l+1;return true;
        }
        case 3:{SavanaText("marker.police","Savana | LSPD",caption,sizeof caption);format(title,sizeof title,"%s\n/gorev",caption);colour=COLOR_INFO;z=v[2];distance=10.0;}
        case 4:{SavanaText("marker.hospital","All Saints General Hospital",caption,sizeof caption);format(title,sizeof title,"%s\nY - Tedavi ($3000 / 5 dk)",caption);model=1240;z=v[2];height=v[2]+0.7;distance=12.0;}
        case 6:{SavanaText("marker.ammunation","Ammu-Nation",caption,sizeof caption);format(title,sizeof title,"{E8E5DE}%s {7EC8FF}#%d\n{E8E5DE}%s\nSahip: Devlet\n{86C79A}Acik | Y ile gir",zone,code,caption);}
        case 5:{model=19627;SavanaText("marker.repair","Tamirhane",caption,sizeof caption);format(title,sizeof title,"%s #%d | /aractamir ($250)",caption,index+1);}
        default:return false;
    }
    return MapEditMakeVisual(model,v[0],v[1],z,height,title,colour,distance,0,pickup,label);
}
stock MapEditClearInterior(kind,index)
{
    for(new i;i<2;i++)MapEditClearVisual(gPointInsidePickup[kind][index][i],gPointInsideLabel[kind][index][i]);
    return 1;
}
stock bool:MapEditMakeInterior(kind,index,code=0)
{
    if(kind==0)
    {
        format(gMarketNames[index],48,"Devlet Marketi #%d",code?code:gPublicAddress[kind][index]);
        return true;
    }
    if(kind==1)
    {
        new world=BINCO_WORLD+index+1;
        if(!MapEditMakeVisual(1275,BINCO_RACK_X,BINCO_RACK_Y,BINCO_FIT_Z-0.5,BINCO_FIT_Z+0.4,"Y - Kiyafet ve aksesuar",0xF3BB63FF,9.0,world,gPointInsidePickup[kind][index][1],gPointInsideLabel[kind][index][1]))
        {MapEditClearInterior(kind,index);return false;}
    }
    if(kind==6)return MapEditMakeVisual(1239,AMMU_COUNTER_X,AMMU_COUNTER_Y,AMMU_Z-0.5,AMMU_Z+0.5,"Y - Alisveris",0xD2B578FF,5.0,AMMU_WORLD+index+1,gPointInsidePickup[kind][index][1],gPointInsideLabel[kind][index][1]);
    return true;
}
stock MapEditSwapExterior(kind,index,pickup,label)
{
    if(MapEditDynamic(kind))
    {
        MapEditClearVisual(gPointPickup[kind][index],gPointLabel[kind][index]);
        gPointPickup[kind][index]=pickup;gPointLabel[kind][index]=label;
    }
    else if(kind==3)
    {
        DestroyPickup(gLawPickup);Delete3DTextLabel(gLawLabel);
        gLawPickup=pickup-1;gLawLabel=Text3D:(label-1);
    }
    else if(kind==4)
    {
        DestroyPickup(gMedPickup);Delete3DTextLabel(gMedLabel);
        gMedPickup=pickup-1;gMedLabel=Text3D:(label-1);
    }
    return 1;
}
stock bool:MapEditSeedMarket(index)
{
    new query[256],id=index+1;
    mysql_format(gDB,query,sizeof query,"INSERT INTO businesses(id,name) VALUES(%d,'Devlet Marketi #%d')",id,id);
    if(!InvSQL(query,1))return false;
    mysql_format(gDB,query,sizeof query,"INSERT INTO business_stock(business_id,item_id,price,quantity) VALUES(%d,1,2,100),(%d,2,8,100),(%d,3,5,100)",id,id,id);
    return InvSQL(query,3);
}
stock MapEditLoad()
{
    gMapEditReady=false;gPublicCount=0;
    if(!DatabaseReady()||!gAddressReady)return 0;
    new Cache:r=mysql_query(gDB,"SELECT kind,marker_index,x,y,z FROM map_markers WHERE kind IN (3,4)");
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return 0;}
    new bool:ok=true;
    for(new i,rows=cache_num_rows();i<rows;i++)
    {
        new kind,index,Float:v[3];
        cache_get_value_name_int(i,"kind",kind);cache_get_value_name_int(i,"marker_index",index);
        cache_get_value_name_float(i,"x",v[0]);cache_get_value_name_float(i,"y",v[1]);cache_get_value_name_float(i,"z",v[2]);
        if((kind!=3&&kind!=4)||index!=0||!PositionValid(v[0],v[1],v[2],0.0,0,0)){ok=false;break;}
        MapEditAssign(kind,index,v);
    }
    cache_delete(r);
    if(!ok)return 0;
    r=mysql_query(gDB,"SELECT kind,slot,enabled,x,y,z,heading FROM public_service_points ORDER BY kind,slot LIMIT 641");
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return 0;}
    if(cache_num_rows()>5*PUBLIC_SLOT_LIMIT)ok=false;
    if(ok)for(new i,rows=cache_num_rows();i<rows;i++)
    {
        new kind,index,enabled,Float:v[3];
        cache_get_value_name_int(i,"kind",kind);cache_get_value_name_int(i,"slot",index);cache_get_value_name_int(i,"enabled",enabled);
        cache_get_value_name_float(i,"x",v[0]);cache_get_value_name_float(i,"y",v[1]);cache_get_value_name_float(i,"z",v[2]);
        if(!MapEditDynamic(kind)||index<MapEditReserved(kind)||index>=PUBLIC_SLOT_LIMIT||!PositionValid(v[0],v[1],v[2],0.0,0,0)||(enabled!=0&&enabled!=1)){ok=false;break;}
        if(kind==0||kind==1||kind==6)
        {
            gPublicAddress[kind][index]=AddressNumber(kind==0?ADDRESS_MARKET:kind==1?ADDRESS_BINCO:ADDRESS_AMMU,index+1);
            if(!gPublicAddress[kind][index]){ok=false;break;}
        }
        gPublicUsed[kind][index]=true;gPublicActive[kind][index]=enabled!=0;
        MapEditAssign(kind,index,v);if(kind==5)cache_get_value_name_float(i,"heading",gRepairHeading[index]);if(enabled)gPublicCount++;
    }
    cache_delete(r);
    if(gPublicCount>PUBLIC_ACTIVE_LIMIT)ok=false;
    if(ok)for(new kind;kind<7;kind++)if(MapEditDynamic(kind))for(new i;i<PUBLIC_SLOT_LIMIT;i++)if(PublicPointActive(kind,i))
    {
        new pickup,label;
        if(kind==0)
        {
            new prices[3],qty[3],owner,cash,sale;
            if(!MarketStock(i+1,prices,qty,false)||!MarketBusiness(i+1,owner,cash,sale,false)||owner!=0){ok=false;break;}
        }
        if(!MapEditMakeExterior(kind,i,gPublicPos[kind][i],pickup,label)||!MapEditMakeInterior(kind,i))
        {MapEditClearVisual(pickup,label);ok=false;break;}
        MapEditSwapExterior(kind,i,pickup,label);
    }
    if(!ok)
    {
        for(new kind;kind<7;kind++)for(new i;i<PUBLIC_SLOT_LIMIT;i++)
        {
            MapEditClearVisual(gPointPickup[kind][i],gPointLabel[kind][i]);MapEditClearInterior(kind,i);gPublicActive[kind][i]=false;
        }
        gPublicCount=0;return 0;
    }
    gMapEditReady=true;printf("[SAVANA] PUBLIC points=%d",gPublicCount);return 1;
}
stock MapEditUpdateIcons(playerid,bool:force=false)
{
    if(!CharacterReady(playerid))return 1;
    new selected[MAPEDIT_ICON_COUNT],Float:dist[MAPEDIT_ICON_COUNT],Float:x,Float:y,Float:z;
    for(new i;i<MAPEDIT_ICON_COUNT;i++)dist[i]=640.0*640.0;
    if(GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0)
    {
        GetPlayerPos(playerid,x,y,z);
        for(new kind;kind<7;kind++)if(kind!=0&&kind!=2&&MapEditDynamic(kind))for(new i;i<PUBLIC_SLOT_LIMIT;i++)if(PublicPointActive(kind,i))
        {
            new Float:dx=x-gPublicPos[kind][i][0],Float:dy=y-gPublicPos[kind][i][1],Float:d=dx*dx+dy*dy;
            if(d>=dist[MAPEDIT_ICON_COUNT-1])continue;
            for(new j;j<MAPEDIT_ICON_COUNT;j++)if(d<dist[j])
            {
                for(new k=MAPEDIT_ICON_COUNT-1;k>j;k--){dist[k]=dist[k-1];selected[k]=selected[k-1];}
                dist[j]=d;selected[j]=kind*PUBLIC_SLOT_LIMIT+i+1;break;
            }
        }
    }
    for(new i;i<MAPEDIT_ICON_COUNT;i++)if(force||selected[i]!=gMapIconIds[playerid][i])
    {
        if(gMapIconIds[playerid][i])RemovePlayerMapIcon(playerid,60+i);
        gMapIconIds[playerid][i]=selected[i];
        if(selected[i])
        {
            new kind=(selected[i]-1)/PUBLIC_SLOT_LIMIT,index=(selected[i]-1)%PUBLIC_SLOT_LIMIT;
            new icon=kind==1?45:kind==6?6:63;
            SetPlayerMapIcon(playerid,60+i,gPublicPos[kind][index][0],gPublicPos[kind][index][1],gPublicPos[kind][index][2],icon,0,MAPICON_LOCAL);
        }
    }
    gMapIconVersion[playerid]=gMapEditRevision;return 1;
}
stock MapEditIcons(playerid)
{
    SetPlayerMapIcon(playerid,37,gMedMarker[0],gMedMarker[1],gMedMarker[2],22,0,MAPICON_LOCAL);
    SetPlayerMapIcon(playerid,58,LAW_X,LAW_Y,LAW_Z,30,0,MAPICON_LOCAL);
    return MapEditUpdateIcons(playerid,true);
}
stock MapEditTick(playerid)
{
    new now=GetTickCount();
    if(now-gMapIconTick[playerid]<2000)return 1;
    gMapIconTick[playerid]=now;
    return MapEditUpdateIcons(playerid,gMapIconVersion[playerid]!=gMapEditRevision);
}
stock MapEditChanged()
{
    gMapEditRevision++;
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(IsPlayerConnected(i)&&!IsPlayerNPC(i)&&CharacterReady(i))MapEditIcons(i);
    return 1;
}
stock bool:MapEditAdmin(playerid)
{
    return AdminLevel(playerid)>=ADMIN_MOD&&AdminIdle(playerid)&&gMapEditReady&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT&&GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0;
}
stock MapEditNearest(playerid,kind,Float:radius)
{
    new result=-1;
    for(new i;i<PUBLIC_SLOT_LIMIT;i++)if(PublicPointActive(kind,i))
    {
        new Float:d=GetPlayerDistanceFromPoint(playerid,gPublicPos[kind][i][0],gPublicPos[kind][i][1],gPublicPos[kind][i][2]);
        if(d<=radius){result=i;radius=d;}
    }
    return result;
}
stock MapEditAdd(playerid,kind)
{
    if(gPublicCount>=PUBLIC_ACTIVE_LIMIT)return AdminNotice(playerid,"Aktif konum kapasitesi dolu (96).");
    if(MapEditNearest(playerid,kind,2.0)>=0)return AdminNotice(playerid,"Bu turde cok yakin bir konum zaten var.");
    new index=-1;
    for(new i=MapEditReserved(kind);i<PUBLIC_SLOT_LIMIT;i++)if(!gPublicUsed[kind][i]){index=i;break;}
    if(index<0)return AdminNotice(playerid,"Kalici konum ID kapasitesi dolu.");
    new Float:v[3],query[256],pickup,label;GetPlayerPos(playerid,v[0],v[1],v[2]);
    if(!PositionValid(v[0],v[1],v[2],0.0,0,0))return AdminNotice(playerid,"Gecersiz konum.");
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"Veritabani mesgul.");
    new Float:heading;GetPlayerFacingAngle(playerid,heading);
    mysql_format(gDB,query,sizeof query,"INSERT INTO public_service_points(kind,slot,enabled,x,y,z,heading) VALUES(%d,%d,1,%f,%f,%f,%f)",kind,index,v[0],v[1],v[2],heading);
    if(!InvSQL(query,1)||(kind==0&&!MapEditSeedMarket(index)))return AdminRollback(playerid,"Konum kaydedilemedi.");
    new code,addressKind;
    if(kind==0||kind==1||kind==6)
    {
        addressKind=kind==0?ADDRESS_MARKET:kind==1?ADDRESS_BINCO:ADDRESS_AMMU;
        code=AddressAllocate(addressKind,index+1);
        if(!code)return AdminRollback(playerid,"Mulk numarasi olusturulamadi.");
    }
    if(!AdminAudit(playerid,playerid,"public_add",kind,index))return AdminRollback(playerid,"Konum kaydedilemedi.");
    if(!MapEditMakeExterior(kind,index,v,pickup,label,code)||!MapEditMakeInterior(kind,index,code))
    {MapEditClearVisual(pickup,label);MapEditClearInterior(kind,index);return AdminRollback(playerid,"Marker olusturulamadi.");}
    if(!InvSQL("COMMIT"))
    {MapEditClearVisual(pickup,label);MapEditClearInterior(kind,index);return AdminRollback(playerid,"Konum kaydedilemedi.");}
    if(code){AddressCommitted(code,addressKind,index+1);gPublicAddress[kind][index]=code;}
    MapEditAssign(kind,index,v);if(kind==5)gRepairHeading[index]=heading;MapEditSwapExterior(kind,index,pickup,label);
    gPublicUsed[kind][index]=true;gPublicActive[kind][index]=true;gPublicCount++;MapEditChanged();
    if(code)SendClientMessage(playerid,COLOR_INFO,"Savana | %s ID %d | Mulk #%d eklendi.",gMapEditNames[kind],index+1,code);
    else SendClientMessage(playerid,COLOR_INFO,"Savana | %s #%d kalici olarak eklendi.",gMapEditNames[kind],index+1);
    return 1;
}
stock bool:MapEditOccupied(kind,index)
{
    if(kind!=0&&kind!=1&&kind!=6)return false;
    new world=(kind==0?MARKET_WORLD:kind==1?BINCO_WORLD:AMMU_WORLD)+index+1;
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(IsPlayerConnected(i)&&!IsPlayerNPC(i)&&CharacterReady(i))
    {
        if(GetPlayerVirtualWorld(i)==world||gPositionWorld[i]==world||(kind==1&&gBincoFitting[i]&&gBincoWorld[i]==world))return true;
    }
    return false;
}
stock MapEditDelete(playerid,kind,index)
{
    if(!PublicPointActive(kind,index)||MapEditNearest(playerid,kind,4.0)!=index)return AdminNotice(playerid,"Konum degisti; yeniden sec.");
    if(MapEditOccupied(kind,index))return AdminNotice(playerid,"Iceride oyuncu var. Once disari cikmalarini bekle.");
    new query[400];
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"Veritabani mesgul.");
    mysql_format(gDB,query,sizeof query,"UPDATE public_service_points SET enabled=0 WHERE kind=%d AND slot=%d AND enabled=1",kind,index);
    if(!InvSQL(query,1))return AdminRollback(playerid,"Konum silinemedi.");
    if(kind==0||kind==1||kind==6)
    {
        new world=(kind==0?MARKET_WORLD:kind==1?BINCO_WORLD:AMMU_WORLD)+index+1;
        mysql_format(gDB,query,sizeof query,"UPDATE character_positions SET x=%f,y=%f,z=%f,world_id=0,interior_id=0 WHERE world_id=%d",gPublicPos[kind][index][0],gPublicPos[kind][index][1],gPublicPos[kind][index][2],world);
        if(!InvSQL(query))return AdminRollback(playerid,"Oyuncu konumlari tasinamadi.");
    }
    if(!AdminAudit(playerid,playerid,"public_delete",kind,index)||!InvSQL("COMMIT"))return AdminRollback(playerid,"Konum silinemedi.");
    MapEditClearVisual(gPointPickup[kind][index],gPointLabel[kind][index]);MapEditClearInterior(kind,index);
    gPublicActive[kind][index]=false;gPublicCount--;MapEditChanged();
    return AdminNotice(playerid,"Konum kaldirildi. Eski ID tekrar kullanilmaz.");
}
stock MapEditSelection(playerid,kind,index)
{
    gMapEditKind[playerid]=kind+1;gMapEditIndex[playerid]=index;gMapEditGen[playerid]=gGeneration[playerid];gMapEditRev[playerid]=gMapEditRevision;
    return 1;
}
stock bool:MapEditSelectionValid(playerid)
{
    return gMapEditKind[playerid]!=0&&gMapEditGen[playerid]==gGeneration[playerid]&&gMapEditRev[playerid]==gMapEditRevision;
}
stock MapEditSave(playerid)
{
    new kind=gMapEditKind[playerid]-1,index=gMapEditIndex[playerid],Float:old[3],Float:v[3],query[300],pickup,label;
    if(!MapEditSelectionValid(playerid)||!MapEditCoords(kind,index,old))return AdminNotice(playerid,"Secim degisti; yeniden /markerduzenle.");
    if(kind==4&&HospitalClientReady(playerid))return AdminNotice(playerid,"Tedavi noktasi hastane icinde sabit.");
    GetPlayerPos(playerid,v[0],v[1],v[2]);
    if(!PositionValid(v[0],v[1],v[2],0.0,0,0))return AdminNotice(playerid,"Gecersiz konum.");
    if(MapEditDynamic(kind))
    {
        new other=MapEditNearest(playerid,kind,2.0);
        if(other>=0&&other!=index)return AdminNotice(playerid,"Bu turde cok yakin baska konum var.");
    }
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"Veritabani mesgul.");
    new Float:heading;GetPlayerFacingAngle(playerid,heading);
    if(MapEditDynamic(kind))mysql_format(gDB,query,sizeof query,"UPDATE public_service_points SET x=%f,y=%f,z=%f,heading=%f WHERE kind=%d AND slot=%d AND enabled=1",v[0],v[1],v[2],heading,kind,index);
    else mysql_format(gDB,query,sizeof query,"INSERT INTO map_markers(kind,marker_index,x,y,z) VALUES(%d,%d,%f,%f,%f) ON DUPLICATE KEY UPDATE x=VALUES(x),y=VALUES(y),z=VALUES(z)",kind,index,v[0],v[1],v[2]);
    if(!InvSQL(query)||!AdminAudit(playerid,playerid,"marker_move",kind,index))return AdminRollback(playerid,"Marker kaydedilemedi.");
    if(!MapEditMakeExterior(kind,index,v,pickup,label))return AdminRollback(playerid,"Yeni marker olusturulamadi.");
    if(!InvSQL("COMMIT")){MapEditClearVisual(pickup,label);return AdminRollback(playerid,"Marker kaydedilemedi.");}
    MapEditSwapExterior(kind,index,pickup,label);MapEditAssign(kind,index,v);if(kind==5)gRepairHeading[index]=heading;gMapEditKind[playerid]=0;MapEditChanged();
    return AdminNotice(playerid,"Marker konumu kaydedildi.");
}
stock MapEditList(playerid,filter)
{
    new list[4096],line[80],Float:v[3];
    gMapListCount[playerid]=0;gMapEditKind[playerid]=0;gMapEditGen[playerid]=gGeneration[playerid];gMapEditRev[playerid]=gMapEditRevision;
    for(new kind;kind<7;kind++)if(filter<0||kind==filter)for(new i;i<MapEditCount(kind);i++)if(MapEditCoords(kind,i,v))
    {
        if(gMapListCount[playerid]>=MAPEDIT_LIST_LIMIT)break;
        gMapListIds[playerid][gMapListCount[playerid]++]=kind*PUBLIC_SLOT_LIMIT+i;
        if(kind==0||kind==1||kind==6)format(line,sizeof line,"%s #%d (ID %d, %.0f, %.0f)\n",gMapEditNames[kind],gPublicAddress[kind][i],i+1,v[0],v[1]);
        else format(line,sizeof line,"%s #%d (%.0f, %.0f)\n",gMapEditNames[kind],i+1,v[0],v[1]);
        strcat(list,line,sizeof list);
    }
    if(!gMapListCount[playerid])return AdminNotice(playerid,"Bu turde aktif konum yok.");
    ShowPlayerDialog(playerid,MAPEDIT_DIALOG,DIALOG_STYLE_LIST,"Savana | Marker sec",list,"Sec","Iptal");return 1;
}
stock MapEditCommand(playerid,const cmdtext[])
{
    if(!strcmp(cmdtext,"/markeriptal",true)){gMapEditKind[playerid]=0;return AdminNotice(playerid,"Marker duzenleme iptal.");}
    if(!strcmp(cmdtext,"/markerduzenle",true)||!strcmp(cmdtext,"/markerkaydet",true))
    {
        if(!MapEditAdmin(playerid))return AdminNotice(playerid,"Yetki ve uygun dis mekan gerekli.");
        if(!strcmp(cmdtext,"/markerkaydet",true))return MapEditSave(playerid);
        return MapEditList(playerid,-1);
    }
    for(new kind;kind<7;kind++)if(MapEditDynamic(kind))
    {
        if(!strcmp(cmdtext,gMapEditAdd[kind],true))
        {
            if(!MapEditAdmin(playerid))return AdminNotice(playerid,"Yetki ve uygun dis mekan gerekli.");
            return MapEditAdd(playerid,kind);
        }
        if(!strcmp(cmdtext,gMapEditMove[kind],true))
        {
            if(!MapEditAdmin(playerid))return AdminNotice(playerid,"Yetki ve uygun dis mekan gerekli.");
            return MapEditList(playerid,kind);
        }
        if(!strcmp(cmdtext,gMapEditDelete[kind],true)||(kind==2&&!strcmp(cmdtext,"/benzilsil",true)))
        {
            if(!MapEditAdmin(playerid))return AdminNotice(playerid,"Yetki ve uygun dis mekan gerekli.");
            new index=MapEditNearest(playerid,kind,4.0);
            if(index<0)return AdminNotice(playerid,"Yakinda bu turde konum yok.");
            MapEditSelection(playerid,kind,index);
            ShowPlayerDialog(playerid,MAPEDIT_DELETE_DIALOG,DIALOG_STYLE_MSGBOX,"Savana | Konum sil","Bu konum kalici olarak kaldirilsin mi?","Sil","Iptal");return 1;
        }
    }
    return 0;
}
stock MapEditDialog(playerid,dialogid,response,listitem)
{
    if(dialogid!=MAPEDIT_DIALOG&&dialogid!=MAPEDIT_DELETE_DIALOG)return 0;
    if(!response){gMapEditKind[playerid]=0;return 1;}
    if(!MapEditAdmin(playerid)||gMapEditGen[playerid]!=gGeneration[playerid]||gMapEditRev[playerid]!=gMapEditRevision)return AdminNotice(playerid,"Liste degisti; yeniden sec.");
    if(dialogid==MAPEDIT_DELETE_DIALOG)
    {
        if(!MapEditSelectionValid(playerid))return 1;
        new kind=gMapEditKind[playerid]-1,index=gMapEditIndex[playerid];gMapEditKind[playerid]=0;
        if(!MapEditDynamic(kind))return 1;
        return MapEditDelete(playerid,kind,index);
    }
    if(listitem<0||listitem>=gMapListCount[playerid])return 1;
    new key=gMapListIds[playerid][listitem],kind=key/PUBLIC_SLOT_LIMIT,index=key%PUBLIC_SLOT_LIMIT;
    MapEditSelection(playerid,kind,index);
    return AdminNotice(playerid,"Yeni konuma git ve /markerkaydet yaz. /markeriptal");
}
