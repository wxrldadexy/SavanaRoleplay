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
stock bool:SocialHandleChar(c)
{
    return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_';
}
stock SocialMentionNotify(playerid,const hex[])
{
    new notified[8],count,len=strlen(hex),id=gCharId[playerid];
    for(new i;i<len&&count<sizeof notified;i+=2)
    {
        if(SocialHexByte(hex,i)!='@'||(i>=2&&SocialHandleChar(SocialHexByte(hex,i-2))))continue;
        new handle[40],n,j=i+2;
        while(j<len&&SocialHandleChar(SocialHexByte(hex,j)))
        {
            if(n<sizeof handle-1)handle[n++]=SocialHexByte(hex,j);
            j+=2;
        }
        if(j-i-2!=n*2||n<2)continue;
        handle[n]=EOS;
        new q[760];mysql_format(gDB,q,sizeof q,"SELECT c.id FROM characters c JOIN phone_profiles p ON p.character_id=c.id WHERE p.number IS NOT NULL AND (CASE WHEN EXISTS(SELECT 1 FROM characters d WHERE d.id<c.id AND REPLACE(d.character_name,'_','')=REPLACE(c.character_name,'_','')) THEN CONCAT(REPLACE(c.character_name,'_',''),c.id) ELSE REPLACE(c.character_name,'_','') END)='%e' LIMIT 1",handle);
        new Cache:r=mysql_query(gDB,q),target;
        if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1)cache_get_value_name_int(0,"id",target);
        if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
        if(!target||target==id)continue;
        new bool:duplicate=false;for(new k;k<count;k++)if(notified[k]==target)duplicate=true;
        if(duplicate)continue;
        notified[count++]=target;
        new p=PhoneOnline(target),profile[E_PHONE_PROFILE];
        if(p==INVALID_PLAYER_ID||!PhoneProfile(target,profile,false)||!profile[PH_NUMBER]||!profile[PH_POWERED]||profile[PH_AIRPLANE])continue;
        PhoneVibrate(p,profile[PH_SILENT]);
        if(!profile[PH_SILENT])SendClientMessage(p,COLOR_INFO,"Savana Mobil | Twitter'da etiketlendin.");
        new sender[25];CharDisplayName(gCharName[playerid],sender,sizeof sender);
        PhonePeekNotify(p,2,sender,hex);
        if(gCefMode[p]==PHONE_MODE&&gCefPage[p])CEF_EmitEvent(p,gCefBrowser[p],"savana:socialmention",CEF_INT(profile[PH_SILENT]));
    }
    return 1;
}
stock SocialEmitTweet(playerid,index)
{
    new tid,author,media,stamp,likes,liked,comments,avatar,body[SOCIAL_HEX_LIMIT+1],name[25],handle[40],verified,photo[PHONE_PHOTO_LIMIT+1];
    cache_get_value_name_int(index,"id",tid);cache_get_value_name_int(index,"author_id",author);
    cache_get_value_name_int(index,"media",media);cache_get_value_name_int(index,"created_at",stamp);
    cache_get_value_name_int(index,"likes",likes);cache_get_value_name_int(index,"liked",liked);cache_get_value_name_int(index,"comments",comments);
    cache_get_value_name_int(index,"avatar",avatar);cache_get_value_name(index,"body_hex",body,sizeof body);cache_get_value_name(index,"character_name",name,sizeof name);
    cache_get_value_name(index,"handle",handle,sizeof handle);cache_get_value_name_int(index,"verified",verified);cache_get_value_name(index,"profile_photo",photo,sizeof photo);if(!PhonePhotoValid(photo))photo[0]=EOS;
    new image[PHONE_PHOTO_LIMIT+1],hd;cache_get_value_name_int(index,"hd",hd);cache_get_value_name(index,"image_b64",image,sizeof image);if(!PhonePhotoValid(image))image[0]=EOS;
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:socialtweet",CEF_INT(tid),CEF_STR(name),CEF_STR(body),CEF_INT(media),CEF_INT(stamp),CEF_INT(likes),CEF_INT(liked),CEF_INT(comments),CEF_INT(author==gCharId[playerid]),CEF_INT(avatar),CEF_INT(author),CEF_STR(handle),CEF_INT(verified),CEF_STR(photo),CEF_STR(image),CEF_INT(hd));
    return 1;
}
stock SocialList(playerid,postid,before=0,authorFilter=0)
{
    if(postid<0||before<0)return PhoneNotice(playerid,"Gecersiz sayfa.");
    new query[2000],id=gCharId[playerid],browserid=gCefBrowser[playerid],admin=AdminLevel(playerid)>0;
    mysql_format(gDB,query,sizeof query,"SELECT t.id,t.author_id,t.body_hex,t.media,t.image_b64,(LENGTH(t.image_hd)>0) AS hd,t.created_at,c.character_name,0 AS avatar,p.profile_photo,CASE WHEN EXISTS(SELECT 1 FROM characters d WHERE d.id<c.id AND REPLACE(d.character_name,'_','')=REPLACE(c.character_name,'_','')) THEN CONCAT(REPLACE(c.character_name,'_',''),c.id) ELSE REPLACE(c.character_name,'_','') END AS handle,p.social_verified AS verified,(SELECT COUNT(*) FROM phone_tweet_likes l WHERE l.tweet_id=t.id) AS likes,EXISTS(SELECT 1 FROM phone_tweet_likes l WHERE l.tweet_id=t.id AND l.character_id=%d) AS liked,(SELECT COUNT(*) FROM phone_tweet_comments m WHERE m.tweet_id=t.id AND m.hidden_at=0) AS comments FROM phone_tweets t JOIN characters c ON c.id=t.author_id JOIN phone_profiles p ON p.character_id=t.author_id WHERE t.hidden_at=0 AND (%d=0 OR t.author_id=%d) AND (%d=0 OR t.id=%d) AND (%d=0 OR t.id<%d OR %d<>0) ORDER BY t.id DESC LIMIT %d",id,authorFilter,authorFilter,postid,postid,before,before,postid,postid?1:SOCIAL_PAGE_SIZE);
    new Cache:r=mysql_query(gDB,query);
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return PhoneNotice(playerid,"Tweetler okunamadi.");}
    new rows=cache_num_rows();
    CEF_EmitEvent(playerid,browserid,"savana:socialstart",CEF_INT(postid),CEF_INT(before),CEF_INT(rows),CEF_INT(admin));
    for(new i;i<rows;i++)SocialEmitTweet(playerid,i);
    cache_delete(r);
    if(postid&&rows)
    {
        mysql_format(gDB,query,sizeof query,"SELECT m.id,m.author_id,m.body_hex,m.created_at,c.character_name,0 AS avatar,p.profile_photo,CASE WHEN EXISTS(SELECT 1 FROM characters d WHERE d.id<c.id AND REPLACE(d.character_name,'_','')=REPLACE(c.character_name,'_','')) THEN CONCAT(REPLACE(c.character_name,'_',''),c.id) ELSE REPLACE(c.character_name,'_','') END AS handle,p.social_verified AS verified FROM phone_tweet_comments m JOIN characters c ON c.id=m.author_id JOIN phone_profiles p ON p.character_id=m.author_id WHERE m.tweet_id=%d AND m.hidden_at=0 AND (%d=0 OR m.id<%d) ORDER BY m.id DESC LIMIT %d",postid,before,before,SOCIAL_PAGE_SIZE);
        r=mysql_query(gDB,query);
        if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return PhoneNotice(playerid,"Yorumlar okunamadi.");}
        rows=cache_num_rows();
        for(new i;i<rows;i++)
        {
            new cid,author,stamp,avatar,body[SOCIAL_HEX_LIMIT+1],name[25],handle[40],verified,photo[PHONE_PHOTO_LIMIT+1];
            cache_get_value_name_int(i,"id",cid);cache_get_value_name_int(i,"author_id",author);cache_get_value_name_int(i,"created_at",stamp);cache_get_value_name_int(i,"avatar",avatar);
            cache_get_value_name(i,"body_hex",body,sizeof body);cache_get_value_name(i,"character_name",name,sizeof name);
            cache_get_value_name(i,"handle",handle,sizeof handle);cache_get_value_name_int(i,"verified",verified);cache_get_value_name(i,"profile_photo",photo,sizeof photo);if(!PhonePhotoValid(photo))photo[0]=EOS;
            CEF_EmitEvent(playerid,browserid,"savana:socialcomment",CEF_INT(cid),CEF_STR(name),CEF_STR(body),CEF_INT(stamp),CEF_INT(author==id),CEF_INT(avatar),CEF_INT(author),CEF_STR(handle),CEF_INT(verified),CEF_STR(photo));
        }
        cache_delete(r);
    }
    CEF_EmitEvent(playerid,browserid,"savana:socialend",CEF_INT(postid),CEF_INT(before),CEF_INT(rows));
    return 1;
}
stock SocialWritePost(playerid,media,const hex[])
{
    if(media!=0||!SocialText(hex))return PhoneNotice(playerid,"Gecersiz tweet veya medya.");
    new q[2800],id=gCharId[playerid],now=gettime();
    mysql_format(gDB,q,sizeof q,"INSERT INTO phone_tweets(author_id,body_hex,media,created_at) SELECT %d,'%e',%d,%d FROM DUAL WHERE NOT EXISTS(SELECT 1 FROM phone_tweets WHERE author_id=%d AND created_at>%d)",id,hex,media,now,id,now-SOCIAL_POST_DELAY);
    new Cache:r=mysql_query(gDB,q),postid,ok;
    if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0){ok=cache_affected_rows();if(ok==1)postid=cache_insert_id();}
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(!postid)return PhoneNotice(playerid,"Tweet gonderilemedi. Biraz bekleyip tekrar deneyin.");
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:socialack",CEF_INT(45),CEF_INT(postid));
    SocialMentionNotify(playerid,hex);SocialPulse(postid,1,playerid);
    return SocialList(playerid,0);
}
stock SocialWritePhoto(playerid,const payload[])
{
    new split=strfind(payload,"|"),len=strlen(payload);
    if(split<0||split>SOCIAL_HEX_LIMIT||len> SOCIAL_HEX_LIMIT+PHONE_PHOTO_LIMIT+1)return PhoneNotice(playerid,"Gecersiz fotograf.");
    new hex[SOCIAL_HEX_LIMIT+1],photo[PHONE_PHOTO_LIMIT+1];
    strmid(hex,payload,0,split,sizeof hex);strmid(photo,payload,split+1,len,sizeof photo);
    if((strlen(hex)&&!SocialText(hex))||!strlen(photo)||!PhonePhotoValid(photo))return PhoneNotice(playerid,"Gecersiz fotograf.");
    static q[PHONE_MEDIA_LIMIT+4700];new id=gCharId[playerid],now=gettime();
    if(gMediaCommit>=0)mysql_format(gDB,q,sizeof q,"INSERT INTO phone_tweets(author_id,body_hex,media,image_b64,image_hd,created_at) SELECT %d,'%e',0,'%e','%s',%d FROM DUAL WHERE NOT EXISTS(SELECT 1 FROM phone_tweets WHERE author_id=%d AND created_at>%d)",id,hex,photo,gMediaData[gMediaCommit],now,id,now-SOCIAL_POST_DELAY);
    else mysql_format(gDB,q,sizeof q,"INSERT INTO phone_tweets(author_id,body_hex,media,image_b64,created_at) SELECT %d,'%e',0,'%e',%d FROM DUAL WHERE NOT EXISTS(SELECT 1 FROM phone_tweets WHERE author_id=%d AND created_at>%d)",id,hex,photo,now,id,now-SOCIAL_POST_DELAY);
    new Cache:r=mysql_query(gDB,q),postid;
    if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_affected_rows()==1)postid=cache_insert_id();
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(!postid)return PhoneNotice(playerid,"Fotograf gonderilemedi.");
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:socialack",CEF_INT(45),CEF_INT(postid));
    SocialMentionNotify(playerid,hex);SocialPulse(postid,1,playerid);return SocialList(playerid,0);
}
stock SocialWriteComment(playerid,postid,const hex[])
{
    new owner=SocialOwner(postid);
    if(!owner||!SocialText(hex))return PhoneNotice(playerid,"Gecersiz tweet veya yorum.");
    new q[2800],id=gCharId[playerid],now=gettime();
    mysql_format(gDB,q,sizeof q,"INSERT INTO phone_tweet_comments(tweet_id,author_id,body_hex,created_at) SELECT %d,%d,'%e',%d FROM DUAL WHERE NOT EXISTS(SELECT 1 FROM phone_tweet_comments WHERE author_id=%d AND created_at>%d)",postid,id,hex,now,id,now-SOCIAL_COMMENT_DELAY);
    if(!InvSQL(q,1))return PhoneNotice(playerid,"Yorum gonderilemedi. Biraz bekleyip tekrar deneyin.");
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:socialack",CEF_INT(47),CEF_INT(postid));
    SocialMentionNotify(playerid,hex);SocialPulse(postid,3,playerid);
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
stock SocialProfile(playerid,target)
{
    new id=gCharId[playerid],q[1300];if(!target)target=id;
    mysql_format(gDB,q,sizeof q,"SELECT p.character_id,c.character_name,CASE WHEN EXISTS(SELECT 1 FROM characters d WHERE d.id<c.id AND REPLACE(d.character_name,'_','')=REPLACE(c.character_name,'_','')) THEN CONCAT(REPLACE(c.character_name,'_',''),c.id) ELSE REPLACE(c.character_name,'_','') END AS handle,p.social_bio,0 AS avatar,p.profile_photo,p.social_verified,(SELECT COUNT(*) FROM phone_social_follows WHERE followed=p.character_id) AS followers,(SELECT COUNT(*) FROM phone_social_follows WHERE follower=p.character_id) AS following,EXISTS(SELECT 1 FROM phone_social_follows WHERE follower=%d AND followed=p.character_id) AS follows FROM phone_profiles p JOIN characters c ON c.id=p.character_id WHERE p.character_id=%d AND p.number IS NOT NULL",id,target);
    new Cache:r=mysql_query(gDB,q);
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)||cache_num_rows()!=1){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return PhoneNotice(playerid,"Profil bulunamadi.");}
    new name[25],handle[40],bio[SOCIAL_HEX_LIMIT+1],avatar,verified,followers,following,follows,photo[PHONE_PHOTO_LIMIT+1];
    cache_get_value_name(0,"character_name",name,sizeof name);cache_get_value_name(0,"handle",handle,sizeof handle);cache_get_value_name(0,"social_bio",bio,sizeof bio);
    cache_get_value_name_int(0,"avatar",avatar);cache_get_value_name_int(0,"social_verified",verified);cache_get_value_name_int(0,"followers",followers);cache_get_value_name_int(0,"following",following);cache_get_value_name_int(0,"follows",follows);cache_get_value_name(0,"profile_photo",photo,sizeof photo);if(!PhonePhotoValid(photo))photo[0]=EOS;cache_delete(r);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:socialprofile",CEF_INT(target),CEF_STR(name),CEF_STR(handle),CEF_STR(bio),CEF_INT(avatar),CEF_INT(verified),CEF_INT(followers),CEF_INT(following),CEF_INT(follows),CEF_INT(target==id),CEF_INT(AdminLevel(playerid)>=ADMIN_OWNER),CEF_STR(photo));
    return SocialList(playerid,0,0,target);
}
stock SocialPeople(playerid,mode,target)
{
    new q[1100],handle[40];
    if(target<=0)return PhoneNotice(playerid,"Profil bulunamadi.");
    mysql_format(gDB,q,sizeof q,"SELECT p.character_id,c.character_name,CASE WHEN EXISTS(SELECT 1 FROM characters d WHERE d.id<c.id AND REPLACE(d.character_name,'_','')=REPLACE(c.character_name,'_','')) THEN CONCAT(REPLACE(c.character_name,'_',''),c.id) ELSE REPLACE(c.character_name,'_','') END AS handle,p.social_verified FROM phone_social_follows f JOIN phone_profiles p ON p.character_id=%s JOIN characters c ON c.id=p.character_id WHERE %s=%d ORDER BY p.character_id LIMIT 30",mode==53?"f.follower":"f.followed",mode==53?"f.followed":"f.follower",target);
    new Cache:r=mysql_query(gDB,q);
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return PhoneNotice(playerid,"Kisiler okunamadi.");}
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:socialpeoplestart",CEF_INT(mode));
    for(new i;i<cache_num_rows();i++)
    {
        new cid,name[25],verified;cache_get_value_name_int(i,"character_id",cid);cache_get_value_name(i,"character_name",name,sizeof name);cache_get_value_name(i,"handle",handle,sizeof handle);cache_get_value_name_int(i,"social_verified",verified);
        CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:socialperson",CEF_INT(cid),CEF_STR(name),CEF_STR(handle),CEF_INT(verified));
    }
    cache_delete(r);CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:socialpeopleend",CEF_INT(mode));return 1;
}
stock SocialAction(playerid,action,a,b,const hex[])
{
    new q[2800],id=gCharId[playerid];
    if(action==49)return SocialProfile(playerid,a);
    if(action==50)return PhoneNotice(playerid,"Profil fotografini telefon ayarlarindan sec.");
    if(action==51)
    {
        if(a<=0||a==id||b<0||b>1)return PhoneNotice(playerid,"Gecersiz takip.");
        if(b)mysql_format(gDB,q,sizeof q,"INSERT IGNORE INTO phone_social_follows(follower,followed) SELECT %d,character_id FROM phone_profiles WHERE character_id=%d AND number IS NOT NULL",id,a);
        else mysql_format(gDB,q,sizeof q,"DELETE FROM phone_social_follows WHERE follower=%d AND followed=%d",id,a);
        if(!InvSQL(q))return PhoneNotice(playerid,"Takip kaydedilemedi.");return SocialProfile(playerid,a);
    }
    if(action==52)return PhoneNotice(playerid,"Profil arama kapali.");
    if(action==53||action==54)return SocialPeople(playerid,action,a);
    if(action==55)
    {
        if(AdminLevel(playerid)<ADMIN_OWNER||a<=0||b<0||b>1)return PhoneNotice(playerid,"Yetki gerekli.");
        mysql_format(gDB,q,sizeof q,"UPDATE phone_profiles SET social_verified=%d WHERE character_id=%d",b,a);
        if(!InvSQL(q))return PhoneNotice(playerid,"Rozet kaydedilemedi.");return SocialProfile(playerid,a);
    }
    if(action==43)return SocialList(playerid,0,a);
    if(action==44&&a>0)return SocialList(playerid,a,b);
    if(action==45)return SocialWritePost(playerid,a,hex);
    // b=desired state; hex holds detail flag, limited to exactly "1" or empty.
    if(action==46&&(!strlen(hex)||!strcmp(hex,"1")))return SocialLike(playerid,a,b,!strcmp(hex,"1"));
    if(action==47)return SocialWriteComment(playerid,a,hex);
    if(action==48)return SocialHide(playerid,a,b);
    return PhoneNotice(playerid,"Gecersiz sosyal islem.");
}
