// Account-level authority: every recognized command rechecks the authenticated account.
// Local operator grants/revokes using Admin_Yonet.cmd; no game native or CEF can grant roles.
#define ADMIN_MOD (1)
#define ADMIN_OWNER (2)

stock AdminNotice(playerid,const message[])
{
    SendClientMessage(playerid,COLOR_INFO,"Savana | Admin | %s",message);
    return 1;
}
stock AdminLevel(playerid)
{
    if (playerid<0 || playerid>=MAX_PLAYERS || !IsPlayerConnected(playerid) || IsPlayerNPC(playerid) || !SessionReady(playerid) || !DatabaseReady() || gAccountId[playerid]<=0) return 0;
    new query[192],level;
    mysql_format(gDB,query,sizeof query,"SELECT aa.admin_level FROM account_admins aa JOIN accounts a ON a.id=aa.account_id WHERE aa.account_id=%d AND a.whitelist_status=1",gAccountId[playerid]);
    new Cache:result=mysql_query(gDB,query);
    if (result!=MYSQL_INVALID_CACHE && mysql_errno(gDB)==0 && cache_num_rows()==1) cache_get_value_name_int(0,"admin_level",level);
    if (result!=MYSQL_INVALID_CACHE) cache_delete(result);
    return level==ADMIN_MOD || level==ADMIN_OWNER ? level : 0;
}
stock bool:AdminTarget(target)
{
    if (target<0 || target>=MAX_PLAYERS || !IsPlayerConnected(target) || IsPlayerNPC(target) || !CharacterReady(target)) return false;
    return gCharId[target]>0;
}
stock bool:AdminIdle(target)
{
    if (!AdminTarget(target) || MedicalBlocked(target) || LawRestricted(target) || ExamActive(target) || JobActive(target)) return false;
    if (AccessoryEditing(target) || gCefOpen[target] || gMarketBiz[target] || gVehicleMode[target] || gVehTest[target] || gInvState[target]!=INV_CLOSED || gBankPhase[target]!=BANK_CLOSED || gItemAnimTimer[target]) return false;
    new PLAYER_STATE:playerState=GetPlayerState(target);
    return playerState==PLAYER_STATE_ONFOOT || playerState==PLAYER_STATE_DRIVER || playerState==PLAYER_STATE_PASSENGER;
}
stock bool:AdminAudit(playerid,target,const action[],amount=0,item=0,const detail[]="")
{
    new query[512];
    mysql_format(gDB,query,sizeof query,"INSERT INTO admin_actions(actor_account_id,target_character_id,action,amount,item_id,detail) VALUES(%d,%d,'%e',%d,%d,'%e')",gAccountId[playerid],gCharId[target],action,amount,item,detail);
    if (!InvSQL(query,1)) return false;
    return true;
}
// Parse one token, rejecting overflow rather than truncating user input.
stock bool:AdminArg(const input[],&cursor,output[],size)
{
    while (input[cursor]==' ') cursor++;
    if (!input[cursor]) {output[0]=EOS;return false;}
    new length;
    while (input[cursor] && input[cursor]!=' ')
    {
        if (length>=size-1) {output[0]=EOS;return false;}
        output[length++]=input[cursor++];
    }
    output[length]=EOS;
    return true;
}
stock bool:AdminEnd(const input[],cursor)
{
    while (input[cursor]==' ') cursor++;
    return input[cursor]==EOS;
}
stock AdminNumber(const input[],maximum)
{
    if (!input[0] || strlen(input)>7) return -1;
    new value;
    for (new i; input[i]; i++)
    {
        if (input[i]<'0' || input[i]>'9') return -1;
        value=value*10+input[i]-'0';
        if (value>maximum) return -1;
    }
    return value;
}
stock bool:AdminFloat(const input[],&Float:value)
{
    new length=strlen(input),digits,points;
    if (!length || length>15) return false;
    for (new i; i<length; i++)
    {
        if (input[i]=='-' && i==0) continue;
        if (input[i]=='.') {if (++points>1) return false;continue;}
        if (input[i]<'0' || input[i]>'9') return false;
        digits++;
    }
    if (!digits) return false;
    value=floatstr(input);
    return true;
}
stock AdminItem(const item[])
{
    if (!strcmp(item,"su",true) || !strcmp(item,"1")) return 0;
    if (!strcmp(item,"hamburger",true) || !strcmp(item,"2")) return 1;
    if (!strcmp(item,"bandaj",true) || !strcmp(item,"3")) return 2;
    return -1;
}
stock AdminRollback(playerid,const message[])
{
    InvSQL("ROLLBACK");
    return AdminNotice(playerid,message);
}
stock AdminMoney(playerid,target,amount,bool:toBank)
{
    if (!AdminIdle(target) || !gBankReady[target]) return AdminNotice(playerid,"Hedef oyunda olmali, cuzdani hazir ve menuleri kapali olmali.");
    if (amount<1 || amount>BANK_MAX) return AdminNotice(playerid,"Tutar 1 - 1000000 olmali.");
    if (!InvSQL("START TRANSACTION")) return AdminNotice(playerid,"Veritabani mesgul.");
    new cash,bank;
    if (!MarketWallet(target,cash,bank) || (toBank ? bank : cash)>BANK_MAX-amount) return AdminRollback(playerid,"Cuzdan limiti veya veritabani hatasi.");
    if (toBank) bank+=amount;else cash+=amount;
    if (!MarketWriteWallet(target,cash,bank) || !AdminAudit(playerid,target,toBank ? "bankaver" : "paraver",amount) || !InvSQL("COMMIT")) return AdminRollback(playerid,"Para islemi basarisiz.");
    MarketWalletHUD(target,cash,bank);
    SendClientMessage(target,COLOR_INFO,"Savana | Yetkili test bakiyesi: +$%d (%s).",amount,toBank ? "banka" : "nakit");
    if (playerid!=target) SendClientMessage(playerid,COLOR_INFO,"Savana | ID %d hesabina +$%d verildi.",target,amount);
    printf("[SAVANA][ADMIN] account=%d target=%d action=%s amount=%d",gAccountId[playerid],gCharId[target],toBank ? "bankaver" : "paraver",amount);
    return 1;
}
stock AdminGiveItem(playerid,target,item,amount)
{
    if (!AdminIdle(target)) return AdminNotice(playerid,"Hedefin menuleri kapali olmali.");
    if (item<0 || item>=3 || amount<1 || amount>100) return AdminNotice(playerid,"Sadece su, hamburger ve bandaj; 1-100 adet.");
    if (!InvSQL("START TRANSACTION")) return AdminNotice(playerid,"Veritabani mesgul.");
    if (!InvSeedSync(target) || !InvReadRows(target,true)) return AdminRollback(playerid,"Envanter okunamadi.");
    if (gInvQuantity[target][item]+amount>100 || InvWeight(target)+amount*gInvGrams[item]>INV_CAPACITY) return AdminRollback(playerid,"Envanter kapasitesi yetersiz.");
    if (!InvAdjust(target,item,amount) || !AdminAudit(playerid,target,"itemver",amount,item+1) || !InvSQL("COMMIT")) return AdminRollback(playerid,"Esya islemi basarisiz.");
    SendClientMessage(target,COLOR_INFO,"Savana | Envanterinize %d adet test esyasi eklendi.",amount);
    if (playerid!=target) AdminNotice(playerid,"Test esyasi verildi.");
    printf("[SAVANA][ADMIN] account=%d target=%d item=%d amount=%d",gAccountId[playerid],gCharId[target],item+1,amount);
    return 1;
}
stock AdminMove(playerid,target,Float:x,Float:y,Float:z,Float:a,const action[])
{
    if (!AdminIdle(target) || GetPlayerState(target)!=PLAYER_STATE_ONFOOT) return AdminNotice(playerid,"Hedef yuruyerek olmali ve tum menuleri kapatmali.");
    if (!PositionValid(x,y,z,a,0,0)) return AdminNotice(playerid,"Konum harita sinirlari disinda.");
    if (!InvSQL("START TRANSACTION")) return AdminNotice(playerid,"Veritabani mesgul.");
    new query[512],detail[128];
    mysql_format(gDB,query,sizeof query,"INSERT INTO character_positions(character_id,x,y,z,angle,world_id,interior_id) VALUES(%d,%f,%f,%f,%f,0,0) ON DUPLICATE KEY UPDATE x=VALUES(x),y=VALUES(y),z=VALUES(z),angle=VALUES(angle),world_id=0,interior_id=0",gCharId[target],x,y,z,a);
    format(detail,sizeof detail,"%.2f %.2f %.2f",x,y,z);
    if (!InvSQL(query) || !AdminAudit(playerid,target,action,0,0,detail) || !InvSQL("COMMIT")) return AdminRollback(playerid,"Konum kaydedilemedi.");
    gMarketInside[target]=0;
    SetPlayerVirtualWorld(target,0);SetPlayerInterior(target,0);SetPlayerPos(target,x,y,z);SetPlayerFacingAngle(target,a);SetCameraBehindPlayer(target);
    gPositionXYZ[target][0]=x;gPositionXYZ[target][1]=y;gPositionXYZ[target][2]=z;gPositionXYZ[target][3]=a;
    gPositionWorld[target]=0;gPositionInterior[target]=0;gPositionCached[target]=true;gPositionLast[target]=GetTickCount();
    SendClientMessage(target,COLOR_INFO,"Savana | Yetkili konumunuza mudahale etti.");
    if (playerid!=target) AdminNotice(playerid,"Oyuncu isinlandi.");
    printf("[SAVANA][ADMIN] account=%d target=%d action=%s",gAccountId[playerid],gCharId[target],action);
    return 1;
}
stock AdminCommand(playerid,const cmdtext[])
{
    new cursor,command[24],first[24],second[24],third[24];
    if (!AdminArg(cmdtext,cursor,command,sizeof command)) return 0;
    if(MedicalAdminCommand(playerid,cmdtext))return 1;
    if(ServiceAdminCommand(playerid,cmdtext))return 1;
    if (AdminModeration(playerid,cmdtext,command,cursor)) return 1;
    if (AdminExtended(playerid,cmdtext,command,cursor)) return 1;
    new operation;
    if (!strcmp(command,"/admin",true)) operation=12;
    else if (!strcmp(command,"/adminyardim",true) || !strcmp(command,"/ahelp",true)) operation=1;
    else if ((!strcmp(command,"/paraver",true) || !strcmp(command,"/givecash",true))) operation=2;
    else if ((!strcmp(command,"/bankaver",true) || !strcmp(command,"/givebank",true))) operation=3;
    else if ((!strcmp(command,"/itemver",true) || !strcmp(command,"/giveitem",true))) operation=4;
    else if (!strcmp(command,"/gotopos",true)) operation=5;
    else if (!strcmp(command,"/goto",true)) operation=6;
    else if (!strcmp(command,"/gethere",true)) operation=7;
    else if (!strcmp(command,"/galerigoto",true)) operation=8;
    else if ((!strcmp(command,"/canver",true) || !strcmp(command,"/sethp",true))) operation=9;
    else if ((!strcmp(command,"/zirhver",true) || !strcmp(command,"/setarmor",true))) operation=10;
    else if (!strcmp(command,"/kick",true)) operation=11;
    else return 0;

    new level=AdminLevel(playerid);
    if (!level) return AdminNotice(playerid,"Bu komut icin yetkiniz yok.");
    if (!CharacterReady(playerid)) return AdminNotice(playerid,"Once karakterinize girin.");
    if (operation==12)
    {
        if (!AdminEnd(cmdtext,cursor) || (!AdminIdle(playerid) && !(MedicalBlocked(playerid)&&!gCefOpen[playerid]&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT))) return AdminNotice(playerid,"Once diger menuleri kapatin.");
        return SavanaCefOpenMode(playerid,6);
    }
    if (operation==1)
    {
        SendClientMessage(playerid,COLOR_INFO,"Savana | Admin seviye %d (%s)",level,level==ADMIN_OWNER ? "Yonetici" : "Moderator");
        AdminNotice(playerid,"/gotopos X Y Z | /goto ID | /gethere ID | /galerigoto | /kick ID");
        AdminNotice(playerid,"/yarala ID | /iyilestir ID | /canlandir ID | /hastaneyegonder ID | /ck ID");
        AdminNotice(playerid,"/freeze ID | /unfreeze ID | /stats ID | /checkinv ID");
        AdminNotice(playerid,"/warn ID sebep | /mute ID dakika | /unmute ID | /a mesaj");
        AdminNotice(playerid,"/raporlar | /performans | /ustara ID | /cezakes ID miktar | /silahaelkoy ID");
        if(level==ADMIN_OWNER){AdminNotice(playerid,"/setcash /setbank /takeitem /fixveh /settime /setweather /setskin");AdminNotice(playerid,"/ban ID sebep | /tempban ID dakika sebep | /unban hesapID | /ann mesaj");AdminNotice(playerid,"/evolustur /evliste /evgit /evfiyat /evinterior /evsil /evgaraj /evsahip /evkilit /evduzenle");}
        if (level==ADMIN_OWNER)
        {
            AdminNotice(playerid,"/paraver ID miktar | /bankaver ID miktar | /itemver ID su/hamburger/bandaj adet");
            AdminNotice(playerid,"/canver ID 1-100 | /zirhver ID 0-100");
            AdminNotice(playerid,"/silahver ID 1-3 | /mermiver ID adet | /silahal ID | /silahgoto");
            AdminNotice(playerid,"/ruhsatver ID | /ruhsatal ID | /ehliyetver ID | /ehliyetal ID | /kursgoto");
            AdminNotice(playerid,"/yakitayarla ID 0-100 | hedef surucu, arac duruyor");
            AdminNotice(playerid,"/isyeriolustur /isyeriliste /isyerigoto /isyeriduzenle /isyeribilgi");
            AdminNotice(playerid,"/isyerifiyat /isyeriisim /isyeritur /isyeriinterior /isyerisahip /isyerikonum /isyerisil");
        }
        return 1;
    }
    if (!AdminIdle(playerid)) return AdminNotice(playerid,"Once acik menuleri ve test surusunu kapatin.");
    if (((operation>=2 && operation<=4) || operation==9 || operation==10) && level<ADMIN_OWNER) return AdminNotice(playerid,"Yonetici yetkisi gerekli.");
    if (operation==8)
    {
        if (!AdminEnd(cmdtext,cursor)) return AdminNotice(playerid,"Kullanim: /galerigoto");
        return AdminMove(playerid,playerid,VEH_DEALER_X,VEH_DEALER_Y,VEH_DEALER_Z,0.0,"galerigoto");
    }
    if (operation==5)
    {
        new Float:x,Float:y,Float:z;
        if (!AdminArg(cmdtext,cursor,first,sizeof first) || !AdminArg(cmdtext,cursor,second,sizeof second) || !AdminArg(cmdtext,cursor,third,sizeof third) || !AdminEnd(cmdtext,cursor) || !AdminFloat(first,x) || !AdminFloat(second,y) || !AdminFloat(third,z)) return AdminNotice(playerid,"Kullanim: /gotopos X Y Z");
        return AdminMove(playerid,playerid,x,y,z,0.0,"gotopos");
    }
    if (!AdminArg(cmdtext,cursor,first,sizeof first)) return AdminNotice(playerid,"Oyuncu ID girin. /adminyardim");
    new target=AdminNumber(first,MAX_PLAYERS-1);
    if (!AdminTarget(target)) return AdminNotice(playerid,"Oyuncu bulunamadi veya karakter aktif degil.");
    if (target!=playerid && (operation==7 || operation==11) && AdminLevel(target)>=level) return AdminNotice(playerid,"Bu yetkiliye mudahale edemezsiniz.");
    if (operation==2 || operation==3 || operation==9 || operation==10)
    {
        if (!AdminArg(cmdtext,cursor,second,sizeof second) || !AdminEnd(cmdtext,cursor)) return AdminNotice(playerid,"ID ve miktar girin. /adminyardim");
        new amount=AdminNumber(second,operation<=3 ? BANK_MAX : 100);
        if (operation<=3) return AdminMoney(playerid,target,amount,operation==3);
        if (!AdminIdle(target) || amount<0 || (operation==9 && amount==0)) return AdminNotice(playerid,"Gecersiz deger veya hedef islemde.");
        if (!AdminAudit(playerid,target,operation==9 ? "canver" : "zirhver",amount)) return AdminNotice(playerid,"Islem loglanamadi.");
        if (operation==9) SetPlayerHealth(target,float(amount));else SetPlayerArmour(target,float(amount));
        return AdminNotice(playerid,"Test degeri ayarlandi.");
    }
    if (operation==4)
    {
        if (!AdminArg(cmdtext,cursor,second,sizeof second) || !AdminArg(cmdtext,cursor,third,sizeof third) || !AdminEnd(cmdtext,cursor)) return AdminNotice(playerid,"Kullanim: /itemver ID su/hamburger/bandaj adet");
        return AdminGiveItem(playerid,target,AdminItem(second),AdminNumber(third,100));
    }
    if (!AdminEnd(cmdtext,cursor)) return AdminNotice(playerid,"Gecersiz parametre. /adminyardim");
    if (operation==11)
    {
        if (target==playerid) return AdminNotice(playerid,"Kendinizi atamazsiniz.");
        if (!AdminAudit(playerid,target,"kick")) return AdminNotice(playerid,"Islem loglanamadi.");
        SendClientMessage(target,COLOR_ERROR,"Savana | Bir yetkili tarafindan sunucudan cikarildiniz.");
        Kick(target);
        return AdminNotice(playerid,"Oyuncu sunucudan cikarildi.");
    }
    new other=operation==6 ? target : playerid,Float:x,Float:y,Float:z,Float:a;
    if (GetPlayerVirtualWorld(other)!=0 || GetPlayerInterior(other)!=0 || !AdminIdle(other)) return AdminNotice(playerid,"Hedef dis dunyada ve islem disinda olmali.");
    GetPlayerPos(other,x,y,z);GetPlayerFacingAngle(other,a);
    return AdminMove(playerid,operation==6 ? playerid : target,x,y,z,a,operation==6 ? "goto" : "gethere");
}
stock AdminStart()
{
    if (!DatabaseReady()) return 0;
    new Cache:result=mysql_query(gDB,"SELECT COUNT(*) AS total FROM account_admins");
    new bool:ok=result!=MYSQL_INVALID_CACHE && mysql_errno(gDB)==0;
    if (result!=MYSQL_INVALID_CACHE) cache_delete(result);
    return ok;
}

