// Bounded, sequential CEF chunks. Keep avatar limit unchanged; only shared media uses HD.
// Eight transient slots, tied to player generation and browser. No external URLs or files.
#define PHONE_MEDIA_LIMIT (65536)
#define PHONE_MEDIA_CHUNK (1024)
#define PHONE_MEDIA_SLOTS (8)
new gMediaOwner[PHONE_MEDIA_SLOTS],gMediaGeneration[PHONE_MEDIA_SLOTS],gMediaBrowser[PHONE_MEDIA_SLOTS],gMediaAt[PHONE_MEDIA_SLOTS],gMediaLength[PHONE_MEDIA_SLOTS],gMediaAction[PHONE_MEDIA_SLOTS],gMediaTarget[PHONE_MEDIA_SLOTS],gMediaRevision[PHONE_MEDIA_SLOTS];
new gMediaData[PHONE_MEDIA_SLOTS][PHONE_MEDIA_LIMIT+1],gMediaCommit=-1,gMediaReadAt[MAX_PLAYERS];
stock PhoneMediaFind(playerid)
{
    for(new i;i<PHONE_MEDIA_SLOTS;i++)if(gMediaOwner[i]==playerid+1&&gMediaGeneration[i]==gGeneration[playerid]&&gMediaBrowser[i]==gCefBrowser[playerid]&&GetTickCount()-gMediaAt[i]<30000)return i;
    return -1;
}
stock PhoneMediaRelease(playerid)
{
    for(new i;i<PHONE_MEDIA_SLOTS;i++)if(gMediaOwner[i]==playerid+1){gMediaOwner[i]=0;gMediaLength[i]=0;gMediaData[i][0]=EOS;}
    gMediaReadAt[playerid]=0;return 1;
}
stock bool:PhoneMediaText(const value[],bool:final=false)
{
    new len=strlen(value);
    if(!len||len>(final?PHONE_MEDIA_LIMIT:PHONE_MEDIA_CHUNK)||len%4)return false;
    if(final&&(len<32||strfind(value,"/9j/",false)!=0))return false;
    for(new i;i<len;i++)
    {
        new c=value[i];if(c=='='&&i>=len-2)continue;
        if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='+'||c=='/')continue;
        return false;
    }
    return true;
}
stock PhoneMediaAck(playerid,offset)
{
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:mediaack",CEF_INT(offset));return 1;
}
stock PhoneMediaRead(playerid,kind,id,offset)
{
    if((kind!=1&&kind!=2)||id<=0||offset<0||offset>=PHONE_MEDIA_LIMIT||offset%PHONE_MEDIA_CHUNK)return 1;
    new now=GetTickCount();if(gMediaReadAt[playerid]&&now-gMediaReadAt[playerid]<20)return 1;gMediaReadAt[playerid]=now;
    new q[450],charid=gCharId[playerid];
    if(kind==1)mysql_format(gDB,q,sizeof q,"SELECT LENGTH(m.image_hd) AS total,SUBSTRING(m.image_hd,%d,%d) AS piece FROM phone_messages m JOIN phone_profiles p ON p.character_id=%d WHERE m.id=%d AND (m.sender_id=%d OR m.receiver_id=%d) AND p.powered=1 AND p.airplane=0",offset+1,PHONE_MEDIA_CHUNK,charid,id,charid,charid);
    else mysql_format(gDB,q,sizeof q,"SELECT LENGTH(t.image_hd) AS total,SUBSTRING(t.image_hd,%d,%d) AS piece FROM phone_tweets t JOIN phone_profiles p ON p.character_id=%d WHERE t.id=%d AND t.hidden_at=0 AND p.powered=1 AND p.airplane=0",offset+1,PHONE_MEDIA_CHUNK,charid,id);
    new Cache:r=mysql_query(gDB,q),total,piece[PHONE_MEDIA_CHUNK+1];
    if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1){cache_get_value_name_int(0,"total",total);cache_get_value_name(0,"piece",piece,sizeof piece);}
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(total>PHONE_MEDIA_LIMIT||!PhoneMediaText(piece)){total=0;piece[0]=EOS;}
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:mediapiece",CEF_INT(kind),CEF_INT(id),CEF_INT(offset),CEF_INT(total),CEF_STR(piece));return 1;
}
stock PhoneMediaEvent(playerid,op,a,b,c,const value[])
{
    if(!PhoneValid(playerid)||gPhoneCloseTimer[playerid])return 1;
    if(op==3)return PhoneMediaRead(playerid,a,b,c);
    new slot=PhoneMediaFind(playerid),now=GetTickCount();
    if(op==0)
    {
        if((a!=60&&a!=62)||c!=gPhoneRevision[playerid]||(a==60&&b<=0))return PhoneMediaAck(playerid,-1);
        if(slot>=0)return PhoneMediaAck(playerid,-1);
        new profile[E_PHONE_PROFILE];if(!PhoneProfile(gCharId[playerid],profile,false)||!profile[PH_POWERED]||!profile[PH_NUMBER]||profile[PH_AIRPLANE])return PhoneMediaAck(playerid,-1);
        for(new i;i<PHONE_MEDIA_SLOTS;i++)if(!gMediaOwner[i]||now-gMediaAt[i]>=30000){slot=i;break;}
        if(slot<0)return PhoneMediaAck(playerid,-1);
        gMediaOwner[slot]=playerid+1;gMediaGeneration[slot]=gGeneration[playerid];gMediaBrowser[slot]=gCefBrowser[playerid];gMediaAt[slot]=now;gMediaLength[slot]=0;gMediaAction[slot]=a;gMediaTarget[slot]=b;gMediaRevision[slot]=c;gMediaData[slot][0]=EOS;
        return PhoneMediaAck(playerid,0);
    }
    if(slot<0)return PhoneMediaAck(playerid,-1);
    if(op==1)
    {
        new len=strlen(value);
        if(a!=gMediaLength[slot]||!PhoneMediaText(value)||a+len>PHONE_MEDIA_LIMIT){PhoneMediaRelease(playerid);return PhoneMediaAck(playerid,-1);}
        strcat(gMediaData[slot],value,PHONE_MEDIA_LIMIT+1);gMediaLength[slot]+=len;gMediaAt[slot]=now;
        return PhoneMediaAck(playerid,gMediaLength[slot]);
    }
    if(op==2)
    {
        if(a!=gMediaAction[slot]||b!=gMediaTarget[slot]||c!=gMediaRevision[slot]||c!=gPhoneRevision[playerid]||!PhoneMediaText(gMediaData[slot],true)){PhoneMediaRelease(playerid);return PhoneMediaAck(playerid,-1);}
        gMediaCommit=slot;PhoneAction(playerid,a,b,0,c,value);gMediaCommit=-1;PhoneMediaRelease(playerid);return 1;
    }
    if(op==4)PhoneMediaRelease(playerid);
    return 1;
}
