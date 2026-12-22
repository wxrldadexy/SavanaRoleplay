// Moderated physical news submission and admin review.
#define NEWS_MAX (48)
#define NEWS_FEE (50)
new gNewsCount,gNewsId[NEWS_MAX],gNewsPickup[NEWS_MAX],Text3D:gNewsLabel[NEWS_MAX],Float:gNewsPos[NEWS_MAX][3];
new gNewsOpen[MAX_PLAYERS];
new const gNewsCategories[][]={"Isletme","Is Ilani","Etkinlik","Hizmet","Kisisel"};
stock NewsLoad()
{
    for(new i;i<gNewsCount;i++){DestroyPickup(gNewsPickup[i]);Delete3DTextLabel(gNewsLabel[i]);}
    gNewsCount=0;
    new Cache:r=mysql_query(gDB,"SELECT * FROM news_points WHERE enabled=1 ORDER BY id LIMIT 48");
    if(r==MYSQL_INVALID_CACHE)return 0;
    for(new i;i<cache_num_rows();i++)
    {
        cache_get_value_name_int(i,"id",gNewsId[i]);cache_get_value_name_float(i,"x",gNewsPos[i][0]);cache_get_value_name_float(i,"y",gNewsPos[i][1]);cache_get_value_name_float(i,"z",gNewsPos[i][2]);
        gNewsPickup[i]=CreatePickup(1210,1,gNewsPos[i][0],gNewsPos[i][1],gNewsPos[i][2],0);
        new label[128];format(label,sizeof label,"{84C880}[SNVNEWS] #%d\n{FFFFFF}Reklam vermek icin Y",gNewsId[i]);gNewsLabel[i]=Create3DTextLabel(label,0xFFFFFFFF,gNewsPos[i][0],gNewsPos[i][1],gNewsPos[i][2]+0.7,12.0,0);gNewsCount++;
    }
    cache_delete(r);return 1;
}
stock NewsNear(playerid)
{
    if(GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerVirtualWorld(playerid)||GetPlayerInterior(playerid))return -1;
    for(new i;i<gNewsCount;i++)if(IsPlayerInRangeOfPoint(playerid,2.5,gNewsPos[i][0],gNewsPos[i][1],gNewsPos[i][2]))return i;
    return -1;
}
stock bool:NewsValid(playerid)
{
    new i=NewsNear(playerid);
    return i>=0&&gNewsOpen[playerid]==gNewsId[i]&&InvCanOpen(playerid)&&!JobActive(playerid)&&!CallMode(playerid);
}
stock NewsInteract(playerid)
{
    new i=NewsNear(playerid);if(i<0)return 0;
    if(!AdminIdle(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT)return 1;
    gNewsOpen[playerid]=gNewsId[i];return SavanaCefOpenMode(playerid,NEWS_MODE);
}
stock bool:NewsDecode(const hex[],out[],size)
{
    if(!PhoneHex(hex,(size-1)*2))return false;
    new n;
    for(new i;i<strlen(hex);i+=2)
    {
        new a=hex[i],b=hex[i+1];a=(a>='a')?a-'a'+10:a-'0';b=(b>='a')?b-'a'+10:b-'0';new c=a*16+b;
        if(c<32||c==127||c=='{'||c=='}')return false;out[n++]=c;
    }
    out[n]=EOS;return n>=3;
}
stock NewsSnapshot(playerid,bool:admin=false)
{
    new q[512];
    if(admin)format(q,sizeof q,"SELECT n.*,c.character_name FROM news_requests n JOIN characters c ON c.id=n.character_id WHERE status=0 ORDER BY n.id LIMIT 25");
    else mysql_format(gDB,q,sizeof q,"SELECT n.*,c.character_name FROM news_requests n JOIN characters c ON c.id=n.character_id WHERE n.character_id=%d ORDER BY n.id DESC LIMIT 10",gCharId[playerid]);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:newsstart",CEF_INT(_:admin),CEF_INT(NEWS_FEE));
    new Cache:r=mysql_query(gDB,q);
    if(r!=MYSQL_INVALID_CACHE)
    {
        for(new i;i<cache_num_rows();i++)
        {
            new id,category,status,fee,body[221],reason[221],name[32],display[32];
            cache_get_value_name_int(i,"id",id);cache_get_value_name_int(i,"category",category);cache_get_value_name_int(i,"status",status);cache_get_value_name_int(i,"fee",fee);cache_get_value_name(i,"body_hex",body);cache_get_value_name(i,"reason_hex",reason);cache_get_value_name(i,"character_name",name);CharDisplayName(name,display,sizeof display);
            CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:newsrow",CEF_INT(id),CEF_INT(category),CEF_INT(status),CEF_INT(fee),CEF_STR(display),CEF_STR(body),CEF_STR(reason));
        }
        cache_delete(r);
    }
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:newsend",CEF_INT(_:admin));return 1;
}
stock NewsSubmit(playerid,category,const hex[])
{
    new decoded[111],q[512];
    if(category<0||category>=sizeof gNewsCategories||!NewsDecode(hex,decoded,sizeof decoded)||gMuteUntil[playerid]>gettime()||gMuteUntil[playerid]<0)return SavanaCefNotice(playerid,"Gecerli reklam metni gerekli (3-110 bayt).");
    mysql_format(gDB,q,sizeof q,"SELECT id FROM news_requests WHERE character_id=%d AND (status=0 OR created_at>UNIX_TIMESTAMP()-120) LIMIT 1",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);new bool:ok=r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&!cache_num_rows();if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(!ok)return SavanaCefNotice(playerid,"Bekleyen ilanin var veya 120 saniye dolmadi.");
    mysql_format(gDB,q,sizeof q,"INSERT INTO news_requests(character_id,category,body_hex,fee,created_at) VALUES(%d,%d,'%e',%d,UNIX_TIMESTAMP())",gCharId[playerid],category,hex,NEWS_FEE);
    if(!InvSQL(q,1))return SavanaCefNotice(playerid,"Reklam kaydedilemedi.");
    NewsSnapshot(playerid);return SavanaCefNotice(playerid,"Reklam onaya gonderildi. Henuz ucret kesilmedi.");
}
stock NewsReview(playerid,op,id,const hex[])
{
    if(!AdminLevel(playerid)||(op!=2&&op!=3)||id<=0)return 1;
    new q[768],body[221],decoded[111],reason[111],owner,category,fee;
    if(op==3&&!NewsDecode(hex,reason,sizeof reason))return SavanaCefNotice(playerid,"Reddetme gerekcesi gerekli.");
    if(!InvSQL("START TRANSACTION"))return SavanaCefNotice(playerid,"Veritabani mesgul.");
    mysql_format(gDB,q,sizeof q,"SELECT character_id,category,body_hex,fee FROM news_requests WHERE id=%d AND status=0 FOR UPDATE",id);
    new Cache:r=mysql_query(gDB,q);new bool:ok=r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1;
    if(ok){cache_get_value_name_int(0,"character_id",owner);cache_get_value_name_int(0,"category",category);cache_get_value_name_int(0,"fee",fee);cache_get_value_name(0,"body_hex",body);}
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(!ok||category<0||category>=sizeof gNewsCategories||!NewsDecode(body,decoded,sizeof decoded)||fee<0||fee>1000000){InvSQL("ROLLBACK");return SavanaCefNotice(playerid,"Ilan artik beklemiyor.");}
    if(op==2)
    {
        for(new i,limit=PlayerSlotLimit();i<limit;i++)if(CharacterReady(i)&&gCharId[i]==owner&&gBankPhase[i]!=BANK_CLOSED){InvSQL("ROLLBACK");return SavanaCefNotice(playerid,"Oyuncu banka islemi yapiyor. Tekrar deneyin.");}
        mysql_format(gDB,q,sizeof q,"UPDATE character_wallets SET bank=bank-%d WHERE character_id=%d AND bank>=%d",fee,owner,fee);
        if(!InvSQL(q,1)){InvSQL("ROLLBACK");return SavanaCefNotice(playerid,"Oyuncunun banka bakiyesi yetersiz.");}
        mysql_format(gDB,q,sizeof q,"UPDATE city_budget SET balance=balance+%d,collected=collected+%d,last_source='news_ad',last_actor=%d,last_ref=%d WHERE id=1",fee,fee,owner,id);
        if(!InvSQL(q,1)){InvSQL("ROLLBACK");return SavanaCefNotice(playerid,"Devlet kasasi guncellenemedi.");}
    }
    mysql_format(gDB,q,sizeof q,"UPDATE news_requests SET status=%d,reason_hex='%e',reviewed_at=UNIX_TIMESTAMP(),reviewer=%d WHERE id=%d AND status=0",op==2?1:2,op==3?hex:"",gAccountId[playerid],id);
    if(!InvSQL(q,1)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return SavanaCefNotice(playerid,"Onay kaydedilemedi.");}
    if(op==2)
    {
        RPChatTurkish(decoded);
        SendClientMessageToAll(0x84C880FF,"[SNVNEWS] [%s] %s",gNewsCategories[category],decoded);
    }
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(IsPlayerConnected(i)&&CharacterReady(i)&&gCharId[i]==owner)
    {
        if(op==2){new cash,bank;if(MarketWallet(i,cash,bank))MarketWalletHUD(i,cash,bank);}
        SendClientMessage(i,COLOR_INFO,op==2?"Savana | SNVNEWS reklamin onaylandi.":"Savana | SNVNEWS reklamin reddedildi. Reklam noktasindan gerekceyi okuyabilirsin.");
    }
    NewsSnapshot(playerid,true);return SavanaCefNotice(playerid,op==2?"Reklam yayinlandi.":"Reklam reddedildi.");
}
public SavanaCefNewsEvent(playerid,browserid,op,id,const hex[])
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid])return 1;
    if(gCefMode[playerid]==6&&AdminLevel(playerid)){if(op==0)return NewsSnapshot(playerid,true);return NewsReview(playerid,op,id,hex);}
    if(gCefMode[playerid]==NEWS_MODE&&NewsValid(playerid)&&op==1)return NewsSubmit(playerid,id,hex);
    return 1;
}
stock NewsCommand(playerid,const cmdtext[])
{
    new cursor,cmd[32],arg[24],op;
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/reklamekle",true)||!strcmp(cmd,"/reklamolustur",true))op=1;
    else if(!strcmp(cmd,"/reklamsil",true))op=2;
    else if(!strcmp(cmd,"/reklamduzenle",true))op=3;
    else if(!strcmp(cmd,"/snvhaber",true))return NewsInteract(playerid)?1:AdminNotice(playerid,"SNVNEWS reklam noktasina git.");
    else return 0;
    if(!AdminLevel(playerid)||!AdminIdle(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerVirtualWorld(playerid)||GetPlayerInterior(playerid))return AdminNotice(playerid,"Admin ve dis ortam gerekli.");
    new id,q[320],Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
    if(op==1){if(gNewsCount>=NEWS_MAX||!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"Kapasite veya komut hatali.");mysql_format(gDB,q,sizeof q,"INSERT INTO news_points(x,y,z) VALUES(%f,%f,%f)",x,y,z);}
    else
    {
        if(!AdminArg(cmdtext,cursor,arg,sizeof arg)||!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"Kullanim: /reklamsil ID veya /reklamduzenle ID");
        id=AdminNumber(arg,1000000);if(id<1)return AdminNotice(playerid,"Gecersiz ID.");
        if(op==2)mysql_format(gDB,q,sizeof q,"UPDATE news_points SET enabled=0 WHERE id=%d AND enabled=1",id);
        else mysql_format(gDB,q,sizeof q,"UPDATE news_points SET x=%f,y=%f,z=%f WHERE id=%d AND enabled=1",x,y,z,id);
    }
    if(!InvSQL(q,1))return AdminNotice(playerid,"Reklam noktasi kaydedilemedi.");
    NewsLoad();return AdminNotice(playerid,"Reklam noktasi kaydedildi. ID icin marker konumunu kontrol et.");
}
