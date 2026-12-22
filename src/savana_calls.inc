// v0.12.2: server-authoritative two-party text calls. No voice transport.
#define CALL_RING_SECONDS (30)
#define CALL_COLOR (0x8AD5E6FF)
forward bool:GarageEditing(playerid);
new gCallMode[MAX_PLAYERS],gCallPeer[MAX_PLAYERS],gCallGen[MAX_PLAYERS],gCallId[MAX_PLAYERS],gCallNumber[MAX_PLAYERS],gCallUntil[MAX_PLAYERS],gCallSince[MAX_PLAYERS],gCallSilent[MAX_PLAYERS],gCallRing[MAX_PLAYERS],gCallLast[MAX_PLAYERS];
new bool:gCallPose[MAX_PLAYERS],bool:gCallAttached[MAX_PLAYERS];
new gCallAutoPhoneBrowser[MAX_PLAYERS];
// Per-participant contact alias; only that character's own address book is used.
// Only the validated ASCII hex is packed. MySQL and CEF still use unpacked strings.
#define CALL_ALIAS_HEX (256)
new gCallAlias[MAX_PLAYERS][CALL_ALIAS_HEX / 4 + 1];
new gCallTimer;
stock CallSilentSet(playerid,value){gCallSilent[playerid]=value;if(value&&gCallMode[playerid]==2)PhoneRingStop(playerid);return 1;}
stock CallMode(playerid){return gCallMode[playerid];}
stock CallNumber(playerid){return gCallNumber[playerid];}
stock CallMessage(playerid,const msg[]){
    if(!IsPlayerConnected(playerid))return 1;
    SendClientMessage(playerid,CALL_COLOR,"Savana Mobil | %s",msg);
    if(gCefMode[playerid]==PHONE_MODE&&gCefPage[playerid])PhoneNotice(playerid,msg);
    return 1;
}
stock CallCanUse(playerid){
    return (IsPlayerConnected(playerid)&&CharacterReady(playerid)&&!MedicalBlocked(playerid)&&!AccessoryEditing(playerid)&&gCefMode[playerid]!=BINCO_MODE&&GetPlayerState(playerid)!=PLAYER_STATE_WASTED)?1:0;
}
stock CallLinked(playerid){
    new p=gCallPeer[playerid];
    return (gCallMode[playerid]!=0&&p>=0&&p<MAX_PLAYERS&&IsPlayerConnected(p)&&gCallGen[playerid]==gGeneration[p]&&gCallPeer[p]==playerid&&gCallGen[p]==gGeneration[playerid]&&gCallId[p]==gCallId[playerid]&&gCallMode[p]!=0)?1:0;
}
stock CallContactLoad(playerid){
    gCallAlias[playerid][0]=EOS;
    if(!gCallMode[playerid]||!gCallNumber[playerid])return 1;
    new query[192];
    mysql_format(gDB,query,sizeof query,"SELECT name_hex FROM phone_contacts WHERE owner_id=%d AND number=%d LIMIT 1",gCharId[playerid],gCallNumber[playerid]);
    new Cache:r=mysql_query(gDB,query);
    if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1)
    {
        new aliasHex[CALL_ALIAS_HEX+1];
        cache_get_value_name(0,"name_hex",aliasHex,sizeof aliasHex);
        if(PhoneHex(aliasHex,CALL_ALIAS_HEX))strpack(gCallAlias[playerid],aliasHex,sizeof gCallAlias[]);
    }
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    return 1;
}
stock CallEmit(playerid){
    if(!IsPlayerConnected(playerid))return 1;
    new bool:phoneVisible=gCefMode[playerid]==PHONE_MODE && gCefPage[playerid];
    if(!gHudPage[playerid] && !phoneVisible)return 1;
    new aliasHex[CALL_ALIAS_HEX+1];
    if(gCallAlias[playerid][0])strunpack(aliasHex,gCallAlias[playerid],sizeof aliasHex);
    new mode=gCallMode[playerid],seconds=0;
    if(mode==3)seconds=gettime()-gCallSince[playerid];
    else if(mode)seconds=gCallUntil[playerid]-gettime();
    if(seconds<0)seconds=0;
    if(gHudPage[playerid]){
        HudModalState(playerid,gCefOpen[playerid]);
        CEF_EmitEvent(playerid,gHudBrowser[playerid],"savana:call",CEF_INT(mode),CEF_INT(gCallNumber[playerid]),CEF_INT(seconds),CEF_STR(aliasHex),CEF_INT(_:phoneVisible));
    }
    if(phoneVisible)
        CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:call",CEF_INT(mode),CEF_INT(gCallNumber[playerid]),CEF_INT(seconds),CEF_STR(aliasHex));
    return 1;
}
// The phone screen and a connected call share a slot, never its ownership.
// Use the native upper-body action so walking and turning remain available.
stock CallPoseUpdate(playerid)
{
    if(!IsPlayerConnected(playerid))
    {
        gCallPose[playerid]=false;
        gCallAttached[playerid]=false;
        return 1;
    }
    if(gCallMode[playerid]==3 && GetPlayerState(playerid)==PLAYER_STATE_ONFOOT)
    {
        // The connected native pose starts after an animated menu close.
        if(gCefMode[playerid]==PHONE_MODE && gPhoneCloseTimer[playerid])return 1;
        WeaponHolster(playerid);
        if(gCallPose[playerid] || gItemAnimTimer[playerid])return 1;
        AnimInterrupt(playerid,true);
        if(gPhoneHeld[playerid] || gPhoneAttached[playerid])PhoneRelease(playerid);
        new SPECIAL_ACTION:action=GetPlayerSpecialAction(playerid);
        if(action!=SPECIAL_ACTION_NONE && action!=SPECIAL_ACTION_USECELLPHONE)return 1;
        if(SetPlayerSpecialAction(playerid,SPECIAL_ACTION_USECELLPHONE))
        {
            gCallPose[playerid]=true;
            gCallAttached[playerid]=PhonePropAttach(playerid,true);
        }
        return 1;
    }
    if(gCallAttached[playerid])
    {
        RemovePlayerAttachedObject(playerid,PHONE_ANIM_SLOT);
        gCallAttached[playerid]=false;
    }
    if(gCallPose[playerid])
    {
        // A fast hang-up may precede the first client sync of the action.
        new SPECIAL_ACTION:action=GetPlayerSpecialAction(playerid);
        if(action==SPECIAL_ACTION_USECELLPHONE || action==SPECIAL_ACTION_NONE)
            SetPlayerSpecialAction(playerid,SPECIAL_ACTION_STOPUSECELLPHONE);
        gCallPose[playerid]=false;
    }
    return 1;
}
stock CallReset(playerid){
    if(gCallMode[playerid]==2){PhoneRingStop(playerid);if(IsPlayerConnected(playerid))SetPlayerChatBubble(playerid," ",0x92D39AFF,15.0,1);}
    gCallAutoPhoneBrowser[playerid]=0;
    gCallMode[playerid]=0;gCallPeer[playerid]=INVALID_PLAYER_ID;gCallGen[playerid]=0;gCallId[playerid]=0;gCallNumber[playerid]=0;gCallUntil[playerid]=0;gCallSince[playerid]=0;gCallSilent[playerid]=0;gCallRing[playerid]=0;
    gCallAlias[playerid][0]=EOS;
    CallPoseUpdate(playerid);return 1;
}
stock CallForgetAutoPhone(playerid) { gCallAutoPhoneBrowser[playerid]=0;return 1; }
stock CallCloseAutoPhone(playerid)
{
    if(gCallAutoPhoneBrowser[playerid]&&gCefMode[playerid]==PHONE_MODE&&gCallAutoPhoneBrowser[playerid]==gCefBrowser[playerid])PhoneCloseAnimated(playerid);
    return 1;
}
stock CallFinish(playerid,status){
    new mode=gCallMode[playerid];if(!mode)return 1;
    new p=gCallPeer[playerid],linked=CallLinked(playerid),id=gCallId[playerid],query[240];
    if(mode==3)status=1;
    mysql_format(gDB,query,sizeof query,"UPDATE phone_calls SET status=%d,ended_at=%d WHERE id=%d AND ended_at=0",status,gettime(),id);
    if(!InvSQL(query))printf("[SAVANA][CALLS] end write failed id=%d",id);
    if(mode!=3){CallCloseAutoPhone(playerid);if(linked)CallCloseAutoPhone(p);}
    CallReset(playerid);if(linked)CallReset(p);
    CallEmit(playerid);if(linked)CallEmit(p);
    new msg[72];
    switch(status){
        case 1:format(msg,sizeof msg,"Gorusme sona erdi.");
        case 2:format(msg,sizeof msg,"Cagri cevapsiz kaldi.");
        case 3:format(msg,sizeof msg,"Cagri reddedildi.");
        default:format(msg,sizeof msg,"Cagri iptal edildi.");
    }
    CallMessage(playerid,msg);if(linked)CallMessage(p,msg);
    return 1;
}
stock CallInsert(caller,receiver,fromNumber,toNumber,status){
    new query[320],now=gettime();
    mysql_format(gDB,query,sizeof query,"INSERT INTO phone_calls(caller_id,receiver_id,caller_number,receiver_number,status,created_at,ended_at) VALUES(%d,%d,%d,%d,%d,%d,%d)",caller,receiver,fromNumber,toNumber,status,now,status?now:0);
    new Cache:r=mysql_query(gDB,query),id=0;
    if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0)id=cache_insert_id();
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    return id;
}
stock CallRing(playerid){
    if(gCallMode[playerid]==2&&gettime()-gCallRing[playerid]>=4){
        gCallRing[playerid]=gettime();
        SetPlayerChatBubble(playerid,"* Telefonu \xE7;almaktad\xFD;r.",0x92D39AFF,15.0,4000);
        if(!gCallSilent[playerid])PhoneSoundNear(playerid,1052);
    }
    return 1;
}
// A ring must never interrupt driving, another modal, or a protected transition.
stock CallShowIncomingPhone(playerid)
{
    if(gCallMode[playerid]!=2||gCefOpen[playerid]||gCefMode[playerid]!=0||!gCefReady[playerid]||!CEF_PlayerHasPlugin(playerid)||
        !InvCanOpen(playerid)||!PhoneValid(playerid)||TransitionActive(playerid)||VehicleTimedBusy(playerid)||GarageEditing(playerid)||AdminFlyActive(playerid))return 1;
    PhoneOpen(playerid);
    if(gCefOpen[playerid]&&gCefMode[playerid]==PHONE_MODE)gCallAutoPhoneBrowser[playerid]=gCefBrowser[playerid];
    return 1;
}
// The caller profile belongs to the same synchronous, authenticated PhoneAction.
stock CallDial(playerid,target,number,silent){
    if(!CallCanUse(playerid)||gCallMode[playerid])return CallMessage(playerid,"Telefon mesgul.");
    new tick=GetTickCount();if(gCallLast[playerid]&&tick-gCallLast[playerid]<3000)return CallMessage(playerid,"Tekrar aramadan once biraz bekleyin.");
    gCallLast[playerid]=tick;
    new other=PhoneFind(target);
    if(number<PHONE_FIRST||number>PHONE_LAST||!other||other==gCharId[playerid])return CallMessage(playerid,"Gecersiz numara veya aktif hat yok.");
    new p=PhoneOnline(other),receiver[E_PHONE_PROFILE],status;
    if(p==INVALID_PLAYER_ID||!CallCanUse(p)||!PhoneProfile(other,receiver,false)||receiver[PH_NUMBER]!=target||!receiver[PH_POWERED]||receiver[PH_AIRPLANE])status=5;
    else if(gCallMode[p])status=6;
    new id=CallInsert(gCharId[playerid],other,number,target,status);
    if(!id)return CallMessage(playerid,"Arama baslatilamadi.");
    if(status)return CallMessage(playerid,status==6?"Aradiginiz numara mesgul.":"Aradiginiz numaraya ulasilamiyor.");
    gCallMode[playerid]=1;gCallMode[p]=2;
    gCallPeer[playerid]=p;gCallPeer[p]=playerid;
    gCallGen[playerid]=gGeneration[p];gCallGen[p]=gGeneration[playerid];
    gCallId[playerid]=id;gCallId[p]=id;gCallNumber[playerid]=target;gCallNumber[p]=number;
    gCallUntil[playerid]=gettime()+CALL_RING_SECONDS;gCallUntil[p]=gCallUntil[playerid];
    gCallSilent[p]=receiver[PH_SILENT];gCallSilent[playerid]=silent;
    CallContactLoad(playerid);CallContactLoad(p);
    CallShowIncomingPhone(p);
    CallEmit(playerid);CallEmit(p);CallRing(p);
    new msg[64];
    format(msg,sizeof msg,"%d ariyor.",number);
    CallMessage(p,msg);
    return CallMessage(playerid,"Araniyor...");
}
stock CallAccept(playerid){
    if(gCallMode[playerid]!=2)return CallMessage(playerid,"Gelen arama yok.");
    if(!CallLinked(playerid)||!CallCanUse(playerid)||!CallCanUse(gCallPeer[playerid])||gettime()>=gCallUntil[playerid])return CallFinish(playerid,2);
    new p=gCallPeer[playerid],now=gettime(),query[192];
    mysql_format(gDB,query,sizeof query,"UPDATE phone_calls SET status=1,answered_at=%d WHERE id=%d AND status=0 AND ended_at=0",now,gCallId[playerid]);
    if(!InvSQL(query,1))return CallFinish(playerid,4);
    PhoneRingStop(playerid);SetPlayerChatBubble(playerid," ",0x92D39AFF,15.0,1);gCallMode[playerid]=3;gCallMode[p]=3;gCallSince[playerid]=now;gCallSince[p]=now;
    gCallAutoPhoneBrowser[playerid]=0;gCallAutoPhoneBrowser[p]=0;
    // Publish the connected timer before lowering the phone; then release to RP chat.
    CallEmit(playerid);CallEmit(p);
    if(gCefMode[playerid]==PHONE_MODE)PhoneCloseAnimated(playerid);
    if(gCefMode[p]==PHONE_MODE)PhoneCloseAnimated(p);
    CallPoseUpdate(playerid);CallPoseUpdate(p);
    CallMessage(playerid,"Gorusme basladi. Normal sohbet ile konus.");
    return CallMessage(p,"Gorusme basladi. Normal sohbet ile konus.");
}
stock CallList(playerid){
    new query[512],id=gCharId[playerid],browserid=gCefBrowser[playerid];
    mysql_format(gDB,query,sizeof query,"SELECT IF(caller_id=%d,receiver_number,caller_number) AS num,caller_id=%d AS outgoing,status,created_at,IF(answered_at>0 AND ended_at>0,ended_at-answered_at,0) AS duration FROM phone_calls WHERE caller_id=%d OR receiver_id=%d ORDER BY id DESC LIMIT 30",id,id,id,id);
    new Cache:r=mysql_query(gDB,query);
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return PhoneNotice(playerid,"Arama gecmisi okunamadi.");}
    CEF_EmitEvent(playerid,browserid,"savana:callhistory",CEF_INT(0));
    for(new i,rows=cache_num_rows();i<rows;i++){
        new n,outgoing,status,stamp,duration;
        cache_get_value_name_int(i,"num",n);cache_get_value_name_int(i,"outgoing",outgoing);cache_get_value_name_int(i,"status",status);cache_get_value_name_int(i,"created_at",stamp);cache_get_value_name_int(i,"duration",duration);
        CEF_EmitEvent(playerid,browserid,"savana:callrow",CEF_INT(n),CEF_INT(outgoing),CEF_INT(status),CEF_INT(stamp),CEF_INT(duration));
    }
    cache_delete(r);CEF_EmitEvent(playerid,browserid,"savana:callhistory",CEF_INT(1));return 1;
}
stock CallAction(playerid,action,target,number,silent){
    switch(action){
        case 11:return CallList(playerid);
        case 12:return CallDial(playerid,target,number,silent);
        case 13:return CallAccept(playerid);
        case 14:if(gCallMode[playerid])return CallFinish(playerid,gCallMode[playerid]==2?3:4);
    }
    return CallMessage(playerid,"Aktif arama yok.");
}
stock CallKeys(playerid,KEY:newkeys,KEY:oldkeys){
    new mode=gCallMode[playerid];
    if(!mode)return 0;
    if(mode==2&&(newkeys&KEY_YES)&&!(oldkeys&KEY_YES)){CallAccept(playerid);return 1;}
    if((newkeys&KEY_NO)&&!(oldkeys&KEY_NO)){CallFinish(playerid,mode==2?3:4);return 1;}
    return 0;
}
stock CallTalk(playerid,const name[],const msg[]){
    if(gCallMode[playerid]!=3)return 0;
    if(!CallLinked(playerid)||!CallCanUse(playerid)||!CallCanUse(gCallPeer[playerid])){CallFinish(playerid,1);return 0;}
    new p=gCallPeer[playerid],line[145];format(line,sizeof line,"[Telefon] %s: %s",name,msg);
    SendClientMessage(playerid,CALL_COLOR,"%s",line);SendClientMessage(p,CALL_COLOR,"%s",line);
    new Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
    format(line,sizeof line,"[Telefonla] %s: %s",name,msg);
    new world=GetPlayerVirtualWorld(playerid),interior=GetPlayerInterior(playerid);
    for(new i,limit=PlayerSlotLimit();i<limit;i++){
        if(i==playerid||i==p||!CharacterReady(i)||!IsPlayerConnected(i)||IsPlayerNPC(i))continue;
        if(GetPlayerVirtualWorld(i)!=world||GetPlayerInterior(i)!=interior)continue;
        if(IsPlayerInRangeOfPoint(i,20.0,x,y,z))SendClientMessage(i,0xFFFFFFFF,"%s",line);
    }
    return 1;
}
forward CallTick();
public CallTick(){
    for(new i,limit=PlayerSlotLimit();i<limit;i++){
        if(!gCallMode[i])continue;
        if(!CallCanUse(i)||!CallLinked(i)||!CallCanUse(gCallPeer[i])){CallFinish(i,4);continue;}
        if(gCallMode[i]!=3&&gettime()>=gCallUntil[i]){CallFinish(i,2);continue;}
        CallPoseUpdate(i);CallRing(i);
        CallEmit(i);
    }
    return 1;
}
stock CallStart(){
    if(!DatabaseReady()||!InvSQL("UPDATE phone_calls SET status=IF(status=0,2,status),ended_at=UNIX_TIMESTAMP() WHERE ended_at=0"))return 0;
    gCallTimer=SetTimer("CallTick",1000,true);return gCallTimer?1:0;
}
stock CallStop(){
    if(gCallTimer)KillTimer(gCallTimer);
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(gCallMode[i])CallFinish(i,4);
    return 1;
}