stock AdminPanelSnapshot(playerid)
{
    if (!gCefOpen[playerid] || !gCefPage[playerid] || gCefMode[playerid]!=6) return 1;
    new level=AdminLevel(playerid);
    if (!level) return SavanaCefClose(playerid);
    new data[4096], entry[96], count;
    format(data,sizeof data,"{\"level\":%d,\"players\":[",level);
    for (new i, slotLimit = PlayerSlotLimit(); i < slotLimit && count<40; i++)
    {
        if (!AdminTarget(i)) continue;
        // Character names are validated ASCII, but never embed free-form input.
        new safeName[25];
        format(safeName,sizeof safeName,"%s",gCharName[i]);
        for (new j; safeName[j]; j++)
        {
            new c=safeName[j];
            if (!((c>='A' && c<='Z') || (c>='a' && c<='z') || (c>='0' && c<='9') || c=='_' || c==' ')) safeName[j]='?';
        }
        format(entry,sizeof entry,"%s{\"id\":%d,\"generation\":%d,\"name\":\"%s\"}",count ? "," : "",i,gGeneration[i],safeName);
        strcat(data,entry,sizeof data);
        count++;
    }
    strcat(data,"]}",sizeof data);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:admin",CEF_STR(data));
    if(level==ADMIN_OWNER)BillingAdminSnapshot(playerid);
    return 1;
}
public SavanaCefAdminEvent(playerid,browserid,operation,target,generation,amount,item)
{
    if (!SavanaCefValid(playerid,browserid) || !gCefPage[playerid] || gCefMode[playerid]!=6) return 1;
    if(operation==28)return BillingAdminSet(playerid,item,amount);
    if(operation==29&&AdminLevel(playerid)==ADMIN_OWNER)return BillingAdminSnapshot(playerid);
    if (!AdminLevel(playerid) || !AdminTarget(target) || gGeneration[target]!=generation) return SavanaCefNotice(playerid,"Hedef veya yetki degisti.");
    if (operation<1 || operation>27 || amount<0 || amount>BANK_MAX || item<0 || item>2) return 1;
    new cmd[96];
    switch (operation)
    {
        case 1: format(cmd,sizeof cmd,"/goto %d",target);
        case 2: format(cmd,sizeof cmd,"/gethere %d",target);
        case 3: format(cmd,sizeof cmd,"/canver %d %d",target,amount);
        case 4: format(cmd,sizeof cmd,"/zirhver %d %d",target,amount);
        case 5: format(cmd,sizeof cmd,"/paraver %d %d",target,amount);
        case 6: format(cmd,sizeof cmd,"/bankaver %d %d",target,amount);
        case 7: format(cmd,sizeof cmd,"/itemver %d %d %d",target,item+1,amount);
        case 8: format(cmd,sizeof cmd,"/kick %d",target);
        case 9: format(cmd,sizeof cmd,"/freeze %d",target);
        case 10: format(cmd,sizeof cmd,"/unfreeze %d",target);
        case 11: format(cmd,sizeof cmd,"/stats %d",target);
        case 12: format(cmd,sizeof cmd,"/setcash %d %d",target,amount);
        case 13: format(cmd,sizeof cmd,"/setbank %d %d",target,amount);
        case 14: format(cmd,sizeof cmd,"/takeitem %d %d %d",target,item+1,amount);
        case 15: format(cmd,sizeof cmd,"/yarala %d",target);
        case 16: format(cmd,sizeof cmd,"/iyilestir %d",target);
        case 17: format(cmd,sizeof cmd,"/canlandir %d",target);
        case 18: format(cmd,sizeof cmd,"/hastaneyegonder %d",target);
        case 19: format(cmd,sizeof cmd,"/ck %d",target);
        case 20: format(cmd,sizeof cmd,"/silahver %d %d",target,item+1);
        case 21: format(cmd,sizeof cmd,"/mermiver %d %d",target,amount);
        case 22: format(cmd,sizeof cmd,"/ruhsatver %d",target);
        case 23: format(cmd,sizeof cmd,"/ruhsatal %d",target);
        case 24: format(cmd,sizeof cmd,"/ehliyetver %d",target);
        case 25: format(cmd,sizeof cmd,"/ehliyetal %d",target);
        case 26: format(cmd,sizeof cmd,"/silahal %d",target);
        case 27: format(cmd,sizeof cmd,"/yakitayarla %d %d",target,amount);
    }
    SavanaCefClose(playerid);
    // Exact same server-side checks and audit as typed commands.
    return AdminCommand(playerid,cmd);
}

