// Phone social protocol. Actions 42-49 are reserved after existing action 41 (taxi search).
#define SOCIAL_PAGE_SIZE (20)
#define SOCIAL_HEX_LIMIT (2240)
#define SOCIAL_POST_DELAY (8)
#define SOCIAL_COMMENT_DELAY (4)

// Strict RFC 3629 UTF-8, max 280 scalar values; no control bytes except newline/tab.
stock SocialHexByte(const hex[],index)
{
    new hi=hex[index],lo=hex[index+1];
    return ((hi<='9'?hi-'0':hi-'a'+10)<<4)|(lo<='9'?lo-'0':lo-'a'+10);
}
stock bool:SocialText(const hex[])
{
    if(!PhoneHex(hex,SOCIAL_HEX_LIMIT))return false;
    new len=strlen(hex),i,count,value,extra,next;new bool:content;
    while(i<len)
    {
        value=SocialHexByte(hex,i);i+=2;extra=0;
        if(value<128){if((value<32 && value!=9 && value!=10 && value!=13)||value==127)return false;}
        else if(value>=194&&value<=223){value&=31;extra=1;}
        else if(value>=224&&value<=239){value&=15;extra=2;}
        else if(value>=240&&value<=244){value&=7;extra=3;}
        else return false;
        if(i+extra*2>len)return false;
        for(new j;j<extra;j++)
        {
            next=SocialHexByte(hex,i);i+=2;
            if(next<128||next>191)return false;
            value=(value<<6)|(next&63);
        }
        if((extra==1&&value<128)||(extra==2&&value<2048)||(extra==3&&value<65536)||value>0x10FFFF||(value>=0xD800&&value<=0xDFFF)||(value>=128&&value<=159))return false;
        if(value>32)content=true;
        if(++count>280)return false;
    }
    return content;
}
stock SocialOwner(postid)
{
    new query[160],owner;
    mysql_format(gDB,query,sizeof query,"SELECT author_id FROM phone_tweets WHERE id=%d AND hidden_at=0",postid);
    new Cache:r=mysql_query(gDB,query);
    if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1)cache_get_value_name_int(0,"author_id",owner);
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    return owner;
}
stock SocialPulse(postid,kind,actor)
{
    // Only authenticated open CEF phone sessions receive invalidation. No private data or user text in broadcast.
    for(new p,limit=PlayerSlotLimit();p<limit;p++)
    {
        if(p==actor||!IsPlayerConnected(p)||!CharacterReady(p)||gCefMode[p]!=PHONE_MODE||!gCefPage[p])continue;
        CEF_EmitEvent(p,gCefBrowser[p],"savana:socialpulse",CEF_INT(postid),CEF_INT(kind));
    }
    return 1;
}
stock SocialNotify(charid,kind,actorid)
{
    if(charid==actorid)return 1;
    new p=PhoneOnline(charid),profile[E_PHONE_PROFILE];
    if(p==INVALID_PLAYER_ID||!PhoneProfile(charid,profile,false)||!profile[PH_NUMBER]||!profile[PH_POWERED]||profile[PH_AIRPLANE]||profile[PH_SILENT])return 1;
    SendClientMessage(p,COLOR_INFO,kind==2?"Savana Mobil | Tweetiniz begenildi.":"Savana Mobil | Tweetinize yeni yorum geldi.");
    return 1;
}
stock SocialEmitTweet(playerid,index)
{
    new tid,author,media,stamp,likes,liked,comments,avatar,body[SOCIAL_HEX_LIMIT+1],name[25];
    cache_get_value_name_int(index,"id",tid);cache_get_value_name_int(index,"author_id",author);
    cache_get_value_name_int(index,"media",media);cache_get_value_name_int(index,"created_at",stamp);
    cache_get_value_name_int(index,"likes",likes);cache_get_value_name_int(index,"liked",liked);cache_get_value_name_int(index,"comments",comments);
    cache_get_value_name_int(index,"avatar",avatar);cache_get_value_name(index,"body_hex",body,sizeof body);cache_get_value_name(index,"character_name",name,sizeof name);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:socialtweet",CEF_INT(tid),CEF_STR(name),CEF_STR(body),CEF_INT(media),CEF_INT(stamp),CEF_INT(likes),CEF_INT(liked),CEF_INT(comments),CEF_INT(author==gCharId[playerid]),CEF_INT(avatar));
    return 1;
}
stock SocialList(playerid,postid,before=0)
{
    if(postid<0||before<0)return PhoneNotice(playerid,"Gecersiz sayfa.");
    new query[1400],id=gCharId[playerid],browserid=gCefBrowser[playerid],admin=AdminLevel(playerid)>0;
    mysql_format(gDB,query,sizeof query,"SELECT t.id,t.author_id,t.body_hex,t.media,t.created_at,c.character_name,p.avatar,(SELECT COUNT(*) FROM phone_tweet_likes l WHERE l.tweet_id=t.id) AS likes,EXISTS(SELECT 1 FROM phone_tweet_likes l WHERE l.tweet_id=t.id AND l.character_id=%d) AS liked,(SELECT COUNT(*) FROM phone_tweet_comments m WHERE m.tweet_id=t.id AND m.hidden_at=0) AS comments FROM phone_tweets t JOIN characters c ON c.id=t.author_id JOIN phone_profiles p ON p.character_id=t.author_id WHERE t.hidden_at=0 AND (%d=0 OR t.id=%d) AND (%d=0 OR t.id<%d OR %d<>0) ORDER BY t.id DESC LIMIT %d",id,postid,postid,before,before,postid,postid?1:SOCIAL_PAGE_SIZE);
    new Cache:r=mysql_query(gDB,query);
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return PhoneNotice(playerid,"Tweetler okunamadi.");}
    new rows=cache_num_rows();
    CEF_EmitEvent(playerid,browserid,"savana:socialstart",CEF_INT(postid),CEF_INT(before),CEF_INT(rows),CEF_INT(admin));
    for(new i;i<rows;i++)SocialEmitTweet(playerid,i);
    cache_delete(r);
    if(postid&&rows)
    {
        mysql_format(gDB,query,sizeof query,"SELECT m.id,m.author_id,m.body_hex,m.created_at,c.character_name,p.avatar FROM phone_tweet_comments m JOIN characters c ON c.id=m.author_id JOIN phone_profiles p ON p.character_id=m.author_id WHERE m.tweet_id=%d AND m.hidden_at=0 AND (%d=0 OR m.id<%d) ORDER BY m.id DESC LIMIT %d",postid,before,before,SOCIAL_PAGE_SIZE);
        r=mysql_query(gDB,query);
        if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return PhoneNotice(playerid,"Yorumlar okunamadi.");}
        rows=cache_num_rows();
        for(new i;i<rows;i++)
        {
            new cid,author,stamp,avatar,body[SOCIAL_HEX_LIMIT+1],name[25];
            cache_get_value_name_int(i,"id",cid);cache_get_value_name_int(i,"author_id",author);cache_get_value_name_int(i,"created_at",stamp);cache_get_value_name_int(i,"avatar",avatar);
            cache_get_value_name(i,"body_hex",body,sizeof body);cache_get_value_name(i,"character_name",name,sizeof name);
            CEF_EmitEvent(playerid,browserid,"savana:socialcomment",CEF_INT(cid),CEF_STR(name),CEF_STR(body),CEF_INT(stamp),CEF_INT(author==id),CEF_INT(avatar));
        }
        cache_delete(r);
    }
    CEF_EmitEvent(playerid,browserid,"savana:socialend",CEF_INT(postid),CEF_INT(before),CEF_INT(rows));
    return 1;
}
stock SocialWritePost(playerid,media,const hex[])
{
    if(media<0||media>6||(!strlen(hex)&&!media)||(strlen(hex)&&!SocialText(hex)))return PhoneNotice(playerid,"Gecersiz tweet veya medya.");
    new q[2800],id=gCharId[playerid],now=gettime();
    mysql_format(gDB,q,sizeof q,"INSERT INTO phone_tweets(author_id,body_hex,media,created_at) SELECT %d,'%e',%d,%d FROM DUAL WHERE NOT EXISTS(SELECT 1 FROM phone_tweets WHERE author_id=%d AND created_at>%d)",id,hex,media,now,id,now-SOCIAL_POST_DELAY);
    new Cache:r=mysql_query(gDB,q),postid,ok;
    if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0){ok=cache_affected_rows();if(ok==1)postid=cache_insert_id();}
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(!postid)return PhoneNotice(playerid,"Tweet gonderilemedi. Biraz bekleyip tekrar deneyin.");
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:socialack",CEF_INT(45),CEF_INT(postid));
    SocialPulse(postid,1,playerid);
    return SocialList(playerid,0);
}
stock SocialWriteComment(playerid,postid,const hex[])
{
    new owner=SocialOwner(postid);
    if(!owner||!SocialText(hex))return PhoneNotice(playerid,"Gecersiz tweet veya yorum.");
    new q[2800],id=gCharId[playerid],now=gettime();
    mysql_format(gDB,q,sizeof q,"INSERT INTO phone_tweet_comments(tweet_id,author_id,body_hex,created_at) SELECT %d,%d,'%e',%d FROM DUAL WHERE NOT EXISTS(SELECT 1 FROM phone_tweet_comments WHERE author_id=%d AND created_at>%d)",postid,id,hex,now,id,now-SOCIAL_COMMENT_DELAY);
    if(!InvSQL(q,1))return PhoneNotice(playerid,"Yorum gonderilemedi. Biraz bekleyip tekrar deneyin.");
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:socialack",CEF_INT(47),CEF_INT(postid));
    SocialNotify(owner,3,id);SocialPulse(postid,3,playerid);
    return SocialList(playerid,postid);
}
stock SocialLike(playerid,postid,wanted,detail)
{
    if(wanted<0||wanted>1)return PhoneNotice(playerid,"Gecersiz begeni.");
    new owner=SocialOwner(postid);
    if(!owner)return PhoneNotice(playerid,"Tweet bulunamadi.");
    new q[320],id=gCharId[playerid];
    if(wanted)mysql_format(gDB,q,sizeof q,"INSERT IGNORE INTO phone_tweet_likes(tweet_id,character_id,created_at) VALUES(%d,%d,%d)",postid,id,gettime());
    else mysql_format(gDB,q,sizeof q,"DELETE FROM phone_tweet_likes WHERE tweet_id=%d AND character_id=%d",postid,id);
    new Cache:r=mysql_query(gDB,q);new newly;new bool:ok=r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0;
    if(ok)newly=cache_affected_rows();
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(!ok)return PhoneNotice(playerid,"Begeni kaydedilemedi.");
    if(wanted&&newly==1)SocialNotify(owner,2,id);
    if(newly)SocialPulse(postid,2,playerid);
    return SocialList(playerid,detail?postid:0);
}
stock SocialHide(playerid,postid,commentid)
{
    new owner=SocialOwner(postid),q[384],id=gCharId[playerid],admin=AdminLevel(playerid);
    if(!owner||commentid<0)return PhoneNotice(playerid,"Tweet bulunamadi.");
    if(!commentid)
    {
        if(owner!=id&&!admin)return PhoneNotice(playerid,"Bu tweet size ait degil.");
        mysql_format(gDB,q,sizeof q,"UPDATE phone_tweets SET hidden_at=%d,hidden_by=%d WHERE id=%d AND hidden_at=0",gettime(),id,postid);
    }
    else
    {
        mysql_format(gDB,q,sizeof q,"UPDATE phone_tweet_comments SET hidden_at=%d,hidden_by=%d WHERE id=%d AND tweet_id=%d AND hidden_at=0 AND (author_id=%d OR %d<>0)",gettime(),id,commentid,postid,id,admin);
    }
    if(!InvSQL(q,1))return PhoneNotice(playerid,"Icerik kaldirilamadi.");
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:socialack",CEF_INT(48),CEF_INT(commentid?postid:0));
    SocialPulse(postid,4,playerid);
    return SocialList(playerid,commentid?postid:0);
}
stock SocialAction(playerid,action,a,b,const hex[])
{
    if(action==43)return SocialList(playerid,0,a);
    if(action==44&&a>0)return SocialList(playerid,a,b);
    if(action==45)return SocialWritePost(playerid,a,hex);
    // b=desired state; hex holds detail flag, limited to exactly "1" or empty.
    if(action==46&&(!strlen(hex)||!strcmp(hex,"1")))return SocialLike(playerid,a,b,!strcmp(hex,"1"));
    if(action==47)return SocialWriteComment(playerid,a,hex);
    if(action==48)return SocialHide(playerid,a,b);
    return PhoneNotice(playerid,"Gecersiz sosyal islem.");
}
