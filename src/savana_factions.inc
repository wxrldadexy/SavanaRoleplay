#define FAC_POLICE (2)
new gFacId[MAX_PLAYERS],gFacRank[MAX_PLAYERS],gFacKind[MAX_PLAYERS],gFacName[MAX_PLAYERS][41];
new gFacInvite[MAX_PLAYERS],gFacInviteGen[MAX_PLAYERS],gFacInviteUntil[MAX_PLAYERS],gFacInviteFaction[MAX_PLAYERS];
new gFacRevision[MAX_PLAYERS],gFacLastAction[MAX_PLAYERS];
stock FacNotice(playerid,const message[])
{
    SendClientMessage(playerid,COLOR_INFO,"Savana | Birlik | %s",message);SavanaCefNotice(playerid,message);return 1;
}
stock FacInviteClear(playerid)
{
    gFacInvite[playerid]=0;gFacInviteGen[playerid]=0;gFacInviteFaction[playerid]=0;gFacInviteUntil[playerid]=0;return 1;
}
stock bool:FacInviteCurrent(playerid)
{
    new actor=gFacInvite[playerid]-1;
    return actor>=0&&actor<MAX_PLAYERS&&gFacInviteUntil[playerid]>gettime()&&gFacInviteGen[playerid]==gGeneration[actor]&&AdminTarget(actor)&&gFacRank[actor]>=(BetaFactionRankMax(gFacId[actor])==9?6:2)&&gFacId[actor]>0&&gFacInviteFaction[playerid]==gFacId[actor]&&!gFacId[playerid]&&!MedicalBlocked(actor)&&!LawRestricted(actor);
}
stock FacReset(playerid)
{
    gFacId[playerid]=0;gFacRank[playerid]=0;gFacKind[playerid]=0;gFacName[playerid][0]=EOS;
    FacInviteClear(playerid);gFacRevision[playerid]++;gFacLastAction[playerid]=0;
    return 1;
}
stock bool:FacNameValid(const name[],minlen=3,maxlen=40)
{
    new len=strlen(name);
    if(len<minlen||len>maxlen||name[0]==' '||name[len-1]==' ')return false;
    for(new i;i<len;i++)
    {
        new c=name[i];
        if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c==' '||c=='-'||c=='_'||c=='.'))return false;
    }
    return true;
}
stock bool:FacLoad(playerid)
{
    new old=gFacId[playerid],kind=gFacKind[playerid],rank=gFacRank[playerid],q[256];
    gFacId[playerid]=0;gFacRank[playerid]=0;gFacKind[playerid]=0;gFacName[playerid][0]=EOS;
    mysql_format(gDB,q,sizeof q,"SELECT f.id,f.name,f.kind,m.rank_no FROM faction_members m JOIN factions f ON f.id=m.faction_id WHERE m.character_id=%d AND f.enabled=1",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);LawDutyOff(playerid);BetaMedicOff(playerid);return false;}
    if(cache_num_rows()==1)
    {
        cache_get_value_name_int(0,"id",gFacId[playerid]);cache_get_value_name_int(0,"kind",gFacKind[playerid]);cache_get_value_name_int(0,"rank_no",gFacRank[playerid]);cache_get_value_name(0,"name",gFacName[playerid],41);
        if(!FacNameValid(gFacName[playerid])){gFacId[playerid]=0;gFacRank[playerid]=0;gFacKind[playerid]=0;gFacName[playerid][0]=EOS;}
    }
    cache_delete(r);
    if(old!=gFacId[playerid]||kind!=gFacKind[playerid]||rank!=gFacRank[playerid]){LawDutyOff(playerid);BetaMedicOff(playerid);}
    return true;
}
stock bool:FacAudit(actor,target,faction,const action[],rank=0)
{
    new q[256];mysql_format(gDB,q,sizeof q,"INSERT INTO faction_audit(faction_id,actor_id,target_id,action,rank_no) VALUES(%d,%d,%d,'%e',%d)",faction,gCharId[actor],gCharId[target],action,rank);
    return InvSQL(q,1);
}
stock bool:FacValid(playerid)
{
    return InvCanOpen(playerid)&&!JobActive(playerid)&&!CallMode(playerid)&&!AccessoryEditing(playerid)&&gBankPhase[playerid]==BANK_CLOSED&&gInvState[playerid]==INV_CLOSED;
}
stock FacSnapshot(playerid)
{
    if(!FacValid(playerid))return SavanaCefClose(playerid);
    new data[3000],entry[96],name[25],n;
    gFacRevision[playerid]++;
    format(data,sizeof data,"{\"id\":%d,\"name\":\"%s\",\"kind\":%d,\"rank\":%d,\"admin\":%d,\"duty\":%d,\"invite\":%d,\"medical\":%d,\"rev\":%d,\"members\":[",gFacId[playerid],gFacName[playerid],gFacKind[playerid],gFacRank[playerid],AdminLevel(playerid)==ADMIN_OWNER,BetaMedicalMember(playerid)?BetaMedicalDuty(playerid):LawOnDuty(playerid),FacInviteCurrent(playerid),BetaMedicalMember(playerid),gFacRevision[playerid]);
    if(gFacId[playerid])for(new i,limit=PlayerSlotLimit();i<limit&&n<16;i++)
    {
        if(gFacId[i]!=gFacId[playerid]||!AdminTarget(i))continue;
        CharDisplayName(gCharName[i],name,sizeof name);format(entry,sizeof entry,"%s{\"id\":%d,\"name\":\"%s\",\"rank\":%d}",n?",":"",i,name,gFacRank[i]);strcat(data,entry,sizeof data);n++;
    }
    strcat(data,"]",sizeof data);if(BetaMedicalMember(playerid)){new ems[500];EmsFacet(playerid,ems,sizeof ems);strcat(data,ems,sizeof data);}
    strcat(data,"}",sizeof data);CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:faction",CEF_STR(data));return 1;
}
stock FacOpenMode(playerid,bool:mdt)
{
    if(!AdminIdle(playerid)||!FacValid(playerid))return FacNotice(playerid,"Once mevcut islemi bitir.");
    if(mdt&&!BetaMedicalMember(playerid))return FacNotice(playerid,"EMS uyeligi gerekli.");
    return SavanaCefOpenMode(playerid,mdt?MDT_MODE:FAC_MODE);
}
stock FacOpen(playerid){return FacOpenMode(playerid,false);}
stock MdtSnapshot(playerid)
{
    if(gCefMode[playerid]!=MDT_MODE||!BetaMedicalMember(playerid)||!SavanaCefValid(playerid,gCefBrowser[playerid]))return SavanaCefClose(playerid);
    FacSnapshot(playerid);
    return DispatchMdtSnapshot(playerid);
}
stock FacRollback(playerid){InvSQL("ROLLBACK");return FacNotice(playerid,"Islem kaydedilemedi.");}
stock FacChanged(target)
{
    if(!FacLoad(target))FacNotice(target,"Birlik kaydi okunamadi; tekrar baglan.");
    if(gCefMode[target]==FAC_MODE&&gCefPage[target])FacSnapshot(target);
    else if(gCefMode[target]==MDT_MODE&&gCefPage[target])MdtSnapshot(target);
    return 1;
}
stock FacJoin(playerid)
{
    new actor=gFacInvite[playerid]-1;
    if(!FacInviteCurrent(playerid)){FacInviteClear(playerid);return FacNotice(playerid,"Gecerli yakin davet yok.");}
    if(!InvNearPlayer(playerid,actor)||!AdminIdle(playerid))return FacNotice(playerid,"Gecerli yakin davet yok.");
    new q[192],f=gFacId[actor];
    if(!InvSQL("START TRANSACTION"))return FacNotice(playerid,"DB mesgul.");
    mysql_format(gDB,q,sizeof q,"INSERT INTO faction_members(character_id,faction_id,rank_no) VALUES(%d,%d,1)",gCharId[playerid],f);
    if(!InvSQL(q,1)||!FacAudit(actor,playerid,f,"join",1)||!InvSQL("COMMIT"))return FacRollback(playerid);
    FacInviteClear(playerid);FacChanged(playerid);FacNotice(actor,"Davet kabul edildi.");return FacNotice(playerid,"Birlige katildin.");
}
stock FacChange(actor,target,faction,rank,bool:admin)
{
    if(!AdminTarget(target)||faction<1||rank<0||rank>BetaFactionRankMax(faction))return FacNotice(actor,"Gecersiz hedef veya rutbe.");
    new old=gFacId[target],oldRank=gFacRank[target],q[256];
    new requiredRank=BetaFactionRankMax(faction)==9?8:3;
    if(!admin&&(!gFacId[actor]||gFacRank[actor]<requiredRank||old!=gFacId[actor]||target==actor||oldRank>=gFacRank[actor]||rank>=gFacRank[actor]||faction!=old))return FacNotice(actor,"Birlik lideri yetkisi gerekli.");
    if(rank==0&&old!=faction)return FacNotice(actor,"Hedef bu birlikte degil.");
    if(rank>0&&old&&old!=faction)return FacNotice(actor,"Once mevcut birlikten ayrilmali.");
    if(rank==oldRank&&old==faction)return FacNotice(actor,"Degisiklik yok.");
    if(!InvSQL("START TRANSACTION"))return FacNotice(actor,"DB mesgul.");
    if(rank==0)mysql_format(gDB,q,sizeof q,"DELETE FROM faction_members WHERE character_id=%d AND faction_id=%d",gCharId[target],faction);
    else if(old)mysql_format(gDB,q,sizeof q,"UPDATE faction_members SET rank_no=%d WHERE character_id=%d AND faction_id=%d AND rank_no=%d",rank,gCharId[target],faction,oldRank);
    else mysql_format(gDB,q,sizeof q,"INSERT INTO faction_members(character_id,faction_id,rank_no) SELECT %d,id,%d FROM factions WHERE id=%d AND enabled=1",gCharId[target],rank,faction);
    if(!InvSQL(q,1)||!FacAudit(actor,target,faction,rank?"rank":"remove",rank)||!InvSQL("COMMIT"))return FacRollback(actor);
    FacChanged(target);FacNotice(target,"Birlik uyeligin guncellendi.");return FacNotice(actor,"Birlik islemi tamamlandi.");
}
stock FacCommand(playerid,const cmdtext[])
{
    new cursor,cmd[24],a[24],b[24],c[24],name[97],op;
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/birlik",true))return FacOpen(playerid);
    else if(!strcmp(cmd,"/mdt",true))return FacOpenMode(playerid,true);
    else if(!strcmp(cmd,"/birlikkabul",true))return FacJoin(playerid);
    else if(!strcmp(cmd,"/birlikred",true)){FacInviteClear(playerid);return FacNotice(playerid,"Davet reddedildi.");}
    else if(!strcmp(cmd,"/birlikdavet",true))op=1;
    else if(!strcmp(cmd,"/birlikrutbe",true))op=2;
    else if(!strcmp(cmd,"/birlikcikar",true))op=3;
    else if(!strcmp(cmd,"/birlikayril",true))op=4;
    else if(!strcmp(cmd,"/birlikolustur",true))op=5;
    else if(!strcmp(cmd,"/birlikata",true))op=6;
    else if(!strcmp(cmd,"/birlikuyeler",true))op=7;
    else if(!strcmp(cmd,"/birlikchat",true))op=8;
    else if(!strcmp(cmd,"/birlikliste",true))op=9;
    else return 0;
    if(!CharacterReady(playerid)||MedicalBlocked(playerid)||LawRestricted(playerid))return FacNotice(playerid,"Bu islem su an kullanilamaz.");
    if(op==8)
    {
        if(!gFacId[playerid])return FacNotice(playerid,"Birlik uyeligi gerekli.");
        while(cmdtext[cursor]==' ')cursor++;
        if(!cmdtext[cursor]||strlen(cmdtext[cursor])>100)return FacNotice(playerid,"/birlikchat mesaj (en fazla 100)");
        for(new i,limit=PlayerSlotLimit();i<limit;i++)if(gFacId[i]==gFacId[playerid]&&AdminTarget(i))SendClientMessage(i,0x80C7FFFF,"[Birlik] %s: %s",gCharName[playerid],cmdtext[cursor]);
        return 1;
    }
    new bool:admin=(op==3||op==5||op==6||op==9)&&AdminLevel(playerid)==ADMIN_OWNER;
    if(!AdminIdle(playerid))return FacNotice(playerid,"Once mevcut islemi bitir.");
    if((op==5||op==6||op==9)&&!admin)return FacNotice(playerid,"Yonetici yetkisi gerekli.");
    if(op==7||op==9)
    {
        if(op==7&&!gFacId[playerid])return FacNotice(playerid,"Birlik uyeligi gerekli.");
        new q[256];
        if(op==7)mysql_format(gDB,q,sizeof q,"SELECT c.character_name AS name,m.character_id AS id,m.rank_no AS rank_no FROM faction_members m JOIN characters c ON c.id=m.character_id WHERE m.faction_id=%d ORDER BY m.rank_no DESC,m.character_id LIMIT 30",gFacId[playerid]);
        else format(q,sizeof q,"SELECT id,name,kind AS rank_no FROM factions WHERE enabled=1 ORDER BY id LIMIT 30");
        new Cache:r=mysql_query(gDB,q);
        if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return FacNotice(playerid,"Liste okunamadi.");}
        for(new i;i<cache_num_rows();i++){new id,rank,row[41];cache_get_value_name_int(i,"id",id);cache_get_value_name_int(i,"rank_no",rank);cache_get_value_name(i,"name",row,41);SendClientMessage(playerid,COLOR_INFO,"#%d | %s | %d",id,row,rank);}
        cache_delete(r);return 1;
    }
    if(op==4)
    {
        if(!gFacId[playerid]||gFacRank[playerid]==BetaFactionRankMax(gFacId[playerid]))return FacNotice(playerid,"Lider ayrilmak icin yonetime basvurmali.");
        return FacChange(playerid,playerid,gFacId[playerid],0,true);
    }
    if(!AdminArg(cmdtext,cursor,a,sizeof a))return FacNotice(playerid,"Parametre gerekli.");
    if(op==5)
    {
        new kind=AdminNumber(a,2),q[256];while(cmdtext[cursor]==' ')cursor++;
        if(kind<1||strlen(cmdtext[cursor])>40)return FacNotice(playerid,"/birlikolustur 1/2 isim");
        strmid(name,cmdtext,cursor,strlen(cmdtext),sizeof name);
        if(!FacNameValid(name)||!InvSQL("START TRANSACTION"))return FacNotice(playerid,"Gecersiz isim veya DB mesgul.");
        mysql_format(gDB,q,sizeof q,"INSERT INTO factions(name,kind) VALUES('%e',%d)",name,kind);
        if(!InvSQL(q,1)||!AdminAudit(playerid,playerid,"birlikolustur",kind,0,name)||!InvSQL("COMMIT"))return FacRollback(playerid);
        return FacNotice(playerid,"Birlik olusturuldu. /birlikliste");
    }
    new target=AdminNumber(a,MAX_PLAYERS-1);
    if(!AdminTarget(target))return FacNotice(playerid,"Aktif oyuncu ID gerekli.");
    if(op==1)
    {
        if(gFacRank[playerid]<(BetaFactionRankMax(gFacId[playerid])==9?6:2)||!gFacId[playerid]||gFacId[target]||!InvNearPlayer(playerid,target)||LawRestricted(target))return FacNotice(playerid,"Yakin, birligi olmayan oyuncu ve yetki gerekli.");
        gFacInvite[target]=playerid+1;gFacInviteGen[target]=gGeneration[playerid];gFacInviteFaction[target]=gFacId[playerid];gFacInviteUntil[target]=gettime()+30;
        SendClientMessage(target,COLOR_INFO,"Savana | %s daveti: /birlikkabul veya /birlikred",gFacName[playerid]);return FacNotice(playerid,"Davet gonderildi.");
    }
    if(op==3)return FacChange(playerid,target,gFacId[target],0,admin);
    if(!AdminArg(cmdtext,cursor,b,sizeof b))return FacNotice(playerid,"Rutbe veya birlik ID gerekli.");
    if(op==2){new rank=AdminNumber(b,BetaFactionRankMax(gFacId[playerid])-1);if(rank<1)return FacNotice(playerid,"Gecersiz rutbe.");return FacChange(playerid,target,gFacId[playerid],rank,false);}
    if(!AdminArg(cmdtext,cursor,c,sizeof c)||!AdminEnd(cmdtext,cursor))return FacNotice(playerid,"/birlikata oyuncuID birlikID rutbe");
    new faction=AdminNumber(b,1000000),rank=AdminNumber(c,BetaFactionRankMax(faction));if(rank<1)return FacNotice(playerid,"Gecersiz rutbe.");
    return FacChange(playerid,target,faction,rank,true);
}
public SavanaCefFactionEvent(playerid,browserid,op,target,value,extra,revision,const name[])
{
    if(!SavanaCefValid(playerid,browserid)||(gCefMode[playerid]!=FAC_MODE&&gCefMode[playerid]!=MDT_MODE)||!gCefPage[playerid])return 1;
    new t=GetTickCount();
    if(gFacLastAction[playerid]&&t-gFacLastAction[playerid]<400)return SavanaCefNotice(playerid,"Biraz bekleyip tekrar deneyin.");
    gFacLastAction[playerid]=t;
    if(revision!=gFacRevision[playerid]||op==0)return gCefMode[playerid]==MDT_MODE?MdtSnapshot(playerid):FacSnapshot(playerid);
    if(target<0||target>1000000||value<0||value>1000000||extra<0||extra>1000000||strlen(name)>96)return SavanaCefNotice(playerid,"Gecersiz deger.");
    new cmd[144];
    switch(op)
    {
        case 1:format(cmd,sizeof cmd,"/birlikdavet %d",target);
        case 2:format(cmd,sizeof cmd,"/birlikkabul");
        case 3:format(cmd,sizeof cmd,"/birlikred");
        case 4:format(cmd,sizeof cmd,"/birlikrutbe %d %d",target,value);
        case 5:format(cmd,sizeof cmd,"/birlikcikar %d",target);
        case 6:format(cmd,sizeof cmd,"/birlikayril");
        case 7:format(cmd,sizeof cmd,"/birlikolustur %d %s",value,name);
        case 8:format(cmd,sizeof cmd,"/birlikata %d %d %d",target,value,extra);
        case 9:format(cmd,sizeof cmd,"/birlikliste");
        case 10:format(cmd,sizeof cmd,"/gorev");
        case 11:format(cmd,sizeof cmd,"/kelepce %d",target);
        case 12:format(cmd,sizeof cmd,"/kelepceac %d",target);
        case 13:format(cmd,sizeof cmd,"/sucekle %d %d %s",target,value,name);
        case 14:format(cmd,sizeof cmd,"/sicil %d",target);
        case 15:format(cmd,sizeof cmd,"/tutukla %d %d",target,value);
        case 16:format(cmd,sizeof cmd,"/birlikuyeler");
        case 17:format(cmd,sizeof cmd,"/hapissal %d",target);
        case 18:format(cmd,sizeof cmd,"/polisgoto");
        case 19:format(cmd,sizeof cmd,"/ustara %d",target);
        case 20:format(cmd,sizeof cmd,"/cezakes %d %d",target,value);
        case 21:format(cmd,sizeof cmd,"/silahaelkoy %d",target);
        case 22:format(cmd,sizeof cmd,"/saglikgorev");
        case 23:format(cmd,sizeof cmd,"/ambulans");
        case 24:format(cmd,sizeof cmd,"/112kabul %d",target);
        case 25:format(cmd,sizeof cmd,"/ilkyardim %d",target);
        case 26:format(cmd,sizeof cmd,"/112birak");
        case 27:format(cmd,sizeof cmd,"/birlikkasa");
        case 28:format(cmd,sizeof cmd,"/birlikyatir %d",value);
        case 29:format(cmd,sizeof cmd,"/birlikcek %d",value);
        case 30:format(cmd,sizeof cmd,"/birlikprofil %d %d %s",target,value,name);
        case 31:format(cmd,sizeof cmd,"/trafikceza %d %d",target,value);
        case 32:format(cmd,sizeof cmd,"/araccek %d",target);
        case 33:format(cmd,sizeof cmd,"/belediyebutce %d %d",target,value);
        case 34:format(cmd,sizeof cmd,"/emsarac %d",value);
        case 37:format(cmd,sizeof cmd,"/emsaraciade");
        case 38:format(cmd,sizeof cmd,"/sedye %d",target);
        case 39:format(cmd,sizeof cmd,"/hastasevk %d",target);
        case 40:format(cmd,sizeof cmd,"/hastacikar %d",target);
        case 41:format(cmd,sizeof cmd,"/tedavi %d %d",target,value);
        case 42:format(cmd,sizeof cmd,"/mudahale %d %d %d",target,value,extra);
        case 43:format(cmd,sizeof cmd,"/hastasorgula %d",target);
        case 44:format(cmd,sizeof cmd,"/emsuzmanlik %d %d",target,value);
        case 45:format(cmd,sizeof cmd,"/emsgorevata %d %d",target,value);
        case 46:format(cmd,sizeof cmd,"/emsuyari %d %s",target,name);
        case 47:format(cmd,sizeof cmd,"/emsmaas %d %d",target,value);
        case 48:format(cmd,sizeof cmd,"/emsmaasal");
        case 49:format(cmd,sizeof cmd,"/cagrilar");
        case 50:format(cmd,sizeof cmd,"/muayene %d",target);
        case 51:format(cmd,sizeof cmd,"/hastakayit %d %s",target,name);
        case 52:format(cmd,sizeof cmd,"/hastasorgula %d",target);
        default:return SavanaCefNotice(playerid,"Gecersiz islem.");
    }
    if(op==51&&gCefMode[playerid]==MDT_MODE)return EmsPatientRecordSave(playerid,target,name);
    if(op==52&&gCefMode[playerid]==MDT_MODE)return EmsPatientHistoryEmit(playerid,target);
    SavanaCefClose(playerid);
    if(op==49)return DispatchCommands(playerid,cmd);
    if(op==50)return BetaCommand(playerid,cmd);
    if(op>=34)return EmsCommand(playerid,cmd);
    if(op>=27)return CityCommand(playerid,cmd);
    if(op>=19)return BetaCommand(playerid,cmd);
    if(op>=10&&op!=16)return LawCommand(playerid,cmd);
    return FacCommand(playerid,cmd);
}
public SavanaCefFactionAdminOpen(playerid,browserid,version)
{
    if(version!=1||!SavanaCefValid(playerid,browserid)||gCefMode[playerid]!=6||!gCefPage[playerid]||AdminLevel(playerid)!=ADMIN_OWNER)return 1;
    SavanaCefClose(playerid);return FacOpen(playerid);
}


stock DocumentBadge(playerid)
{
    if(!CharacterReady(playerid)||!gFacId[playerid]||!gFacRank[playerid])return 0;
    if(gFacKind[playerid]==FAC_POLICE)return 10;
    if(gFacKind[playerid]==1&&BetaMedicalMember(playerid))return 11;
    return 0;
}