stock AdminExtended(playerid,const cmdtext[],const command[],cursor)
{
    new op;
    if(!strcmp(command,"/freeze",true))op=1;
    else if(!strcmp(command,"/unfreeze",true))op=2;
    else if(!strcmp(command,"/stats",true))op=3;
    else if(!strcmp(command,"/setcash",true))op=4;
    else if(!strcmp(command,"/setbank",true))op=5;
    else if(!strcmp(command,"/takeitem",true))op=6;
    else if(!strcmp(command,"/checkinv",true))op=7;
    else if(!strcmp(command,"/fixveh",true))op=8;
    else if(!strcmp(command,"/settime",true))op=9;
    else if(!strcmp(command,"/setweather",true))op=10;
    else if(!strcmp(command,"/setskin",true))op=11;
    else return 0;
    new level=AdminLevel(playerid);
    if(!level||!AdminIdle(playerid))return AdminNotice(playerid,"Yetki ve kapali menuler gerekli.");
    if(op>=4&&op!=7&&level<ADMIN_OWNER)return AdminNotice(playerid,"Yonetici yetkisi gerekli.");
    new arg[24],arg2[24],arg3[24];
    if(op==8)
    {
        if(!AdminEnd(cmdtext,cursor)||!IsPlayerInAnyVehicle(playerid))return AdminNotice(playerid,"Bir aracta olmalisiniz.");
        if(!AdminAudit(playerid,playerid,"fixveh"))return AdminNotice(playerid,"Islem loglanamadi.");
        RepairVehicle(GetPlayerVehicleID(playerid));return AdminNotice(playerid,"Arac tamir edildi.");
    }
    if(!AdminArg(cmdtext,cursor,arg,sizeof arg))return AdminNotice(playerid,"Deger girin.");
    if(op==9||op==10)
    {
        new value=AdminNumber(arg,op==9 ? 23 : 45);
        if(value<0||!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"Gecersiz deger.");
        if(!AdminAudit(playerid,playerid,op==9 ? "settime" : "setweather",value))return AdminNotice(playerid,"Islem loglanamadi.");
        if(op==9)SetWorldTime(value);else SetWeather(value);return AdminNotice(playerid,"Dunya ayari guncellendi.");
    }
    new target=AdminNumber(arg,MAX_PLAYERS-1);
    if(!AdminTarget(target)||!AdminIdle(target))return AdminNotice(playerid,"Hedef hazir degil.");
    if(target!=playerid && AdminLevel(target)>=level && (op!=3&&op!=7))return AdminNotice(playerid,"Bu yetkiliye mudahale edemezsiniz.");
    if(op==1||op==2)
    {
        if(!AdminEnd(cmdtext,cursor)||!AdminAudit(playerid,target,op==1 ? "freeze" : "unfreeze"))return AdminNotice(playerid,"Islem basarisiz.");
        TogglePlayerControllable(target,op==2);return AdminNotice(playerid,"Oyuncu kontrolu guncellendi.");
    }
    if(op==3||op==7)
    {
        if(!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"Gecersiz parametre.");
        if(op==3)SendClientMessage(playerid,COLOR_INFO,"ID %d | %s | Karakter %d | Nakit %d | Banka %d",target,gCharName[target],gCharId[target],gBankCash[target],gBankBalance[target]);
        else if(InvSeedSync(target)&&InvReadRows(target,false))SendClientMessage(playerid,COLOR_INFO,"ID %d | Su %d | Hamburger %d | Bandaj %d | Telefon %d | Kimlik %d",target,gInvQuantity[target][0],gInvQuantity[target][1],gInvQuantity[target][2],gInvQuantity[target][3],gInvQuantity[target][4]);
        return 1;
    }
    if(!AdminArg(cmdtext,cursor,arg2,sizeof arg2))return AdminNotice(playerid,"Miktar girin.");
    if(op==6)
    {
        new item=AdminItem(arg2),amount;
        if(!AdminArg(cmdtext,cursor,arg3,sizeof arg3)||!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"/takeitem ID esya adet");
        amount=AdminNumber(arg3,100);
        if(item<0||amount<1)return AdminNotice(playerid,"Gecersiz esya veya miktar.");
        if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"DB mesgul.");
        if(!InvSeedSync(target)||!InvReadRows(target,true)||gInvQuantity[target][item]<amount||!InvAdjust(target,item,-amount)||!AdminAudit(playerid,target,"takeitem",amount,item+1)||!InvSQL("COMMIT"))return AdminRollback(playerid,"Esya alinamadi.");
        return AdminNotice(playerid,"Esya alindi.");
    }
    new value=AdminNumber(arg2,op==11 ? 311 : BANK_MAX);
    if(value<0||!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"Gecersiz deger.");
    if(op==11)
    {
        if(value<1 || value==74 || value==265 || value>311)return AdminNotice(playerid,"Gecersiz skin.");
        if(!AdminAudit(playerid,target,"setskin",value))return AdminNotice(playerid,"Islem loglanamadi.");
        // Temporary test skin; character appearance remains unchanged after reconnect.
        SetPlayerSkin(target,value);return AdminNotice(playerid,"Gecici skin ayarlandi.");
    }
    if(!gBankReady[target]||!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"Cuzdan hazir degil.");
    new cash,bank;
    if(!MarketWallet(target,cash,bank))return AdminRollback(playerid,"Cuzdan okunamadi.");
    if(op==4)cash=value;else bank=value;
    if(!MarketWriteWallet(target,cash,bank)||!AdminAudit(playerid,target,op==4 ? "setcash" : "setbank",value)||!InvSQL("COMMIT"))return AdminRollback(playerid,"Cuzdan yazilamadi.");
    MarketWalletHUD(target,cash,bank);return AdminNotice(playerid,"Bakiye ayarlandi.");
}

