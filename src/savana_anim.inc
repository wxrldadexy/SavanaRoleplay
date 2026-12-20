// Roleplay cosmetics only. This module owns only animations that it started.
#define ANIM_NATIVE_MAX (1811)
#define ANIM_PAGE (16)
#define ANIM_OFFER_SECONDS (15)
static const gAnimWalkNames[][] = {"","WALK_CIVI","WALK_GANG1","WALK_GANG2","WALK_OLD","WALK_FAT","WALK_PLAYER"};
static const gAnimPairLib[][] = {"GANGS","KISSING","GANGS"};
static const gAnimPairA[][] = {"HNDSHKAA","PLAYA_KISS_02","HNDSHKFA"};
static const gAnimPairB[][] = {"HNDSHKAA","GRLFRD_KISS_02","HNDSHKFA"};
new bool:gAnimAvailable[ANIM_COUNT],gAnimNativeLib[ANIM_NATIVE_MAX+1][32],gAnimNativeClip[ANIM_NATIVE_MAX+1][32];
new bool:gAnimLoaded[MAX_PLAYERS],bool:gAnimFav[MAX_PLAYERS][ANIM_COUNT],gAnimWalk[MAX_PLAYERS];
new bool:gAnimTest[MAX_PLAYERS],gAnimRev[MAX_PLAYERS],gAnimLast[MAX_PLAYERS],gAnimTick[MAX_PLAYERS];
new gAnimTimer[MAX_PLAYERS],gAnimSerial[MAX_PLAYERS],gAnimUntil[MAX_PLAYERS],bool:gAnimOwned[MAX_PLAYERS],bool:gAnimWalking[MAX_PLAYERS];
new gAnimLib[MAX_PLAYERS][32],gAnimClip[MAX_PLAYERS][32],gAnimDuration[MAX_PLAYERS],bool:gAnimLoop[MAX_PLAYERS];
new gAnimPeer[MAX_PLAYERS],gAnimPeerGen[MAX_PLAYERS],gAnimPair[MAX_PLAYERS],gAnimOfferUntil[MAX_PLAYERS],bool:gAnimIncoming[MAX_PLAYERS];
new gAnimQuery[MAX_PLAYERS][33],gAnimPage[MAX_PLAYERS];
new gAnimStartPeer[MAX_PLAYERS],gAnimStartGen[MAX_PLAYERS],gAnimStartSerial[MAX_PLAYERS];
forward AnimApply(playerid,generation,serial);
stock AnimNotice(playerid,const msg[])
{
    SendClientMessage(playerid,COLOR_INFO,"Animasyon | %s",msg);
    if(gCefMode[playerid]==ANIM_MODE&&gCefPage[playerid])CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:animnotice",CEF_STR(msg));
    return 1;
}
stock AnimStart()
{
    new valid;
    for(new i=1;i<=ANIM_NATIVE_MAX;i++)GetAnimationName(i,gAnimNativeLib[i],32,gAnimNativeClip[i],32);
    for(new i=0;i<ANIM_COUNT;i++)
    {
        for(new j=1;j<=ANIM_NATIVE_MAX;j++)
        {
            if(!strcmp(gAnimCatalog[i][AN_LIB],gAnimNativeLib[j],true)&&!strcmp(gAnimCatalog[i][AN_CLIP],gAnimNativeClip[j],true))
            {gAnimAvailable[i]=true;valid++;break;}
        }
    }
    printf("[SAVANA][ANIM] curated=%d/%d",valid,ANIM_COUNT);
    return DatabaseReady() && valid>=100;
}
stock bool:AnimLoad(playerid)
{
    if(gAnimLoaded[playerid])return true;
    if(!CharacterReady(playerid)||!DatabaseReady())return false;
    new query[192];
    mysql_format(gDB,query,sizeof query,"SELECT walk_style FROM character_animation_settings WHERE character_id=%d",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,query);
    if(r==MYSQL_INVALID_CACHE)return false;
    new bool:ok=mysql_errno(gDB)==0;
    gAnimWalk[playerid]=0;
    if(ok&&cache_num_rows())cache_get_value_name_int(0,"walk_style",gAnimWalk[playerid]);
    cache_delete(r);
    if(!ok)return false;
    if(gAnimWalk[playerid]<0||gAnimWalk[playerid]>=sizeof gAnimWalkNames)gAnimWalk[playerid]=0;
    mysql_format(gDB,query,sizeof query,"SELECT animation_id FROM character_animation_favorites WHERE character_id=%d",gCharId[playerid]);
    r=mysql_query(gDB,query);
    if(r==MYSQL_INVALID_CACHE)return false;
    ok=mysql_errno(gDB)==0;
    for(new i=0;i<ANIM_COUNT;i++)gAnimFav[playerid][i]=false;
    if(ok)for(new i=0,count=cache_num_rows();i<count;i++)
    {
        new id;cache_get_value_name_int(i,"animation_id",id);
        if(id>0&&id<=ANIM_COUNT)gAnimFav[playerid][id-1]=true;
    }
    cache_delete(r);
    gAnimLoaded[playerid]=ok;
    return ok;
}
stock bool:AnimCanAct(playerid,bool:allowMenu=false)
{
    if(playerid<0||playerid>=MAX_PLAYERS||!IsPlayerConnected(playerid)||IsPlayerNPC(playerid)||!CharacterReady(playerid)||MedicalBlocked(playerid)||AccessoryEditing(playerid)||CallMode(playerid)||gItemAnimTimer[playerid]||gPhoneHeld[playerid]||gVehicleMode[playerid]||gMarketBiz[playerid]||gVehTest[playerid])return false;
    if(GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerSpecialAction(playerid)!=SPECIAL_ACTION_NONE)return false;
    return !gCefOpen[playerid]||(allowMenu&&gCefMode[playerid]==ANIM_MODE);
}
stock bool:AnimValid(playerid)
{
    return AnimCanAct(playerid,true)&&gAnimLoaded[playerid]&&(!gAnimTest[playerid]||AdminLevel(playerid)>0);
}
stock AnimNoticePeer(playerid,const msg[])
{
    if(IsPlayerConnected(playerid))AnimNotice(playerid,msg);
    return 1;
}
stock AnimClearOffer(playerid,bool:notify=false)
{
    new p=gAnimPeer[playerid],gen=gAnimPeerGen[playerid],bool:linked=gAnimOfferUntil[playerid]!=0;
    gAnimPeer[playerid]=INVALID_PLAYER_ID;gAnimPeerGen[playerid]=0;gAnimPair[playerid]=0;gAnimIncoming[playerid]=false;gAnimOfferUntil[playerid]=0;
    if(linked&&p>=0&&p<MAX_PLAYERS&&gGeneration[p]==gen&&gAnimPeer[p]==playerid&&gAnimPeerGen[p]==gGeneration[playerid])
    {
        gAnimPeer[p]=INVALID_PLAYER_ID;gAnimPeerGen[p]=0;gAnimPair[p]=0;gAnimIncoming[p]=false;gAnimOfferUntil[p]=0;
        if(notify)AnimNoticePeer(p,"Etkilesim teklifi sona erdi.");
    }
    if(notify&&linked)AnimNoticePeer(playerid,"Etkilesim teklifi sona erdi.");
    return 1;
}
stock AnimStopPose(playerid,bool:clear)
{
    if(gAnimTimer[playerid])KillTimer(gAnimTimer[playerid]);
    gAnimTimer[playerid]=0;gAnimSerial[playerid]++;gAnimUntil[playerid]=0;
    if(clear&&gAnimOwned[playerid]&&IsPlayerConnected(playerid)&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT&&!gMedPose[playerid]&&!gItemAnimTimer[playerid]&&!gCallPose[playerid]&&!gPhoneHeld[playerid])ClearAnimations(playerid,SYNC_ALL);
    gAnimOwned[playerid]=false;gAnimWalking[playerid]=false;gAnimLib[playerid][0]=EOS;
    gAnimStartPeer[playerid]=INVALID_PLAYER_ID;gAnimStartGen[playerid]=0;gAnimStartSerial[playerid]=0;
    return 1;
}
stock AnimInterrupt(playerid,bool:clear)
{
    AnimStopPose(playerid,clear);
    AnimClearOffer(playerid,true);
    return 1;
}
stock AnimReset(playerid)
{
    AnimInterrupt(playerid,false);
    gAnimLoaded[playerid]=false;gAnimWalk[playerid]=0;gAnimTest[playerid]=false;gAnimRev[playerid]=0;
    gAnimLast[playerid]=0;gAnimTick[playerid]=0;gAnimQuery[playerid][0]=EOS;gAnimPage[playerid]=0;
    return 1;
}
stock AnimRelease(playerid)
{
    if(gAnimTest[playerid])AnimStopPose(playerid,true);
    gAnimTest[playerid]=false;gAnimQuery[playerid][0]=EOS;gAnimPage[playerid]=0;
    return 1;
}
stock AnimPlay(playerid,const lib[],const clip[],bool:loop,duration)
{
    if(!AnimCanAct(playerid,true))return 0;
    AnimStopPose(playerid,true);
    format(gAnimLib[playerid],32,"%s",lib);format(gAnimClip[playerid],32,"%s",clip);
    gAnimLoop[playerid]=loop;gAnimDuration[playerid]=duration;
    // Warm the requested library on the client, then start once; never flood sync.
    ApplyAnimation(playerid,lib,"null",4.1,false,false,false,false,0);
    gAnimTimer[playerid]=SetTimerEx("AnimApply",250,false,"iii",playerid,gGeneration[playerid],gAnimSerial[playerid]);
    return gAnimTimer[playerid]!=0;
}
public AnimApply(playerid,generation,serial)
{
    if(!SessionMatches(playerid,generation,AUTH_READY)||serial!=gAnimSerial[playerid])return 1;
    gAnimTimer[playerid]=0;
    if(!AnimCanAct(playerid,true))return 1;
    new p=gAnimStartPeer[playerid];
    if(p!=INVALID_PLAYER_ID&&(!AnimNear(playerid,p)||gGeneration[p]!=gAnimStartGen[playerid]||gAnimSerial[p]!=gAnimStartSerial[playerid]))return AnimStopPose(playerid,false);
    new duration=gAnimDuration[playerid];
    if(ApplyAnimation(playerid,gAnimLib[playerid],gAnimClip[playerid],4.1,gAnimLoop[playerid],false,false,false,duration,SYNC_ALL))
    {
        gAnimOwned[playerid]=true;
        gAnimUntil[playerid]=duration?GetTickCount()+duration:0;
    }
    return 1;
}
stock bool:AnimNear(playerid,target,bool:allowMenu=false)
{
    if(!AnimCanAct(target,allowMenu)||target==playerid||GetPlayerVirtualWorld(playerid)!=GetPlayerVirtualWorld(target)||GetPlayerInterior(playerid)!=GetPlayerInterior(target))return false;
    new Float:x,Float:y,Float:z;GetPlayerPos(target,x,y,z);
    return IsPlayerInRangeOfPoint(playerid,2.5,x,y,z);
}
stock AnimOffer(playerid,target,kind)
{
    if(kind<0||kind>=sizeof gAnimPairLib||!AnimCanAct(playerid,true)||!AnimNear(playerid,target)||gAnimOfferUntil[playerid]||gAnimOfferUntil[target])return AnimNotice(playerid,"Oyuncu yakinda degil, mesgul veya bekleyen teklif var.");
    SavanaCefClose(playerid);
    AnimStopPose(playerid,true);
    gAnimPeer[playerid]=target;gAnimPeer[target]=playerid;
    gAnimPeerGen[playerid]=gGeneration[target];gAnimPeerGen[target]=gGeneration[playerid];
    gAnimOfferUntil[playerid]=gettime()+ANIM_OFFER_SECONDS;gAnimOfferUntil[target]=gAnimOfferUntil[playerid];
    gAnimPair[playerid]=kind;gAnimPair[target]=kind;gAnimIncoming[playerid]=false;gAnimIncoming[target]=true;
    new label[24];switch(kind){case 0:format(label,sizeof label,"Tokalasma");case 1:format(label,sizeof label,"Sarilma");default:format(label,sizeof label,"El cakma");}
    SendClientMessage(target,COLOR_INFO,"Animasyon | %s: %s teklifi. Y kabul / N reddet (15 sn).",gCharName[playerid],label);
    return AnimNotice(playerid,"Etkilesim teklifi gonderildi.");
}
stock AnimRespond(playerid,bool:accept)
{
    if(!gAnimOfferUntil[playerid]||!gAnimIncoming[playerid])return AnimNotice(playerid,"Bekleyen etkilesim teklifin yok.");
    new p=gAnimPeer[playerid],kind=gAnimPair[playerid];
    if(!accept||gettime()>=gAnimOfferUntil[playerid]||!AnimCanAct(playerid)||!AnimNear(playerid,p)||gGeneration[p]!=gAnimPeerGen[playerid]||gAnimPeer[p]!=playerid||gAnimPeerGen[p]!=gGeneration[playerid])
    {AnimClearOffer(playerid,true);return 1;}
    AnimClearOffer(playerid,false);
    new Float:x,Float:y,Float:z,Float:px,Float:py,Float:pz;
    GetPlayerPos(playerid,x,y,z);GetPlayerPos(p,px,py,pz);
    // Face one another without repositioning either player. Native trig is
    // evaluated only on accepted offers, not in the player update loop.
    new Float:best=-100000.0,Float:heading;
    for(new i=0;i<360;i+=5)
    {
        new Float:dot=-(px-x)*floatsin(float(i),degrees)+(py-y)*floatcos(float(i),degrees);
        if(dot>best){best=dot;heading=float(i);}
    }
    SetPlayerFacingAngle(playerid,heading);
    SetPlayerFacingAngle(p,heading<180.0?heading+180.0:heading-180.0);
    if(!AnimPlay(playerid,gAnimPairLib[kind],gAnimPairB[kind],false,3200)||!AnimPlay(p,gAnimPairLib[kind],gAnimPairA[kind],false,3200))
    {AnimStopPose(playerid,true);AnimStopPose(p,true);return AnimNotice(playerid,"Etkilesim baslatilamadi.");}
    gAnimStartPeer[playerid]=p;gAnimStartPeer[p]=playerid;
    gAnimStartGen[playerid]=gGeneration[p];gAnimStartGen[p]=gGeneration[playerid];
    gAnimStartSerial[playerid]=gAnimSerial[p];gAnimStartSerial[p]=gAnimSerial[playerid];
    AnimNotice(playerid,"Etkilesim kabul edildi.");AnimNotice(p,"Etkilesim kabul edildi.");
    return 1;
}
stock AnimKeys(playerid,KEY:newkeys,KEY:oldkeys)
{
    if(!gAnimOfferUntil[playerid]||!gAnimIncoming[playerid])return 0;
    if((newkeys&KEY_YES)&&!(oldkeys&KEY_YES))return AnimRespond(playerid,true);
    if((newkeys&KEY_NO)&&!(oldkeys&KEY_NO))return AnimRespond(playerid,false);
    return 0;
}
stock AnimUpdate(playerid)
{
    if(!gAnimOwned[playerid]&&!gAnimTimer[playerid]&&!gAnimOfferUntil[playerid]&&!gAnimWalk[playerid]&&gCefMode[playerid]!=ANIM_MODE)return 1;
    new now=GetTickCount();if(now-gAnimTick[playerid]<150)return 1;gAnimTick[playerid]=now;
    if(gAnimOfferUntil[playerid]&&(gettime()>=gAnimOfferUntil[playerid]||!AnimCanAct(playerid)||!AnimNear(playerid,gAnimPeer[playerid])))AnimClearOffer(playerid,true);
    if(!AnimCanAct(playerid,true)){if(gAnimOwned[playerid]||gAnimTimer[playerid])AnimStopPose(playerid,true);if(gCefMode[playerid]==ANIM_MODE)SavanaCefClose(playerid);return 1;}
    new KEY:keys;new updown,leftright;GetPlayerKeys(playerid,keys,updown,leftright);
    new bool:walk=gAnimWalk[playerid]>0&&!gCefOpen[playerid]&&updown==-128&&(keys&KEY_WALK)!=0&&!(keys&(KEY_SPRINT|KEY_JUMP|KEY_FIRE|KEY_HANDBRAKE));
    if(gAnimWalking[playerid])
    {
        if(!walk)AnimStopPose(playerid,true);
        return 1;
    }
    if(gAnimOwned[playerid]||gAnimTimer[playerid])
    {
        if(updown||leftright||(keys&(KEY_JUMP|KEY_SPRINT|KEY_FIRE))||(gAnimUntil[playerid]&&now-gAnimUntil[playerid]>=0))AnimStopPose(playerid,true);
        return 1;
    }
    if(walk&&ApplyAnimation(playerid,"PED",gAnimWalkNames[gAnimWalk[playerid]],4.1,true,true,true,false,0,SYNC_ALL))
    {gAnimOwned[playerid]=true;gAnimWalking[playerid]=true;}
    return 1;
}
stock AnimSnapshot(playerid)
{
    if(!AnimValid(playerid)||!gCefPage[playerid])return 1;
    new data[6200],part[160],bool:first=true;
    gAnimRev[playerid]++;
    format(data,sizeof data,"{\"rev\":%d,\"walk\":%d,\"test\":%d,\"fav\":[",gAnimRev[playerid],gAnimWalk[playerid],_:gAnimTest[playerid]);
    for(new i=0;i<ANIM_COUNT;i++)if(gAnimFav[playerid][i]&&gAnimAvailable[i])
    {format(part,sizeof part,"%s%d",first?"":",",i+1);strcat(data,part,sizeof data);first=false;}
    strcat(data,"],\"unavailable\":[",sizeof data);first=true;
    for(new i=0;i<ANIM_COUNT;i++)if(!gAnimAvailable[i])
    {format(part,sizeof part,"%s%d",first?"":",",i+1);strcat(data,part,sizeof data);first=false;}
    strcat(data,"],\"near\":[",sizeof data);first=true;
    for(new i=0,limit=PlayerSlotLimit(),count=0;i<limit&&count<16;i++)if(AnimNear(playerid,i))
    {
        format(part,sizeof part,"%s[%d,\"%s\"]",first?"":",",i,gCharName[i]);strcat(data,part,sizeof data);first=false;count++;
    }
    strcat(data,"],\"native\":[",sizeof data);first=true;
    new total=0;
    if(gAnimTest[playerid])for(new i=1;i<=ANIM_NATIVE_MAX;i++)
    {
        if(!gAnimNativeLib[i][0]||!gAnimNativeClip[i][0])continue;
        if(gAnimQuery[playerid][0]&&strfind(gAnimNativeLib[i],gAnimQuery[playerid],true)==-1&&strfind(gAnimNativeClip[i],gAnimQuery[playerid],true)==-1)continue;
        if(total>=gAnimPage[playerid]*ANIM_PAGE&&total<(gAnimPage[playerid]+1)*ANIM_PAGE)
        {format(part,sizeof part,"%s[%d,\"%s\",\"%s\"]",first?"":",",i,gAnimNativeLib[i],gAnimNativeClip[i]);strcat(data,part,sizeof data);first=false;}
        total++;
    }
    format(part,sizeof part,"],\"page\":%d,\"total\":%d}",gAnimPage[playerid],total);strcat(data,part,sizeof data);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:anim",CEF_STR(data));
    return 1;
}
stock AnimCommand(playerid,const cmdtext[])
{
    if(!strcmp(cmdtext,"/animiptal",true)){AnimInterrupt(playerid,true);return 1;}
    if(!strcmp(cmdtext,"/animkabul",true))return AnimRespond(playerid,true);
    if(!strcmp(cmdtext,"/animred",true))return AnimRespond(playerid,false);
    new bool:test=!strcmp(cmdtext,"/animtest",true);
    if(!test&&strcmp(cmdtext,"/anim",true)&&strcmp(cmdtext,"/animasyon",true))return 0;
    if(test&&!AdminLevel(playerid))return AnimNotice(playerid,"Bu komut yetkililere ozel.");
    if(!AnimCanAct(playerid,true)||!AnimLoad(playerid))return AnimNotice(playerid,"Su anda animasyon kullanamazsin.");
    if(gCefMode[playerid]==ANIM_MODE){SavanaCefClose(playerid);return 1;}
    AnimInterrupt(playerid,true);
    gAnimTest[playerid]=test;gAnimPage[playerid]=0;gAnimQuery[playerid][0]=EOS;
    return SavanaCefOpenMode(playerid,ANIM_MODE);
}
public SavanaCefAnimAction(playerid,browserid,action,id,arg,revision)
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=ANIM_MODE||revision!=gAnimRev[playerid])return 1;
    new now=GetTickCount();if(now-gAnimLast[playerid]<250)return 1;gAnimLast[playerid]=now;
    new query[224],bool:ok;
    switch(action)
    {
        case 1:
        {
            if(id<=0||id>ANIM_COUNT||!gAnimAvailable[id-1])return 1;
            if(!gAnimTest[playerid])SavanaCefClose(playerid);
            AnimPlay(playerid,gAnimCatalog[id-1][AN_LIB],gAnimCatalog[id-1][AN_CLIP],gAnimCatalog[id-1][AN_LOOP]!=0,gAnimCatalog[id-1][AN_MS]);return 1;
        }
        case 2:
        {
            if(id<=0||id>ANIM_COUNT||!gAnimAvailable[id-1])return 1;
            if(gAnimFav[playerid][id-1])mysql_format(gDB,query,sizeof query,"DELETE FROM character_animation_favorites WHERE character_id=%d AND animation_id=%d",gCharId[playerid],id);
            else mysql_format(gDB,query,sizeof query,"INSERT IGNORE INTO character_animation_favorites(character_id,animation_id) VALUES(%d,%d)",gCharId[playerid],id);
            ok=InvSQL(query);if(ok)gAnimFav[playerid][id-1]=!gAnimFav[playerid][id-1];
        }
        case 3:
        {
            if(id<0||id>=sizeof gAnimWalkNames)return 1;
            mysql_format(gDB,query,sizeof query,"INSERT INTO character_animation_settings(character_id,walk_style) VALUES(%d,%d) ON DUPLICATE KEY UPDATE walk_style=VALUES(walk_style)",gCharId[playerid],id);
            ok=InvSQL(query);if(ok){AnimStopPose(playerid,true);gAnimWalk[playerid]=id;}
        }
        case 4:return AnimOffer(playerid,id,arg);
        case 5:{AnimStopPose(playerid,true);AnimClearOffer(playerid,true);return AnimSnapshot(playerid);}
        case 6:return AnimSnapshot(playerid);
        case 7:
        {
            if(!gAnimTest[playerid]||!AdminLevel(playerid)||id<1||id>ANIM_NATIVE_MAX||!gAnimNativeLib[id][0]||!gAnimNativeClip[id][0])return 1;
            AnimPlay(playerid,gAnimNativeLib[id],gAnimNativeClip[id],false,5000);return AnimSnapshot(playerid);
        }
        default:return 1;
    }
    if(!ok)AnimNotice(playerid,"Kaydedilemedi. Tekrar deneyin.");
    return AnimSnapshot(playerid);
}
public SavanaCefAnimSearch(playerid,browserid,page,revision,const query[])
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=ANIM_MODE||!gAnimTest[playerid]||!AdminLevel(playerid)||revision!=gAnimRev[playerid]||page<0||page>ANIM_NATIVE_MAX/ANIM_PAGE||strlen(query)>32)return 1;
    new now=GetTickCount();if(now-gAnimLast[playerid]<250)return 1;gAnimLast[playerid]=now;
    for(new i=0;query[i];i++)if(!((query[i]>='a'&&query[i]<='z')||(query[i]>='A'&&query[i]<='Z')||(query[i]>='0'&&query[i]<='9')||query[i]=='_'))return 1;
    format(gAnimQuery[playerid],33,"%s",query);gAnimPage[playerid]=page;
    return AnimSnapshot(playerid);
}
