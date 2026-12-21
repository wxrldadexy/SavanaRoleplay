// v0.10: presentation-only, server-owned RP identity. Zero means no session.
#define DOC_MODE (8)
#define DOC_RANGE (3.0)
#define DOC_DURATION (90)
new gDocFrom[MAX_PLAYERS],gDocTo[MAX_PLAYERS],gDocUntil[MAX_PLAYERS],gDocGeneration[MAX_PLAYERS],gDocCharacter[MAX_PLAYERS],gDocTimer;
new bool:gDocPresented[MAX_PLAYERS];
new gDocItem[MAX_PLAYERS];
forward DocumentTick();

stock bool:DocumentParticipant(playerid)
{
    if(playerid<0 || playerid>=MAX_PLAYERS || !IsPlayerConnected(playerid) || IsPlayerNPC(playerid) || !CharacterReady(playerid)||MedicalBlocked(playerid)||ExamActive(playerid))return false;
    new PLAYER_STATE:playerState=GetPlayerState(playerid);
    if(playerState==PLAYER_STATE_ONFOOT)return true;
    if(playerState!=PLAYER_STATE_DRIVER && playerState!=PLAYER_STATE_PASSENGER)return false;
    new vehicleid=GetPlayerVehicleID(playerid),Float:x,Float:y,Float:z;
    if(!IsValidVehicle(vehicleid))return false;
    GetVehicleVelocity(vehicleid,x,y,z);
    return floatabs(x)+floatabs(y)+floatabs(z)<=0.01;
}
stock bool:DocumentNear(playerid,target)
{
    if(playerid==target || !DocumentParticipant(playerid) || !DocumentParticipant(target))return false;
    if(GetPlayerVirtualWorld(playerid)!=GetPlayerVirtualWorld(target) || GetPlayerInterior(playerid)!=GetPlayerInterior(target))return false;
    new Float:x,Float:y,Float:z;GetPlayerPos(target,x,y,z);
    return IsPlayerInRangeOfPoint(playerid,DOC_RANGE,x,y,z);
}
stock DocumentSeed(charid)
{
    if(charid<=0)return 0;
    new query[160];mysql_format(gDB,query,sizeof query,"INSERT IGNORE INTO character_inventory(character_id,item_id,quantity) VALUES (%d,5,1)",charid);
    return InvSQL(query) ? 1 : 0;
}
stock bool:DocumentOwns(playerid,item=5)
{
    if(item==10||item==11)return DocumentBadge(playerid)==item;
    if(item<5||item>7)return false;
    new query[160];mysql_format(gDB,query,sizeof query,"SELECT quantity FROM character_inventory WHERE character_id=%d AND item_id=%d AND quantity>0 LIMIT 1",gCharId[playerid],item);
    new Cache:r=mysql_query(gDB,query);
    new bool:ok=r!=MYSQL_INVALID_CACHE && mysql_errno(gDB)==0 && cache_num_rows()==1;
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    return ok;
}
stock DocumentValid(playerid)
{
    if(playerid<0 || playerid>=MAX_PLAYERS || !gDocFrom[playerid])return 0;
    new source=gDocFrom[playerid]-1;
    return (DocumentNear(source,playerid) && gDocTo[source]==playerid+1 &&
        gGeneration[source]==gDocGeneration[playerid] && gCharId[source]==gDocCharacter[playerid] && gettime()<gDocUntil[playerid]) ? 1 : 0;
}
stock DocumentRelease(playerid)
{
    if(!gDocFrom[playerid])return 1;
    new source=gDocFrom[playerid]-1;
    new bool:returned=gDocPresented[playerid] && DocumentNear(source,playerid) &&
        gGeneration[source]==gDocGeneration[playerid] && gCharId[source]==gDocCharacter[playerid];
    gDocFrom[playerid]=0;gDocItem[playerid]=0;gDocUntil[playerid]=0;gDocGeneration[playerid]=0;gDocCharacter[playerid]=0;gDocPresented[playerid]=false;
    if(gDocTo[source]==playerid+1)gDocTo[source]=0;
    if(returned)
    {
        new name[25],line[100];CharDisplayName(gCharName[source],name,sizeof name);
        format(line,sizeof line,"belgeleri %s'a geri uzat\xFD;r.",name);
        RPChatSend(playerid,RP_ME,line,true);
    }
    return 1;
}
stock DocumentAbort(playerid)
{
    if(gDocTo[playerid])
    {
        new target=gDocTo[playerid]-1;
        gDocPresented[target]=false;
        if(gCefMode[target]==DOC_MODE)SavanaCefClose(target);
        else DocumentRelease(target);
        gDocTo[playerid]=0;
    }
    if(gDocFrom[playerid])
    {
        gDocPresented[playerid]=false;
        if(gCefMode[playerid]==DOC_MODE)SavanaCefClose(playerid);
        else DocumentRelease(playerid);
    }
    return 1;
}
stock DocumentSnapshot(playerid)
{
    if(!DocumentValid(playerid))return SavanaCefClose(playerid);
    new source=gDocFrom[playerid]-1;
    if(!DocumentOwns(source,gDocItem[playerid]))return SavanaCefClose(playerid);
    new name[25];CharDisplayName(gCharName[source],name,sizeof name);
    if(!gDocPresented[playerid])
    {
        gDocPresented[playerid]=true;
        RPChatSend(source,RP_ME,"kar\xFE;\xFD;s\xFD;ndaki ki\xFE;iye belgelerini uzat\xFD;r.",true);
    }
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:document",CEF_INT(gCharId[source]),CEF_STR(name),CEF_STR(gBirth[source]),CEF_STR(gBirthplace[source]),CEF_STR(gNation[source]),CEF_INT(gGender[source]),CEF_INT(CharAge(gBirth[source])),CEF_INT(gHeight[source]),CEF_INT(gWeight[source]),CEF_INT(gDocItem[playerid]));
    return 1;
}
stock DocumentShow(playerid,target,item=5)
{
    if(!DocumentNear(playerid,target))return InvNotice(playerid,"Belgeler sadece 3 metre icindeki oyuncuya gosterilebilir.");
    if(gDocFrom[playerid] || gDocTo[playerid] || gDocFrom[target] || gDocTo[target])return InvNotice(playerid,"Belge incelemesi devam ediyor.");
    if((gCefOpen[playerid] && gCefMode[playerid]!=1) || gCefOpen[target] || AccessoryEditing(target) || gBankPhase[playerid]!=BANK_CLOSED || gBankPhase[target]!=BANK_CLOSED ||
        gVehicleMode[playerid] || gVehicleMode[target] || gVehTest[playerid] || gVehTest[target] || gMarketBiz[playerid] || gMarketBiz[target] ||
        gItemAnimTimer[playerid] || gItemAnimTimer[target] || (gInvState[playerid]!=INV_CLOSED && gInvState[playerid]!=INV_OPEN) || gInvState[target]!=INV_CLOSED)
        return InvNotice(playerid,"Oyuncu veya sen baska bir islemle mesgulsun.");
    if(!gCefReady[target] || !CEF_PlayerHasPlugin(target))return InvNotice(playerid,"Karsi oyuncunun CEF arayuzu hazir degil.");
    if(!DocumentOwns(playerid,item))return InvNotice(playerid,"Envanterinde bu belge bulunmuyor.");
    if(gInvState[playerid]==INV_OPEN)InvClose(playerid);
    gDocItem[target]=item;gDocFrom[target]=playerid+1;gDocTo[playerid]=target+1;gDocGeneration[target]=gGeneration[playerid];gDocCharacter[target]=gCharId[playerid];gDocUntil[target]=gettime()+DOC_DURATION;gDocPresented[target]=false;
    SavanaCefOpenMode(target,DOC_MODE);
    return 1;
}
stock DocumentCommand(playerid,const cmdtext[])
{
    if(strcmp(cmdtext,"/belgegoster",true,12) || (cmdtext[12]!=EOS && cmdtext[12]!=' '))return 0;
    if(!CharacterReady(playerid))return 1;
    new start=12,target,len;
    while(cmdtext[start]==' ')start++;
    while(cmdtext[start]>='0' && cmdtext[start]<='9')
    {
        if(++len>4)return InvNotice(playerid,"Kullanim: /belgegoster [oyuncu ID]");
        target=target*10+cmdtext[start++]-'0';
    }
    while(cmdtext[start]==' ')start++;
    new item=5;
    if(!strcmp(cmdtext[start],"ruhsat",true))item=6;
    else if(!strcmp(cmdtext[start],"ehliyet",true))item=7;
    else if(!strcmp(cmdtext[start],"rozet",true)){item=DocumentBadge(playerid);if(!item)return InvNotice(playerid,"Departman rozetiniz yok.");}
    else if(cmdtext[start]!=EOS&&strcmp(cmdtext[start],"kimlik",true))return InvNotice(playerid,"Kullanim: /belgegoster ID [kimlik/ruhsat/ehliyet/rozet]");
    if(!len||target>=MAX_PLAYERS)return InvNotice(playerid,"Kullanim: /belgegoster ID [kimlik/ruhsat/ehliyet/rozet]");
    return DocumentShow(playerid,target,item);
}
public DocumentTick()
{
    for (new i, slotLimit = PlayerSlotLimit(); i < slotLimit;i++)
    {
        if(!gDocFrom[i])continue;
        if(!DocumentValid(i) || gCefMode[i]!=DOC_MODE)
        {
            if(gCefMode[i]==DOC_MODE)SavanaCefClose(i);
            else DocumentRelease(i);
        }
    }
    return 1;
}
stock DocumentStart(){gDocTimer=SetTimer("DocumentTick",1000,true);return gDocTimer!=0;}
stock DocumentStop(){if(gDocTimer)KillTimer(gDocTimer);gDocTimer=0;return 1;}

