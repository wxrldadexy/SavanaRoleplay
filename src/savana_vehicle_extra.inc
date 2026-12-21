// Persistent owner parking and timed, session-bound vehicle operations.
new gVehOpTimer[MAX_PLAYERS],gVehOpToken[MAX_PLAYERS],gVehOpKind[MAX_PLAYERS],gVehOpId[MAX_PLAYERS];
new gVehicleGps[MAX_PLAYERS];
stock bool:VehicleTimedBusy(playerid){return gVehOpKind[playerid]!=0;}
stock VehicleTimedCancel(playerid,bool:release=true)
{
    if(gVehOpTimer[playerid])KillTimer(gVehOpTimer[playerid]);gVehOpTimer[playerid]=0;
    if(gVehOpKind[playerid]==2&&release&&IsPlayerConnected(playerid)&&!MedicalBlocked(playerid))TogglePlayerControllable(playerid,true);
    gVehOpKind[playerid]=0;gVehOpId[playerid]=0;gVehOpToken[playerid]++;
    return 1;
}
stock VehicleById(id)
{
    for(new i;i<VEH_LIMIT;i++)if(gVehicles[i][V_DB]==id&&id>0)return i;
    return -1;
}
stock VehicleWindowEmote(playerid,item,mask)
{
    if(item==4)return RPChatSend(playerid,RP_ME,mask?"Aracın camlarını kontrol panelini kullanarak aşağı indirir.":"Aracın açık camlarını kontrol panelini kullanarak kapatır.",true);
    new const names[][]={"Sürücü tarafındaki camı","Sağ ön yolcu camını","Sol arka yolcu camını","Sağ arka yolcu camını"};
    new line[100],part[40],verb[32];for(new k;names[item][k]&&k<sizeof part-1;k++)part[k]=names[item][k];new const verbs[][]={"yukarı kaldırır","aşağı indirir"};new which=(mask&(1<<item))?1:0;for(new k;verbs[which][k]&&k<sizeof verb-1;k++)verb[k]=verbs[which][k];RPChatTurkish(part);RPChatTurkish(verb);format(line,sizeof line,"%s %s.",part,verb);
    return RPChatSend(playerid,RP_ME,line,true);
}
forward VehicleTimedEnd(playerid,generation,token);
public VehicleTimedEnd(playerid,generation,token)
{
    if(!IsPlayerConnected(playerid)||gGeneration[playerid]!=generation||gVehOpToken[playerid]!=token)return 1;
    new kind=gVehOpKind[playerid],slot=VehicleById(gVehOpId[playerid]);
    gVehOpTimer[playerid]=0;VehicleTimedCancel(playerid);
    if(slot<0||!CharacterReady(playerid)||MedicalBlocked(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_DRIVER||
        GetPlayerVehicleID(playerid)!=gVehicles[slot][V_ID]||!VehicleHasKey(playerid,slot))return VehicleNotice(playerid,"Islem iptal edildi.");
    if(kind==1)
    {
        VehicleSampleHealth(slot);
        if(gVehicles[slot][V_HP]<VEH_BREAK_HEALTH)return VehicleBreakMessage(playerid);
        if(gVehicles[slot][V_ENGINE]||gVehicles[slot][V_FUEL]<=0.0||BillingRestricted(2,gVehicles[slot][V_DB],gVehicles[slot][V_OWNER]))return VehicleNotice(playerid,"Motor calistirilamadi.");
        gVehicles[slot][V_ENGINE]=1;VehicleApply(slot);
        RPChatSend(playerid,RP_DO,"Motorun çalışmasıyla birlikte araçtan hafif bir motor sesi duyulur.",true);
        return 1;
    }
    if(kind==2)return VehicleRepair(playerid,slot);
    return 1;
}
stock VehicleStartDelayed(playerid,slot)
{
    VehicleSampleHealth(slot);if(gVehicles[slot][V_HP]<VEH_BREAK_HEALTH)return VehicleBreakMessage(playerid);
    if(VehicleTimedBusy(playerid)||BillingRestricted(2,gVehicles[slot][V_DB],gVehicles[slot][V_OWNER]))return VehicleNotice(playerid,"Islem devam ediyor veya arac vergi kisitlamasinda.");
    RPChatSend(playerid,RP_ME,"Kontağı çevirerek aracın motorunu çalıştırmaya çalışır.",true);
    gVehOpKind[playerid]=1;gVehOpId[playerid]=gVehicles[slot][V_DB];
    gVehOpTimer[playerid]=SetTimerEx("VehicleTimedEnd",4500,false,"iii",playerid,gGeneration[playerid],++gVehOpToken[playerid]);
    if(!gVehOpTimer[playerid])return VehicleTimedCancel(playerid);
    return VehicleClose(playerid);
}
stock VehicleRepairDelayed(playerid,slot)
{
    if(VehicleTimedBusy(playerid))return VehicleNotice(playerid,"Tamir devam ediyor.");
    VehicleCapture(slot,false);
    if(!VehicleNeedsRepair(slot))return VehicleNotice(playerid,"Arac zaten saglam.");
    if(!gBankReady[playerid]||gBankCash[playerid]<VEH_REPAIR_PRICE)return VehicleNotice(playerid,"Onarim icin $250 nakit gerekiyor.");
    new nearest=VehicleRepairPoint(playerid,slot);
    if(nearest<0||!VehicleRepairStopped(slot))return VehicleNotice(playerid,"Tamir noktasina yaklasin ve durun.");
    new vid=gVehicles[slot][V_ID];
    new Float:x,Float:y,Float:z,Float:heading=VehicleRepairHeading(nearest);
    GetVehiclePos(vid,x,y,z);
    new Float:nx=x-floatsin(heading,degrees),Float:ny=y+floatcos(heading,degrees);
    for(new other=1;other<MAX_VEHICLES;other++)if(other!=vid&&IsValidVehicle(other)&&GetVehicleVirtualWorld(other)==0)
    {
        new Float:ox,Float:oy,Float:oz;GetVehiclePos(other,ox,oy,oz);
        if(floatabs(oz-z)<2.0&&(ox-nx)*(ox-nx)+(oy-ny)*(oy-ny)<9.0)
            return VehicleNotice(playerid,"Tamir alani dolu.");
    }
    gVehOpKind[playerid]=2;gVehOpId[playerid]=gVehicles[slot][V_DB];
    TogglePlayerControllable(playerid,false);
    SetVehicleVelocity(vid,0.0,0.0,0.0);
    SetVehiclePos(vid,nx,ny,z);SetVehicleZAngle(vid,heading);
    SetVehicleVelocity(vid,0.0,0.0,0.0);
    VehicleCapture(slot,false);
    gVehOpTimer[playerid]=SetTimerEx("VehicleTimedEnd",5000,false,"iii",playerid,gGeneration[playerid],++gVehOpToken[playerid]);
    if(!gVehOpTimer[playerid])return VehicleTimedCancel(playerid);
    return VehicleNotice(playerid,"Arac tamir ediliyor (5 saniye).");
}
stock VehicleParkPersistent(playerid,slot)
{
    if(gVehicles[slot][V_OWNER]!=gCharId[playerid]||VehicleTimedBusy(playerid)||gVehicles[slot][V_CITY_IMPOUND]||gVehicles[slot][V_TAX_SEIZED])return VehicleNotice(playerid,"Arac sahibi ve bos islem gerekli.");
    new vid=gVehicles[slot][V_ID],q[192];
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(i!=playerid&&IsPlayerConnected(i)&&IsPlayerInAnyVehicle(i)&&GetPlayerVehicleID(i)==vid)return VehicleNotice(playerid,"Once yolcular aractan inmeli.");
    VehicleCapture(slot,false);
    if(!InvSQL("START TRANSACTION"))return VehicleNotice(playerid,"Veritabani mesgul.");
    new old=gVehicles[slot][V_LOCK];gVehicles[slot][V_LOCK]=1;
    mysql_format(gDB,q,sizeof q,"UPDATE character_vehicles SET parked=1 WHERE id=%d AND owner_character_id=%d AND parked=0 AND tax_seized=0",gVehicles[slot][V_DB],gCharId[playerid]);
    if(!VehicleWrite(slot)||!InvSQL(q,1)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");gVehicles[slot][V_LOCK]=old;return VehicleNotice(playerid,"Park kaydedilemedi.");}
    gVehicles[slot][V_PARKED]=1;gVehicles[slot][V_DIRTY]=false;
    VehicleClose(playerid);
    if(GetPlayerVehicleID(playerid)==vid)RemovePlayerFromVehicle(playerid);
    VehicleFlashCancel(slot);gVehRuntimeSlot[vid]=0;gVehicles[slot][V_ID]=0;DestroyVehicle(vid);
    return VehicleNotice(playerid,"Arac park edildi. Telefon > Araclarim.");
}
stock VehicleUnpark(playerid,slot)
{
    if(slot<0||gVehicles[slot][V_OWNER]!=gCharId[playerid]||!gVehicles[slot][V_PARKED]||gVehicles[slot][V_CITY_IMPOUND]||gVehicles[slot][V_TAX_SEIZED]||BillingRestricted(2,gVehicles[slot][V_DB],gCharId[playerid]))return PhoneNotice(playerid,"Arac cikarilamaz.");
    if(IsValidVehicle(gVehicles[slot][V_ID]))return PhoneNotice(playerid,"Arac zaten haritada.");
    new Float:x,Float:y,Float:z;
    for(new i;i<VEH_LIMIT;i++)if(gVehicles[i][V_DB]&&IsValidVehicle(gVehicles[i][V_ID])&&GetVehicleVirtualWorld(gVehicles[i][V_ID])==0)
    {
        GetVehiclePos(gVehicles[i][V_ID],x,y,z);
        if(floatabs(x-gVehicles[slot][V_X])<3.0&&floatabs(y-gVehicles[slot][V_Y])<3.0&&floatabs(z-gVehicles[slot][V_Z])<3.0)return PhoneNotice(playerid,"Park noktasi dolu.");
    }
    if(!VehicleCreateSlot(slot))return PhoneNotice(playerid,"Arac olusturulamadi.");
    new q[160];mysql_format(gDB,q,sizeof q,"UPDATE character_vehicles SET parked=0 WHERE id=%d AND owner_character_id=%d AND parked=1",gVehicles[slot][V_DB],gCharId[playerid]);
    if(!InvSQL(q,1)){new vid=gVehicles[slot][V_ID];DestroyVehicle(vid);gVehRuntimeSlot[vid]=0;gVehicles[slot][V_ID]=0;return PhoneNotice(playerid,"Arac kaydi guncellenemedi.");}
    gVehicles[slot][V_PARKED]=0;VehicleNotice(playerid,"Arac son park konumunda olusturuldu.");return 1;
}
stock VehicleEntryInfo(playerid)
{
    new slot=VehicleSlot(GetPlayerVehicleID(playerid));
    if(slot<0)return 1;
    new q[160],name[25]="Bilinmiyor";
    mysql_format(gDB,q,sizeof q,"SELECT character_name FROM characters WHERE id=%d",gVehicles[slot][V_OWNER]);
    new Cache:r=mysql_query(gDB,q);if(r!=MYSQL_INVALID_CACHE){if(cache_num_rows()==1)cache_get_value_name(0,"character_name",name,sizeof name);cache_delete(r);}
    new display[25];CharDisplayName(name,display,sizeof display);
    SendClientMessage(playerid,0x91C0D5FF,"ARAC: Bu arac %s adli kisiye kayitlidir.",display);
    SendClientMessage(playerid,0xE9E4D8FF,"ARAC: Plaka SVN%05d | Vergi borcu: $%d | Gunluk vergi: $%d | Sigorta: Yok",gVehicles[slot][V_PLATE],BillingDebt(2,gVehicles[slot][V_DB],gVehicles[slot][V_OWNER]),BillingVehicleRate(slot));
    return 1;
}
stock PhoneVehicleList(playerid)
{
    new row[220],data[1500]="[",count;
    for(new i;i<VEH_LIMIT;i++)if(gVehicles[i][V_DB]&&gVehicles[i][V_OWNER]==gCharId[playerid])
    {
        format(row,sizeof row,"%s{\"id\":%d,\"name\":\"%s\",\"plate\":%d,\"fuel\":%d,\"km\":%d,\"parked\":%d,\"blocked\":%d,\"tax\":%d}",count++?",":"",gVehicles[i][V_DB],gVehNames[VehicleCatalogue(gVehicles[i][V_MODEL])],gVehicles[i][V_PLATE],floatround(gVehicles[i][V_FUEL]),floatround(gVehicles[i][V_KM]),gVehicles[i][V_PARKED],_: (gVehicles[i][V_TAX_SEIZED]||gVehicles[i][V_CITY_IMPOUND]||BillingRestricted(2,gVehicles[i][V_DB],gCharId[playerid])),BillingDebt(2,gVehicles[i][V_DB],gCharId[playerid]));
        strcat(data,row,sizeof data);
    }
    strcat(data,"]",sizeof data);CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:myvehicles",CEF_STR(data));return 1;
}
stock PhoneVehicleAction(playerid,action,id)
{
    new slot=VehicleById(id);
    if(action==27)return PhoneVehicleList(playerid);
    if(action==30){RemovePlayerMapIcon(playerid,54);gVehicleGps[playerid]=0;return PhoneVehicleList(playerid);}
    if(slot<0||gVehicles[slot][V_OWNER]!=gCharId[playerid]){PhoneVehicleList(playerid);return PhoneNotice(playerid,"Arac bulunamadi.");}
    if(action==28)VehicleUnpark(playerid,slot);
    if(action==29)
    {
        VehicleCapture(slot,false);RemovePlayerMapIcon(playerid,54);
        SetPlayerMapIcon(playerid,54,gVehicles[slot][V_X],gVehicles[slot][V_Y],gVehicles[slot][V_Z],0,0x71E4D3FF,MAPICON_GLOBAL);
        gVehicleGps[playerid]=id;PhoneNotice(playerid,"Arac konumu haritada isaretlendi.");
    }
    return PhoneVehicleList(playerid);
}
