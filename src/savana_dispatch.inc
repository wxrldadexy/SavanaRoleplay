// Savana roleplay dispatch. Server-owned calls; the passive HUD cannot assign GPS.
// Kinds: 1 = 112, 2 = reported gunshot, 3 = injured officer, 4 = shared backup.
#define DISPATCH_CAPACITY (48)
#define DISPATCH_VISIBLE (3)
#define DISPATCH_POLICE (1)
#define DISPATCH_EMS (2)
#define DISPATCH_GPS_CODE (-4)
new gDispatchSequence;
new gDispatchNumber[DISPATCH_CAPACITY],gDispatchKind[DISPATCH_CAPACITY],gDispatchTime[DISPATCH_CAPACITY],gDispatchUntil[DISPATCH_CAPACITY],gDispatchSource[DISPATCH_CAPACITY],gDispatchSourceGen[DISPATCH_CAPACITY],gDispatchMask[DISPATCH_CAPACITY];
new Float:gDispatchPosition[DISPATCH_CAPACITY][3];
new gDispatchPending[MAX_PLAYERS][DISPATCH_CAPACITY],gDispatchDisplay[MAX_PLAYERS][DISPATCH_VISIBLE],gDispatchShotLast[MAX_PLAYERS],gDispatchBackupLast[MAX_PLAYERS],gDispatchBrowser[MAX_PLAYERS];
stock DispatchRole(playerid)
{
    if(!AdminTarget(playerid)||MedicalBlocked(playerid)||LawRestricted(playerid))return 0;
    if(LawOnDuty(playerid))return DISPATCH_POLICE;
    if(BetaMedicOn(playerid)&&gFacRank[playerid]>=2)return DISPATCH_EMS;
    return 0;
}
stock bool:DispatchLive(slot,now)
{
    if(!gDispatchNumber[slot]||gDispatchUntil[slot]<=now)return false;
    if(gDispatchKind[slot]==1||gDispatchKind[slot]==3)
    {
        new p=gDispatchSource[slot];
        if(!AdminTarget(p)||gGeneration[p]!=gDispatchSourceGen[slot]||!MedicalIsDown(p)||GetPlayerInterior(p)!=0||GetPlayerVirtualWorld(p)!=0)return false;
        if(gDispatchKind[slot]==1&&(!gMedRequest[p]||gMedRequest[p]<=now||gMedAssigned[p]))return false;
    }
    return true;
}
stock DispatchPick(playerid,after=0)
{
    new role=DispatchRole(playerid),slot=-1,now=gettime();
    if(!role)return -1;
    for(new s;s<DISPATCH_CAPACITY;s++)
    {
        if(!gDispatchPending[playerid][s]||gDispatchPending[playerid][s]!=gDispatchNumber[s]||!(gDispatchMask[s]&role)||!DispatchLive(s,now))continue;
        if(after&&gDispatchNumber[s]>=after)continue;
        if(slot<0||gDispatchNumber[s]>gDispatchNumber[slot])slot=s;
    }
    return slot;
}
stock DispatchRefresh(playerid,force=0)
{
    if(!gHudPage[playerid]){gDispatchBrowser[playerid]=0;return 1;}
    new slots[DISPATCH_VISIBLE],ids[DISPATCH_VISIBLE],last;
    new bool:changed=force!=0||gDispatchBrowser[playerid]!=gHudBrowser[playerid];
    for(new i;i<DISPATCH_VISIBLE;i++)
    {
        slots[i]=DispatchPick(playerid,last);
        if(slots[i]>=0){ids[i]=gDispatchNumber[slots[i]];last=ids[i];}
        else {for(new j=i;j<DISPATCH_VISIBLE;j++)slots[j]=-1;break;}
    }
    for(new i;i<DISPATCH_VISIBLE;i++)if(ids[i]!=gDispatchDisplay[playerid][i])changed=true;
    if(!changed)return 1;
    gDispatchBrowser[playerid]=gHudBrowser[playerid];
    new body[768],row[160],zone[32],count;
    strcat(body,"[",sizeof body);
    for(new i;i<DISPATCH_VISIBLE;i++)
    {
        gDispatchDisplay[playerid][i]=ids[i];
        if(slots[i]<0)continue;
        new s=slots[i];AddressZone(gDispatchPosition[s][0],gDispatchPosition[s][1],zone,sizeof zone);
        // Zone names come from the server's static address catalog; keep JSON bounded.
        for(new j;zone[j];j++)if(zone[j]=='"'||zone[j]==92||zone[j]<32)zone[j]=' ';
        format(row,sizeof row,"%s{\"id\":%d,\"kind\":%d,\"age\":%d,\"zone\":\"%s\"}",count?",":"",ids[i],gDispatchKind[s],gettime()-gDispatchTime[s],zone);
        strcat(body,row,sizeof body);count++;
    }
    strcat(body,"]",sizeof body);
    CEF_EmitEvent(playerid,gHudBrowser[playerid],"savana:dispatch",CEF_STR(body));
    return 1;
}
stock DispatchReset(playerid)
{
    for(new i;i<DISPATCH_CAPACITY;i++)gDispatchPending[playerid][i]=0;
    for(new i;i<DISPATCH_VISIBLE;i++)gDispatchDisplay[playerid][i]=0;
    gDispatchBrowser[playerid]=0;gDispatchShotLast[playerid]=0;gDispatchBackupLast[playerid]=0;
    return 1;
}
stock DispatchNew(source,kind)
{
    if(!AdminTarget(source)||GetPlayerVirtualWorld(source)!=0||GetPlayerInterior(source)!=0||kind<1||kind>4)return 0;
    new now=gettime(),slot=-1;
    for(new s;s<DISPATCH_CAPACITY;s++)if(!DispatchLive(s,now)){slot=s;break;}
    if(slot<0)return 0;
    gDispatchSequence++;
    gDispatchNumber[slot]=gDispatchSequence;gDispatchSource[slot]=source;gDispatchSourceGen[slot]=gGeneration[source];gDispatchKind[slot]=kind;
    gDispatchTime[slot]=now;gDispatchUntil[slot]=kind==1?gMedRequest[source]:now+(kind==3?120:90);
    gDispatchMask[slot]=kind==1?DISPATCH_EMS:DISPATCH_POLICE|DISPATCH_EMS;
    GetPlayerPos(source,gDispatchPosition[slot][0],gDispatchPosition[slot][1],gDispatchPosition[slot][2]);
    new recipients,zone[32];
    AddressZone(gDispatchPosition[slot][0],gDispatchPosition[slot][1],zone,sizeof zone);
    for(new i,limit=PlayerSlotLimit();i<limit;i++)
    {
        gDispatchPending[i][slot]=0;
        if(i==source||!(DispatchRole(i)&gDispatchMask[slot]))continue;
        if(kind==1&&gMedicPatient[i])continue;
        gDispatchPending[i][slot]=gDispatchNumber[slot];recipients++;
        if(!gHudPage[i])SendClientMessage(i,COLOR_INFO,"Dispatch | Cagri #%d | %s | Y - Konumu isaretle",gDispatchNumber[slot],zone);
        DispatchRefresh(i);
    }
    printf("[SAVANA][DISPATCH] id=%d kind=%d source=%d recipients=%d",gDispatchNumber[slot],kind,gCharId[source],recipients);
    return recipients;
}
stock DispatchShot(playerid)
{
    if(!CharacterReady(playerid)||GetPlayerInterior(playerid)!=0||GetPlayerVirtualWorld(playerid)!=0)return 1;
    new now=gettime();
    if(gDispatchShotLast[playerid]&&now-gDispatchShotLast[playerid]<30)return 1;
    gDispatchShotLast[playerid]=now;DispatchNew(playerid,2);return 1;
}
stock DispatchKey(playerid)
{
    new slot=DispatchPick(playerid);
    if(slot<0)return 0;
    if(GetPlayerInterior(playerid)!=0||GetPlayerVirtualWorld(playerid)!=0||JobActive(playerid)||ExamActive(playerid))
    {BetaNotice(playerid,"Dispatch GPS icin dis mekanda ve serbest olmalisin.");return 1;}
    if(gDispatchKind[slot]==1)
    {
        new target=gDispatchSource[slot];
        BetaEMS(playerid,4,target);
        if(gMedAssigned[target]!=playerid+1||gMedAssignGen[target]!=gGeneration[playerid]){DispatchRefresh(playerid,1);return 1;}
    }
    else
    {
        if(!PropertyGpsStart(playerid,DISPATCH_GPS_CODE,0,gDispatchPosition[slot][0],gDispatchPosition[slot][1],gDispatchPosition[slot][2]))
        {BetaNotice(playerid,"Dispatch GPS olusturulamadi.");return 1;}
    }
    gDispatchPending[playerid][slot]=0;
    DispatchRefresh(playerid,1);
    BetaNotice(playerid,"Dispatch konumu isaretlendi.");
    printf("[SAVANA][DISPATCH] accepted id=%d char=%d",gDispatchNumber[slot],gCharId[playerid]);
    return 1;
}
stock DispatchCommands(playerid,const cmdtext[])
{
    new cursor,cmd[24];if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    new bool:radioOOC=!strcmp(cmd,"/ro",true),bool:radioDept=!strcmp(cmd,"/d",true);
    if(!strcmp(cmd,"/r",true)||radioOOC||radioDept)
    {
        if(!DispatchRole(playerid))return BetaNotice(playerid,"Telsiz icin mesai gerekli.");
        while(cmdtext[cursor]==' ')cursor++;
        if(!cmdtext[cursor]||strlen(cmdtext[cursor])>100)return BetaNotice(playerid,"Telsiz mesaji 1-100 karakter olmali.");
        new name[25];CharDisplayName(gCharName[playerid],name,sizeof name);
        for(new i,limit=PlayerSlotLimit();i<limit;i++)
        {
            if(!DispatchRole(i))continue;
            if(!radioDept&&gFacId[i]!=gFacId[playerid])continue;
            SendClientMessage(i,0x85C7AEFF,"%s %s: %s",radioDept?"[Ortak telsiz]":radioOOC?"[Telsiz OOC]":"[Telsiz]",name,cmdtext[cursor]);
        }
        return 1;
    }
    if(!strcmp(cmd,"/cagrilar",true))
    {
        if(!DispatchRole(playerid))return BetaNotice(playerid,"Gorevde polis veya saglik personeli olmali.");
        if(DispatchPick(playerid)<0)return BetaNotice(playerid,"Bekleyen cagri yok.");
        DispatchRefresh(playerid,1);return BetaNotice(playerid,"En yeni cagriyi isaretlemek icin Y.");
    }
    if(!strcmp(cmd,"/destekiste",true))
    {
        if(!DispatchRole(playerid)||GetPlayerInterior(playerid)||GetPlayerVirtualWorld(playerid))return BetaNotice(playerid,"Dis mekanda gorevde olmali.");
        new now=gettime();
        if(gDispatchBackupLast[playerid]&&now-gDispatchBackupLast[playerid]<30)return BetaNotice(playerid,"Tekrar destek istemek icin bekle.");
        gDispatchBackupLast[playerid]=now;
        return BetaNotice(playerid,DispatchNew(playerid,4)?"Destek cagrisi gonderildi.":"Musait ekip yok.");
    }
    return 0;
}