public SavanaCefAdminHouseEvent(playerid,browserid,operation,id,value)
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=6||AdminLevel(playerid)<ADMIN_OWNER)return 1;
    if(id<0||id>1000000||value<0||value>1000000)return 1;
    new cmd[96];
    switch(operation)
    {
        case 1: format(cmd,sizeof cmd,"/evolustur %d",value);
        case 2: format(cmd,sizeof cmd,"/evgit %d",id);
        case 3: format(cmd,sizeof cmd,"/evfiyat %d %d",id,value);
        case 4: format(cmd,sizeof cmd,"/evinterior %d %d",id,value);
        case 5: format(cmd,sizeof cmd,"/evkilit %d %d",id,value);
        case 6: format(cmd,sizeof cmd,"/evbilgi %d",id);
        case 7: format(cmd,sizeof cmd,"/evliste");
        case 8: format(cmd,sizeof cmd,"/evsil %d",id);
        case 9: format(cmd,sizeof cmd,"/evgaraj %d",id);
        default: return 1;
    }
    SavanaCefClose(playerid);return HouseAdminCommand(playerid,cmd);
}

stock AdminModeration(playerid,const cmdtext[],const command[],cursor)
{
    new op;
    if(!strcmp(command,"/warn",true))op=1;
    else if(!strcmp(command,"/ban",true))op=2;
    else if(!strcmp(command,"/tempban",true))op=3;
    else if(!strcmp(command,"/mute",true))op=4;
    else if(!strcmp(command,"/unmute",true))op=5;
    else if(!strcmp(command,"/a",true))op=6;
    else if(!strcmp(command,"/ann",true))op=7;
    else if(!strcmp(command,"/unban",true))op=8;
    else return 0;
    new level=AdminLevel(playerid);
    if(!level||!CharacterReady(playerid))return AdminNotice(playerid,"Yetki gerekli.");
    if((op==2||op==3||op==7||op==8)&&level<ADMIN_OWNER)return AdminNotice(playerid,"Yonetici yetkisi gerekli.");
    new arg[24],arg2[24],msg[101],query[512];
    if(op==6||op==7)
    {
        while(cmdtext[cursor]==' ')cursor++;
        format(msg,sizeof msg,"%s",cmdtext[cursor]);
        if(!msg[0])return AdminNotice(playerid,"Mesaj girin.");
        for(new i;msg[i];i++)if(msg[i]=='{'||msg[i]=='}'||(msg[i]&0xFF)<32||(msg[i]&0xFF)>126)msg[i]=' ';
        if(op==7)
        {
            if(!AdminAudit(playerid,playerid,"ann",0,0,msg))return AdminNotice(playerid,"Islem loglanamadi.");
            SendClientMessageToAll(COLOR_INFO,"Savana | Duyuru: %s",msg);
        }
        else for (new i, slotLimit = PlayerSlotLimit(); i < slotLimit;i++)if(IsPlayerConnected(i)&&!IsPlayerNPC(i)&&AdminLevel(i))SendClientMessage(i,COLOR_INFO,"[Admin] %s: %s",gCharName[playerid],msg);
        return 1;
    }
    if(!AdminArg(cmdtext,cursor,arg,sizeof arg))return AdminNotice(playerid,"ID girin.");
    if(op==8)
    {
        new account=AdminNumber(arg,9999999);
        if(account<1||!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"/unban hesapID");
        mysql_format(gDB,query,sizeof query,"UPDATE account_moderation SET ban_until=0 WHERE account_id=%d",account);
        if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"DB mesgul.");
        if(!InvSQL(query)||!AdminAudit(playerid,playerid,"unban",account)||!InvSQL("COMMIT"))return AdminRollback(playerid,"Yasak kaldirilamadi.");
        return AdminNotice(playerid,"Yasak kaldirildi.");
    }
    new target=AdminNumber(arg,MAX_PLAYERS-1);
    if(!AdminTarget(target)||target==playerid||AdminLevel(target)>=level)return AdminNotice(playerid,"Gecersiz hedef veya yetki.");
    new minutes;
    if(op==3||op==4)
    {
        if(!AdminArg(cmdtext,cursor,arg2,sizeof arg2))return AdminNotice(playerid,"Sureyi dakika girin.");
        minutes=AdminNumber(arg2,43200);
        if(minutes<1)return AdminNotice(playerid,"Sure 1-43200 dakika.");
    }
    while(cmdtext[cursor]==' ')cursor++;
    format(msg,sizeof msg,"%s",cmdtext[cursor]);
    for(new i;msg[i];i++)if(msg[i]=='{'||msg[i]=='}'||(msg[i]&0xFF)<32||(msg[i]&0xFF)>126)msg[i]=' ';
    if((op==1||op==2||op==3)&&!msg[0])return AdminNotice(playerid,"Sebep girin.");
    if(op==1)
    {
        if(!AdminAudit(playerid,target,"warn",0,0,msg))return AdminNotice(playerid,"Islem loglanamadi.");
        SendClientMessage(target,COLOR_ERROR,"Savana | Yetkili uyarisi: %s",msg);return AdminNotice(playerid,"Uyari gonderildi.");
    }
    new expiry=op==2 ? -1 : (op==5 ? 0 : gettime()+minutes*60);
    if(op==2||op==3)mysql_format(gDB,query,sizeof query,"INSERT INTO account_moderation(account_id,ban_until) VALUES(%d,%d) ON DUPLICATE KEY UPDATE ban_until=VALUES(ban_until)",gAccountId[target],expiry);
    else mysql_format(gDB,query,sizeof query,"INSERT INTO account_moderation(account_id,mute_until) VALUES(%d,%d) ON DUPLICATE KEY UPDATE mute_until=VALUES(mute_until)",gAccountId[target],expiry);
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"DB mesgul.");
    if(!InvSQL(query)||!AdminAudit(playerid,target,op==2 ? "ban" : (op==3 ? "tempban" : (op==4 ? "mute" : "unmute")),minutes,0,msg)||!InvSQL("COMMIT"))return AdminRollback(playerid,"Ceza kaydedilemedi.");
    if(op==2||op==3){SendClientMessage(target,COLOR_ERROR,"Savana | Yasaklandiniz: %s",msg);Kick(target);}
    else{gMuteUntil[target]=expiry;SendClientMessage(target,COLOR_ERROR,op==4 ? "Savana | Sohbet cezaniz basladi." : "Savana | Sohbet cezaniz kaldirildi.");}
    return AdminNotice(playerid,"Ceza islemi kaydedildi.");
}



