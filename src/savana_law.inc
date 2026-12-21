// Persistent character-level criminal record and isolated temporary custody.
new Float:gLawMarker[3]={1554.95,-1674.99,16.20};
#define LAW_X (gLawMarker[0])
#define LAW_Y (gLawMarker[1])
#define LAW_Z (gLawMarker[2])
new gLawPickup,Text3D:gLawLabel;
new gLawChar[MAX_PLAYERS],gLawWanted[MAX_PLAYERS],gLawJailUntil[MAX_PLAYERS],gLawReleaseRetry[MAX_PLAYERS];
new bool:gLawDuty[MAX_PLAYERS],gLawCuffedBy[MAX_PLAYERS],gLawCuffGen[MAX_PLAYERS];
stock LawNotice(playerid,const message[]){SendClientMessage(playerid,COLOR_INFO,"Savana | Polis | %s",message);return 1;}
stock bool:LawPosition(world,interior,Float:x,Float:y,Float:z)
{return world==JAIL_WORLD&&interior==6&&floatabs(x-246.78)<12.0&&floatabs(y-63.90)<12.0&&floatabs(z-1003.64)<3.0;}
stock bool:LawRestricted(playerid){return gLawCuffedBy[playerid]!=0||gLawJailUntil[playerid]!=0;}
stock bool:LawOnDuty(playerid){return AdminTarget(playerid)&&gFacKind[playerid]==FAC_POLICE&&gFacRank[playerid]>0&&gLawDuty[playerid]&&!LawRestricted(playerid)&&!MedicalBlocked(playerid);}
stock LawUncuff(playerid)
{
    if(gLawCuffedBy[playerid]&&IsPlayerConnected(playerid)&&GetPlayerSpecialAction(playerid)==SPECIAL_ACTION_CUFFED)SetPlayerSpecialAction(playerid,SPECIAL_ACTION_NONE);
    gLawCuffedBy[playerid]=0;gLawCuffGen[playerid]=0;return 1;
}
stock LawDutyOff(playerid)
{
    if(gLawDuty[playerid])for(new i,limit=PlayerSlotLimit();i<limit;i++)if(gLawCuffedBy[i]==playerid+1)LawUncuff(i);
    gLawDuty[playerid]=false;return 1;
}
stock LawReset(playerid)
{
    LawDutyOff(playerid);LawUncuff(playerid);gLawChar[playerid]=0;gLawWanted[playerid]=0;gLawJailUntil[playerid]=0;gLawReleaseRetry[playerid]=0;return 1;
}
stock bool:LawStation(playerid){return GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0&&IsPlayerInRangeOfPoint(playerid,15.0,LAW_X,LAW_Y,LAW_Z);}
// Inventory proximity rejects restricted targets; police proximity must not.
stock bool:LawNear(playerid,target)
{
    if(!AdminTarget(target)||target==playerid||GetPlayerState(target)!=PLAYER_STATE_ONFOOT)return false;
    if(GetPlayerVirtualWorld(playerid)!=GetPlayerVirtualWorld(target)||GetPlayerInterior(playerid)!=GetPlayerInterior(target))return false;
    new Float:x,Float:y,Float:z;GetPlayerPos(target,x,y,z);
    return IsPlayerInRangeOfPoint(playerid,3.0,x,y,z);
}
stock LawMoveJail(playerid)
{
    if(MedicalBlocked(playerid))return 1;
    if(IsPlayerInAnyVehicle(playerid))RemovePlayerFromVehicle(playerid);
    SetPlayerVirtualWorld(playerid,JAIL_WORLD);SetPlayerInterior(playerid,6);SetPlayerPos(playerid,246.78,63.90,1003.64);
    SetPlayerFacingAngle(playerid,0.0);SetCameraBehindPlayer(playerid);return 1;
}
stock LawMoveFree(playerid)
{
    SetPlayerVirtualWorld(playerid,0);SetPlayerInterior(playerid,0);SetPlayerPos(playerid,LAW_X,LAW_Y,LAW_Z);SetPlayerFacingAngle(playerid,0.0);SetCameraBehindPlayer(playerid);
    PositionRemember(playerid,LAW_X,LAW_Y,LAW_Z,0.0,0,0);PositionSave(playerid);return 1;
}
stock bool:LawLoad(playerid)
{
    if(gLawChar[playerid]==gCharId[playerid])return true;
    new q[192];mysql_format(gDB,q,sizeof q,"SELECT wanted,jail_until FROM character_law WHERE character_id=%d",gCharId[playerid]);
    new Cache:r=mysql_query(gDB,q);
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return false;}
    if(cache_num_rows()==1){cache_get_value_name_int(0,"wanted",gLawWanted[playerid]);cache_get_value_name_int(0,"jail_until",gLawJailUntil[playerid]);}
    cache_delete(r);gLawChar[playerid]=gCharId[playerid];SetPlayerWantedLevel(playerid,gLawWanted[playerid]);if(gLawJailUntil[playerid])LawMoveJail(playerid);return true;
}
stock bool:LawResumeTaxes(character)
{
    new q[256];mysql_format(gDB,q,sizeof q,"UPDATE houses SET tax_next_at=UNIX_TIMESTAMP()+86400 WHERE owner_id=%d",character);if(!InvSQL(q))return false;
    mysql_format(gDB,q,sizeof q,"UPDATE character_vehicles SET tax_next_at=UNIX_TIMESTAMP()+86400 WHERE owner_character_id=%d AND tax_seized=0",character);return InvSQL(q);
}
stock bool:LawWrite(actor,target,wanted,until,action,points,seconds,const reason[])
{
    new q[512];if(!InvSQL("START TRANSACTION"))return false;
    mysql_format(gDB,q,sizeof q,"INSERT INTO character_law(character_id,wanted,jail_until) VALUES(%d,%d,%d) ON DUPLICATE KEY UPDATE wanted=VALUES(wanted),jail_until=VALUES(jail_until)",gCharId[target],wanted,until);
    if(!InvSQL(q)){InvSQL("ROLLBACK");return false;}
    mysql_format(gDB,q,sizeof q,"INSERT INTO law_records(character_id,officer_id,action,points,jail_seconds,reason) VALUES(%d,%d,%d,%d,%d,'%e')",gCharId[target],gCharId[actor],action,points,seconds,reason);
    if(!InvSQL(q,1)||(gLawJailUntil[target]&&!until&&!LawResumeTaxes(gCharId[target]))||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return false;}
    gLawWanted[target]=wanted;gLawJailUntil[target]=until;gLawReleaseRetry[target]=0;SetPlayerWantedLevel(target,wanted);return true;
}
stock LawTick(playerid,now)
{
    if(gLawChar[playerid]!=gCharId[playerid])return 1;
    if(gLawJailUntil[playerid]&&!MedicalBlocked(playerid))
    {
        if(gLawJailUntil[playerid]<=now)
        {
            if(now<gLawReleaseRetry[playerid])return 1;
            gLawReleaseRetry[playerid]=now+5;
            new q[192];mysql_format(gDB,q,sizeof q,"UPDATE character_law SET jail_until=0 WHERE character_id=%d AND jail_until=%d",gCharId[playerid],gLawJailUntil[playerid]);
            if(InvSQL("START TRANSACTION")&&InvSQL(q,1)&&LawResumeTaxes(gCharId[playerid])&&InvSQL("COMMIT")){gLawJailUntil[playerid]=0;gLawReleaseRetry[playerid]=0;LawMoveFree(playerid);LawNotice(playerid,"Cezan sona erdi.");}else InvSQL("ROLLBACK");
        }
        else
        {
            new Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
            if(!LawPosition(GetPlayerVirtualWorld(playerid),GetPlayerInterior(playerid),x,y,z))LawMoveJail(playerid);
        }
    }
    if(gLawCuffedBy[playerid])
    {
        new officer=gLawCuffedBy[playerid]-1;
        if(!LawOnDuty(officer)||gGeneration[officer]!=gLawCuffGen[playerid]||GetPlayerVirtualWorld(officer)!=GetPlayerVirtualWorld(playerid)||GetPlayerInterior(officer)!=GetPlayerInterior(playerid)){LawUncuff(playerid);return 1;}
        new Float:x,Float:y,Float:z;GetPlayerPos(officer,x,y,z);
        if(!IsPlayerInRangeOfPoint(playerid,35.0,x,y,z)){LawUncuff(playerid);return 1;}
        if(GetPlayerState(playerid)==PLAYER_STATE_ONFOOT&&GetPlayerSpecialAction(playerid)!=SPECIAL_ACTION_CUFFED)SetPlayerSpecialAction(playerid,SPECIAL_ACTION_CUFFED);
    }
    return 1;
}
stock LawState(playerid,PLAYER_STATE:playerState)
{
    if(LawRestricted(playerid)&&playerState==PLAYER_STATE_DRIVER)RemovePlayerFromVehicle(playerid);
    if(gLawCuffedBy[playerid]&&playerState==PLAYER_STATE_ONFOOT)SetPlayerSpecialAction(playerid,SPECIAL_ACTION_CUFFED);
    return 1;
}
stock LawStart()
{
    gLawPickup=CreatePickup(1239,1,LAW_X,LAW_Y,LAW_Z,0);
    gLawLabel=Create3DTextLabel("Savana | LSPD\n/gorev",COLOR_INFO,LAW_X,LAW_Y,LAW_Z+0.5,10.0,0);
    return 1;
}
stock LawCommand(playerid,const cmdtext[])
{
    new cursor,cmd[24],a[24],b[24],reason[97],op;
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/gorev",true))op=1;
    else if(!strcmp(cmd,"/kelepce",true))op=2;
    else if(!strcmp(cmd,"/kelepceac",true))op=3;
    else if(!strcmp(cmd,"/sucekle",true))op=4;
    else if(!strcmp(cmd,"/sicil",true))op=5;
    else if(!strcmp(cmd,"/tutukla",true))op=6;
    else if(!strcmp(cmd,"/hapissal",true))op=7;
    else if(!strcmp(cmd,"/polisgoto",true))op=8;
    else if(!strcmp(cmd,"/cezam",true))op=9;
    else return 0;
    if(!AdminTarget(playerid))return 1;
    if(op==9){SendClientMessage(playerid,COLOR_INFO,"Savana | Kalan ceza: %d saniye.",gLawJailUntil[playerid]>gettime()?gLawJailUntil[playerid]-gettime():0);return 1;}
    if(!AdminIdle(playerid)||LawRestricted(playerid))return LawNotice(playerid,"Once mevcut islemi bitir.");
    if(op==8){if(AdminLevel(playerid)!=ADMIN_OWNER)return LawNotice(playerid,"Yetersiz yetki.");return AdminMove(playerid,playerid,LAW_X,LAW_Y,LAW_Z,0.0,"policegoto");}
    if(op==1)
    {
        if(gLawDuty[playerid]){LawDutyOff(playerid);return LawNotice(playerid,"Gorev sona erdi.");}
        if(gFacKind[playerid]!=FAC_POLICE||!gFacRank[playerid]||!LawStation(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT)return LawNotice(playerid,"LSPD uyesi olarak karakola git.");
        gLawDuty[playerid]=true;return LawNotice(playerid,"Gorev basladi.");
    }
    new bool:admin=(op==5||op==7)&&AdminLevel(playerid)==ADMIN_OWNER;
    if(!LawOnDuty(playerid)&&!((op==5||op==7)&&admin))return LawNotice(playerid,"Gorevde polis yetkisi gerekli.");
    if(op==7&&!admin)return LawNotice(playerid,"Yonetim yetkisi gerekli.");
    if(!AdminArg(cmdtext,cursor,a,sizeof a))return LawNotice(playerid,"Hedef oyuncu ID gerekli.");
    new target=AdminNumber(a,MAX_PLAYERS-1);
    if(!AdminTarget(target)||target==playerid||gLawChar[target]!=gCharId[target])return LawNotice(playerid,"Gecersiz hedef.");
    if(op!=7&&!(op==5&&admin)&&!LawNear(playerid,target))return LawNotice(playerid,"Hedef yakinda olmali.");
    if(op==2)
    {
        if(MedicalBlocked(target)||LawRestricted(target)||GetPlayerState(target)!=PLAYER_STATE_ONFOOT)return LawNotice(playerid,"Hedef uygun degil.");
        MedicalClose(target);gLawCuffedBy[target]=playerid+1;gLawCuffGen[target]=gGeneration[playerid];SetPlayerSpecialAction(target,SPECIAL_ACTION_CUFFED);
        LawNotice(target,"Kelepcelendin.");return LawNotice(playerid,"Kelepce takildi.");
    }
    if(op==3){if(gLawCuffedBy[target]!=playerid+1)return LawNotice(playerid,"Bu oyuncuyu sen kelepcelemedin.");LawUncuff(target);return LawNotice(playerid,"Kelepce acildi.");}
    if(op==5)
    {
        new q[256],line[97],action,points,seconds;
        mysql_format(gDB,q,sizeof q,"SELECT action,points,jail_seconds,reason FROM law_records WHERE character_id=%d ORDER BY id DESC LIMIT 10",gCharId[target]);
        new Cache:r=mysql_query(gDB,q);
        if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return LawNotice(playerid,"Sicil okunamadi.");}
        SendClientMessage(playerid,COLOR_INFO,"Savana | Aranma: %d/6. Son kayitlar:",gLawWanted[target]);
        for(new i;i<cache_num_rows();i++){cache_get_value_name_int(i,"action",action);cache_get_value_name_int(i,"points",points);cache_get_value_name_int(i,"jail_seconds",seconds);cache_get_value_name(i,"reason",line,sizeof line);SendClientMessage(playerid,COLOR_INFO,"Sicil | %d | puan %d | %d sn | %s",action,points,seconds,line);}
        cache_delete(r);return 1;
    }
    if(op==7)
    {
        if(!gLawJailUntil[target]||MedicalBlocked(target))return LawNotice(playerid,"Hedef hapiste ve saglikli olmali.");
        if(!LawWrite(playerid,target,0,0,3,0,0,"Yonetim tahliye"))return LawNotice(playerid,"Kayit hatasi.");
        LawMoveFree(target);LawNotice(target,"Yonetim tarafindan tahliye edildin.");return LawNotice(playerid,"Tahliye tamamlandi.");
    }
    if(!AdminArg(cmdtext,cursor,b,sizeof b))return LawNotice(playerid,"Puan veya dakika gerekli.");
    if(gLawJailUntil[target]||MedicalBlocked(target))return LawNotice(playerid,"Hedef uygun degil.");
    new value=AdminNumber(b,op==4?6:30);
    if(value<1)return LawNotice(playerid,"Gecersiz deger.");
    if(op==4)
    {
        while(cmdtext[cursor]==' ')cursor++;
        if(strlen(cmdtext[cursor])>=sizeof reason)return LawNotice(playerid,"Neden en fazla 96 karakter.");
        strmid(reason,cmdtext,cursor,strlen(cmdtext),sizeof reason);
        if(!FacNameValid(reason,3,96)||gLawWanted[target]+value>6)return LawNotice(playerid,"Neden veya toplam aranma puani gecersiz.");
        if(!LawWrite(playerid,target,gLawWanted[target]+value,0,1,value,0,reason))return LawNotice(playerid,"Kayit hatasi.");
        LawNotice(target,"Aranma kaydin guncellendi.");return LawNotice(playerid,"Suc kaydedildi.");
    }
    if(!AdminEnd(cmdtext,cursor)||!LawStation(playerid)||!LawStation(target)||gLawCuffedBy[target]!=playerid+1||!gLawWanted[target]||value>gLawWanted[target]*5)return LawNotice(playerid,"Karakolda kelepceli hedef; en fazla puan x 5 dakika.");
    if(!LawWrite(playerid,target,0,gettime()+value*60,2,gLawWanted[target],value*60,"Tutuklama"))return LawNotice(playerid,"Kayit hatasi.");
    MedicalClose(target);LawMoveJail(target);LawNotice(target,"Tutuklandin. /cezam");return LawNotice(playerid,"Tutuklama kaydedildi.");
}

