// Persistent positions for built-in public markers only. Private houses/businesses excluded.
#define MAPEDIT_LIMIT (48)
#define MAPEDIT_DIALOG (4933)
new bool:gMapEditReady;
new gMapEditKind[MAX_PLAYERS],gMapEditIndex[MAX_PLAYERS],gMapEditGen[MAX_PLAYERS];
new const gMapEditNames[][]={"market","binco","benzin","polis","hastane","tamirhane"};
stock MapEditCount(kind)
{
    switch(kind)
    {
        case 0:return MARKET_COUNT;
        case 1:return sizeof gBincoDoors;
        case 2:return sizeof gFuelStations;
        case 3,4:return 1;
        case 5:return sizeof gRepairStations;
    }
    return 0;
}
stock bool:MapEditCoords(kind,index, Float:out[3])
{
    if(index<0||index>=MapEditCount(kind))return false;
    for(new j;j<3;j++)
    {
        switch(kind)
        {
            case 0:out[j]=gMarketPos[index][j];
            case 1:out[j]=gBincoDoors[index][j];
            case 2:out[j]=gFuelStations[index][j];
            case 3:out[j]=gLawMarker[j];
            case 4:out[j]=gMedMarker[j];
            case 5:out[j]=gRepairStations[index][j];
        }
    }
    return true;
}
stock MapEditAssign(kind,index,const Float:v[3])
{
    for(new j;j<3;j++)
    {
        switch(kind)
        {
            case 0:gMarketPos[index][j]=v[j];
            case 1:gBincoDoors[index][j]=v[j];
            case 2:gFuelStations[index][j]=v[j];
            case 3:gLawMarker[j]=v[j];
            case 4:gMedMarker[j]=v[j];
            case 5:gRepairStations[index][j]=v[j];
        }
    }
    return 1;
}
stock MapEditLoad()
{
    gMapEditReady=false;
    if(!DatabaseReady())return 0;
    new Cache:r=mysql_query(gDB,"SELECT kind,marker_index,x,y,z FROM map_markers UNION ALL SELECT 5,marker_index,x,y,z FROM repair_markers ORDER BY kind,marker_index LIMIT 49");
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return 0;}
    new rows=cache_num_rows(),bool:ok=rows<=MAPEDIT_LIMIT;
    if(ok)for(new i;i<rows;i++)
    {
        new kind,index,Float:v[3];
        cache_get_value_name_int(i,"kind",kind);cache_get_value_name_int(i,"marker_index",index);cache_get_value_name_float(i,"x",v[0]);cache_get_value_name_float(i,"y",v[1]);cache_get_value_name_float(i,"z",v[2]);
        if(index<0||index>=MapEditCount(kind)||!PositionValid(v[0],v[1],v[2],0.0,0,0)){ok=false;break;}
        MapEditAssign(kind,index,v);
    }
    cache_delete(r);gMapEditReady=ok;return ok;
}
stock MapEditIcons(playerid)
{
    BincoIcons(playerid);
    SetPlayerMapIcon(playerid,36,gFuelStations[0][0],gFuelStations[0][1],gFuelStations[0][2],27,0,MAPICON_LOCAL);
    VehicleServiceIcons(playerid);
    SetPlayerMapIcon(playerid,37,gMedMarker[0],gMedMarker[1],gMedMarker[2],22,0,MAPICON_LOCAL);
    SetPlayerMapIcon(playerid,58,LAW_X,LAW_Y,LAW_Z,30,0,MAPICON_LOCAL);
    for(new i;i<MARKET_COUNT;i++)SetPlayerMapIcon(playerid,60+i,gMarketPos[i][0],gMarketPos[i][1],gMarketPos[i][2],17,0,MAPICON_LOCAL);
    return 1;
}
stock MapEditRefresh(kind,index,const Float:v[3])
{
    // Create replacement before destroying the previous marker.
    new pickup,Text3D:label,Text3D:second;
    switch(kind)
    {
        case 0:
        {
            pickup=CreatePickup(1239,1,v[0],v[1],v[2]-0.5,0);
            label=Create3DTextLabel(gMarketNames[index],0xD2B578FF,v[0],v[1],v[2]+0.5,20.0,0);
            second=Create3DTextLabel("Devlet Marketi | Y",0xE5DCCAFF,v[0],v[1],v[2]+0.2,15.0,0);
            if(pickup==-1||label==Text3D:INVALID_3DTEXT_ID||second==Text3D:INVALID_3DTEXT_ID)
            {
                if(pickup!=-1)DestroyPickup(pickup);if(label!=Text3D:INVALID_3DTEXT_ID)Delete3DTextLabel(label);if(second!=Text3D:INVALID_3DTEXT_ID)Delete3DTextLabel(second);return 0;
            }
            DestroyPickup(gMarketPickup[index]);Delete3DTextLabel(gMarketNameLabel[index]);Delete3DTextLabel(gMarketActionLabel[index]);gMarketPickup[index]=pickup;gMarketNameLabel[index]=label;gMarketActionLabel[index]=second;
        }
        case 1,2,3,4,5:
        {
            pickup=CreatePickup(kind==4?1240:1239,1,v[0],v[1],v[2]-(kind==1?0.5:0.0),0);
            if(kind==1)label=Create3DTextLabel("BINCO | Y",0xF3BB63FF,v[0],v[1],v[2]+0.35,12.0,0);
            else if(kind==2)label=Create3DTextLabel("Benzinlik | /benzinal",0xD2B578FF,v[0],v[1],v[2]+0.5,18.0,0);
            else if(kind==3)label=Create3DTextLabel("Savana | LSPD\n/gorev",COLOR_INFO,v[0],v[1],v[2]+0.5,10.0,0);
            else if(kind==5)label=Create3DTextLabel("Tamirhane | /aractamir ($250)",0xD2B578FF,v[0],v[1],v[2]+0.5,18.0,0);
            else label=Create3DTextLabel("All Saints General Hospital\nY - Tedavi ($3000 / 5 dk)",0xD8B474FF,v[0],v[1],v[2]+0.7,12.0,0,true);
            if(pickup==-1||label==Text3D:INVALID_3DTEXT_ID){if(pickup!=-1)DestroyPickup(pickup);if(label!=Text3D:INVALID_3DTEXT_ID)Delete3DTextLabel(label);return 0;}
            switch(kind)
            {
                case 1:{DestroyPickup(gBincoPickup[index]);Delete3DTextLabel(gBincoLabel[index]);gBincoPickup[index]=pickup;gBincoLabel[index]=label;}
                case 2:{DestroyPickup(gFuelPickup[index]);Delete3DTextLabel(gFuelLabel[index]);gFuelPickup[index]=pickup;gFuelLabel[index]=label;}
                case 3:{DestroyPickup(gLawPickup);Delete3DTextLabel(gLawLabel);gLawPickup=pickup;gLawLabel=label;}
                case 5:{DestroyPickup(gRepairPickup[index]);Delete3DTextLabel(gRepairLabel[index]);gRepairPickup[index]=pickup;gRepairLabel[index]=label;}
                case 4:{DestroyPickup(gMedPickup);Delete3DTextLabel(gMedLabel);gMedPickup=pickup;gMedLabel=label;}
            }
        }
    }
    return 1;
}
stock MapEditCommand(playerid,const cmdtext[])
{
    new bool:save=!strcmp(cmdtext,"/markerkaydet",true),bool:cancel=!strcmp(cmdtext,"/markeriptal",true);
    if(!save&&!cancel&&strcmp(cmdtext,"/markerduzenle",true))return 0;
    if(AdminLevel(playerid)<ADMIN_MOD||!AdminIdle(playerid)||!gMapEditReady||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return AdminNotice(playerid,"Yetki ve uygun dis mekan gerekli.");
    if(cancel){gMapEditKind[playerid]=0;return AdminNotice(playerid,"Marker duzenleme iptal.");}
    if(save)
    {
        new kind=gMapEditKind[playerid]-1,index=gMapEditIndex[playerid],Float:old[3],Float:v[3],query[300];
        if(gMapEditGen[playerid]!=gGeneration[playerid]||!MapEditCoords(kind,index,old))return AdminNotice(playerid,"Once /markerduzenle.");
        GetPlayerPos(playerid,v[0],v[1],v[2]);
        if(!PositionValid(v[0],v[1],v[2],0.0,0,0))return AdminNotice(playerid,"Gecersiz konum.");
        if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"Veritabani mesgul.");
        if(kind==5)mysql_format(gDB,query,sizeof query,"INSERT INTO repair_markers(marker_index,x,y,z) VALUES(%d,%f,%f,%f) ON DUPLICATE KEY UPDATE x=VALUES(x),y=VALUES(y),z=VALUES(z)",index,v[0],v[1],v[2]);
        else mysql_format(gDB,query,sizeof query,"INSERT INTO map_markers(kind,marker_index,x,y,z) VALUES(%d,%d,%f,%f,%f) ON DUPLICATE KEY UPDATE x=VALUES(x),y=VALUES(y),z=VALUES(z)",kind,index,v[0],v[1],v[2]);
        if(!InvSQL(query)||!AdminAudit(playerid,playerid,"marker_move",kind,index))return AdminRollback(playerid,"Marker kaydedilemedi.");
        if(!MapEditRefresh(kind,index,v))return AdminRollback(playerid,"Yeni marker olusturulamadi.");
        if(!InvSQL("COMMIT")){InvSQL("ROLLBACK");MapEditRefresh(kind,index,old);return AdminNotice(playerid,"Marker kaydedilemedi.");}
        MapEditAssign(kind,index,v);gMapEditKind[playerid]=0;
        for(new i,limit=PlayerSlotLimit();i<limit;i++)if(IsPlayerConnected(i)&&!IsPlayerNPC(i)&&CharacterReady(i))MapEditIcons(i);
        return AdminNotice(playerid,"Marker konumu kaydedildi.");
    }
    new list[2048],line[100],Float:v[3];
    for(new k;k<sizeof gMapEditNames;k++)for(new i;i<MapEditCount(k);i++)
    {
        MapEditCoords(k,i,v);
        format(line,sizeof line,"%s #%d (%.0f, %.0f)\n",gMapEditNames[k],i+1,v[0],v[1]);strcat(list,line,sizeof list);
    }
    gMapEditKind[playerid]=0;gMapEditGen[playerid]=gGeneration[playerid];
    ShowPlayerDialog(playerid,MAPEDIT_DIALOG,DIALOG_STYLE_LIST,"Savana | Marker sec",list,"Sec","Iptal");return 1;
}
stock MapEditDialog(playerid,dialogid,response,listitem)
{
    if(dialogid!=MAPEDIT_DIALOG)return 0;
    if(!response||listitem<0||gMapEditGen[playerid]!=gGeneration[playerid]||AdminLevel(playerid)<ADMIN_MOD||!AdminIdle(playerid))return 1;
    for(new k;k<sizeof gMapEditNames;k++)
    {
        if(listitem<MapEditCount(k)){gMapEditKind[playerid]=k+1;gMapEditIndex[playerid]=listitem;return AdminNotice(playerid,"Yeni konuma git ve /markerkaydet yaz. /markeriptal");}
        listitem-=MapEditCount(k);
    }
    return 1;
}