#define ATM_DELETE_DIALOG (4932)
new gAtmDeleteId[MAX_PLAYERS],gAtmDeleteGen[MAX_PLAYERS];
new gAtmEditId[MAX_PLAYERS],gAtmEditGen[MAX_PLAYERS],gAtmEditDeadline[MAX_PLAYERS],gAtmEditObject[MAX_PLAYERS];
new Float:gAtmEditStart[MAX_PLAYERS][4];
stock BankAtmEditCancel(playerid,bool:cancelNative=true)
{
    new obj=gAtmEditObject[playerid]-1;
    gAtmEditObject[playerid]=0;gAtmEditId[playerid]=0;gAtmEditGen[playerid]=0;
    if(obj>=0&&IsPlayerConnected(playerid))
    {
        if(cancelNative)CancelEdit(playerid);
        DestroyPlayerObject(playerid,obj);
    }
    return 1;
}
stock bool:BankAtmEditContext(playerid)
{
    return gAtmEditId[playerid]>0&&gAtmEditGen[playerid]==gGeneration[playerid]&&gettime()<gAtmEditDeadline[playerid]
        &&AdminIdle(playerid)&&!PhoneFitEditing(playerid)&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT&&GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0;
}
stock BankAtmEditTick(playerid)
{
    if(gAtmEditId[playerid]&&!BankAtmEditContext(playerid))BankAtmEditCancel(playerid);
    return 1;
}
stock BankAtmEditBegin(playerid)
{
    new slot=BankAtmNearest(playerid,4.0);
    if(slot<0)return AdminNotice(playerid,"Duzenlenecek ATM yok.");
    BankAtmEditCancel(playerid);
    new objectid=CreatePlayerObject(playerid,19324,gBankAtm[slot][ATM_X],gBankAtm[slot][ATM_Y],gBankAtm[slot][ATM_Z],0.0,0.0,gBankAtm[slot][ATM_A],80.0);
    if(objectid==INVALID_OBJECT_ID)return AdminNotice(playerid,"ATM onizlemesi olusturulamadi.");
    gAtmEditId[playerid]=gBankAtm[slot][ATM_ID];gAtmEditGen[playerid]=gGeneration[playerid];gAtmEditDeadline[playerid]=gettime()+180;
    gAtmEditStart[playerid][0]=gBankAtm[slot][ATM_X];gAtmEditStart[playerid][1]=gBankAtm[slot][ATM_Y];gAtmEditStart[playerid][2]=gBankAtm[slot][ATM_Z];gAtmEditStart[playerid][3]=gBankAtm[slot][ATM_A];
    gAtmEditObject[playerid]=objectid+1;
    EditPlayerObject(playerid,objectid);
    return AdminNotice(playerid,"ATM: oklarla konumu, Z ekseniyle aciyi ayarla. Disket kaydeder, ESC iptal.");
}
stock BankAtmEditSave(playerid,Float:x,Float:y,Float:z,Float:a)
{
    new id=gAtmEditId[playerid],slot=-1;
    for(new i;i<BANK_ATM_LIMIT;i++)if(gBankAtm[i][ATM_ID]==id){slot=i;break;}
    if(a>=-360.0&&a<0.0)a+=360.0;
    if(a>=360.0&&a<=720.0)a-=360.0;
    new bool:ok=BankAtmEditContext(playerid)&&AdminLevel(playerid)>=ADMIN_MOD&&slot>=0&&PositionValid(x,y,z,a,0,0)&&IsPlayerInRangeOfPoint(playerid,50.0,x,y,z);
    if(ok)ok=gBankAtm[slot][ATM_X]==gAtmEditStart[playerid][0]&&gBankAtm[slot][ATM_Y]==gAtmEditStart[playerid][1]&&gBankAtm[slot][ATM_Z]==gAtmEditStart[playerid][2]&&gBankAtm[slot][ATM_A]==gAtmEditStart[playerid][3];
    if(ok)for(new i;i<BANK_ATM_LIMIT;i++)
    {
        if(i==slot||!gBankAtm[i][ATM_ID])continue;
        new Float:dx=x-gBankAtm[i][ATM_X],Float:dy=y-gBankAtm[i][ATM_Y],Float:dz=z-gBankAtm[i][ATM_Z];
        if(dx*dx+dy*dy+dz*dz<9.0){ok=false;break;}
    }
    if(!ok){BankAtmEditCancel(playerid,false);return AdminNotice(playerid,"ATM kaydedilmedi: konum, yetki veya ATM durumu degisti.");}
    new query[256],detail[128];
    mysql_format(gDB,query,sizeof query,"UPDATE map_atms SET x=%f,y=%f,z=%f,angle=%f WHERE id=%d",x,y,z,a,id);
    format(detail,sizeof detail,"%.3f %.3f %.3f %.3f",x,y,z,a);
    if(!InvSQL("START TRANSACTION")){BankAtmEditCancel(playerid,false);return AdminNotice(playerid,"Veritabani mesgul.");}
    if(!InvSQL(query)||!AdminAudit(playerid,playerid,"atmduzenle",id,0,detail)||!InvSQL("COMMIT")){BankAtmEditCancel(playerid,false);return AdminRollback(playerid,"ATM kaydedilemedi.");}
    gBankAtm[slot][ATM_X]=x;gBankAtm[slot][ATM_Y]=y;gBankAtm[slot][ATM_Z]=z;gBankAtm[slot][ATM_A]=a;
    SetObjectPos(gBankAtm[slot][ATM_OBJECT],x,y,z);SetObjectRot(gBankAtm[slot][ATM_OBJECT],0.0,0.0,a);
    Delete3DTextLabel(gBankAtm[slot][ATM_LABEL]);
    gBankAtm[slot][ATM_LABEL]=Create3DTextLabel("Savana Bank\n/atm - /banka",0xD8B474FF,x,y,z+1.6,15.0,0,false);
    BankAtmEditCancel(playerid,false);
    return AdminNotice(playerid,"ATM konumu ve acisi kalici kaydedildi.");
}
stock BankAtmEdited(playerid,playerobject,objectid,EDIT_RESPONSE:response,Float:x,Float:y,Float:z,Float:a)
{
    if(!playerobject||!gAtmEditId[playerid]||objectid+1!=gAtmEditObject[playerid])return 1;
    if(response==EDIT_RESPONSE_UPDATE)return 1;
    if(response==EDIT_RESPONSE_FINAL)return BankAtmEditSave(playerid,x,y,z,a);
    BankAtmEditCancel(playerid,false);return AdminNotice(playerid,"ATM duzenleme iptal.");
}
stock BankAtmAdmin(playerid,const cmdtext[])
{
    new bool:add=!strcmp(cmdtext,"/atmekle",true);
    new bool:edit=!strcmp(cmdtext,"/atmduzenle",true);
    if(!add&&!edit&&strcmp(cmdtext,"/atmsil",true))return 0;
    if(AdminLevel(playerid)<ADMIN_MOD||!AdminIdle(playerid)||!gBankAtmReady||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return AdminNotice(playerid,"ATM icin yetki ve uygun dis mekan gerekli.");
    if(edit)return BankAtmEditBegin(playerid);
    if(!add)
    {
        new slot=BankAtmNearest(playerid,3.0);
        if(slot<0)return AdminNotice(playerid,"Silinecek ATM bulunamadi.");
        gAtmDeleteId[playerid]=gBankAtm[slot][ATM_ID];gAtmDeleteGen[playerid]=gGeneration[playerid];
        return ShowPlayerDialog(playerid,ATM_DELETE_DIALOG,DIALOG_STYLE_MSGBOX,"Savana | ATM sil","Yakindaki ATM kalici olarak silinsin mi?","Sil","Iptal");
    }
    new slot=BankAtmFree();
    if(slot<0||BankAtmNearest(playerid,3.0)>=0)return AdminNotice(playerid,"ATM kapasitesi dolu veya yakinda ATM var.");
    new Float:x,Float:y,Float:z,Float:a,query[256],detail[128];
    GetPlayerPos(playerid,x,y,z);GetPlayerFacingAngle(playerid,a);
    if(!PositionValid(x,y,z,a,0,0))return AdminNotice(playerid,"Gecersiz konum.");
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"Veritabani mesgul.");
    mysql_format(gDB,query,sizeof query,"INSERT INTO map_atms(x,y,z,angle) VALUES(%f,%f,%f,%f)",x,y,z,a);
    new Cache:r=mysql_query(gDB,query),id;
    if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_affected_rows()==1)id=cache_insert_id();
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(id<=0||!BankAtmCreate(slot,id,x,y,z,a))return AdminRollback(playerid,"ATM olusturulamadi.");
    format(detail,sizeof detail,"%.3f %.3f %.3f %.3f",x,y,z,a);
    if(!AdminAudit(playerid,playerid,"atmekle",id,0,detail)||!InvSQL("COMMIT")){BankAtmDestroy(slot);return AdminRollback(playerid,"ATM kaydedilemedi.");}
    return AdminNotice(playerid,"ATM kalici olarak eklendi.");
}
stock BankAtmAdminDialog(playerid,dialogid,response)
{
    if(dialogid!=ATM_DELETE_DIALOG)return 0;
    new id=gAtmDeleteId[playerid],generation=gAtmDeleteGen[playerid];gAtmDeleteId[playerid]=0;
    if(!response||id<=0||generation!=gGeneration[playerid]||AdminLevel(playerid)<ADMIN_MOD||!AdminIdle(playerid))return 1;
    new slot=BankAtmNearest(playerid,3.0);
    if(slot<0||gBankAtm[slot][ATM_ID]!=id)return AdminNotice(playerid,"ATM konumu degisti; tekrar /atmsil.");
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"Veritabani mesgul.");
    new query[96];mysql_format(gDB,query,sizeof query,"DELETE FROM map_atms WHERE id=%d",id);
    if(!InvSQL(query,1)||!AdminAudit(playerid,playerid,"atmsil",id)||!InvSQL("COMMIT"))return AdminRollback(playerid,"ATM silinemedi.");
    BankAtmDestroy(slot);
    return AdminNotice(playerid,"ATM silindi.");
}
