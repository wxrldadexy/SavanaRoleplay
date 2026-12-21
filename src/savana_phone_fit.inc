// Native phone prop editor. No browser, player-owned item, or call session
// required. Only the server owner role can persist global transforms.
#define PHONE_FIT_MENU (1970)
#define PHONE_FIT_CONFIRM (1971)
#define PHONE_FIT_TTL (180)
// The watch-check clip is about 3.33 seconds; give it time to settle.
#define PHONE_FIT_READ_SETTLE_MS (3700)
enum E_PHONE_FIT
{
    PF_POSE, PF_MODEL, PF_CHAR, PF_ACCOUNT, PF_GENERATION, PF_WORLD, PF_INTERIOR, PF_DEADLINE, PF_LAST_TICK, PF_EDIT_AT,
    Float:PF_X, Float:PF_Y, Float:PF_Z
}
new gPhoneFit[MAX_PLAYERS][E_PHONE_FIT],gPhoneFitMenu[MAX_PLAYERS],gPhoneFitMenuGen[MAX_PLAYERS];
new bool:gPhoneFitAttached[MAX_PLAYERS],bool:gPhoneFitAnimated[MAX_PLAYERS],bool:gPhoneFitNativeOpen[MAX_PLAYERS];
new bool:gPhoneFitPreview[MAX_PLAYERS],gPhoneFitDraftMs[MAX_PLAYERS];
new Float:gPhoneFitDraftSpeed[MAX_PLAYERS];
new gPhoneFitOwner=INVALID_PLAYER_ID,gPhoneFitLastEnd[MAX_PLAYERS];
stock PhoneFitNotice(playerid,const msg[])
{
    SendClientMessage(playerid,COLOR_INFO,"Savana | Telefon ayari | %s",msg);
    return 1;
}
stock bool:PhoneFitEditing(playerid)
{
    return gPhoneFit[playerid][PF_POSE]!=0;
}
stock PhoneFitDefaults(pose)
{
    for(new j;j<9;j++)gPhonePropValues[pose][j]=gPhonePropDefaults[pose][j];
    return 1;
}
stock PhoneFitLoad()
{
    // Always initialize defaults, even on a failed query.
    PhoneFitDefaults(0);PhoneFitDefaults(1);
    if(!DatabaseReady())return 0;
    new Cache:timing=mysql_query(gDB,"SELECT read_ms,read_speed FROM phone_pose_settings WHERE id=1");
    if(timing!=MYSQL_INVALID_CACHE)
    {
        if(mysql_errno(gDB)==0&&cache_num_rows()==1)
        {
            cache_get_value_name_int(0,"read_ms",gPhoneReadMs);
            cache_get_value_name_float(0,"read_speed",gPhoneReadSpeed);
        }
        cache_delete(timing);
    }
    if(gPhoneReadMs<300||gPhoneReadMs>3600)gPhoneReadMs=0;
    if(gPhoneReadSpeed!=1.0&&gPhoneReadSpeed!=2.0&&gPhoneReadSpeed!=4.1)gPhoneReadSpeed=4.1;
    new Cache:r=mysql_query(gDB,"SELECT pose,off_x,off_y,off_z,rot_x,rot_y,rot_z,scale_x,scale_y,scale_z FROM phone_prop_settings ORDER BY pose");
    if(r==MYSQL_INVALID_CACHE)return 0;
    new count, bool:ok=mysql_errno(gDB)==0;
    if(ok)for(new i=0,rows=cache_num_rows();i<rows;i++)
    {
        new pose,Float:v[9];cache_get_value_name_int(i,"pose",pose);
        if(pose<0||pose>1)continue;
        cache_get_value_name_float(i,"off_x",v[0]);cache_get_value_name_float(i,"off_y",v[1]);cache_get_value_name_float(i,"off_z",v[2]);
        cache_get_value_name_float(i,"rot_x",v[3]);cache_get_value_name_float(i,"rot_y",v[4]);cache_get_value_name_float(i,"rot_z",v[5]);
        cache_get_value_name_float(i,"scale_x",v[6]);cache_get_value_name_float(i,"scale_y",v[7]);cache_get_value_name_float(i,"scale_z",v[8]);
        if(!AccessoryValuesValid(v))continue;
        for(new j;j<9;j++)gPhonePropValues[pose][j]=v[j];
        count++;
    }
    cache_delete(r);
    printf("[SAVANA][PHONEFIT] loaded=%d/2 (invalid or missing rows use defaults)",count);
    return ok?1:0;
}
stock bool:PhoneFitContext(playerid)
{
    return CharacterReady(playerid)&&!MedicalBlocked(playerid)&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT
        && !gCefOpen[playerid]&&gInvState[playerid]==INV_CLOSED&&gBankPhase[playerid]==BANK_CLOSED
        && !gVehicleMode[playerid]&&!gVehTest[playerid]&&!gMarketBiz[playerid]&&!gItemAnimTimer[playerid]
        && !CallMode(playerid)&&!gPhoneHeld[playerid]&&!gPhoneAttached[playerid]&&!gCallAttached[playerid]&&!gCallPose[playerid];
}
stock bool:PhoneFitStillValid(playerid)
{
    return PhoneFitEditing(playerid)&&gPhoneFitOwner==playerid
        && SessionMatches(playerid,gPhoneFit[playerid][PF_GENERATION],AUTH_READY)
        && gCharId[playerid]==gPhoneFit[playerid][PF_CHAR]&&gAccountId[playerid]==gPhoneFit[playerid][PF_ACCOUNT]
        && gettime()<gPhoneFit[playerid][PF_DEADLINE]&&PhoneFitContext(playerid)
        && GetPlayerVirtualWorld(playerid)==gPhoneFit[playerid][PF_WORLD]&&GetPlayerInterior(playerid)==gPhoneFit[playerid][PF_INTERIOR]
        && IsPlayerInRangeOfPoint(playerid,5.0,gPhoneFit[playerid][PF_X],gPhoneFit[playerid][PF_Y],gPhoneFit[playerid][PF_Z]);
}
stock PhoneFitCancel(playerid,bool:cancelNative=true)
{
    new pose=gPhoneFit[playerid][PF_POSE],menu=gPhoneFitMenu[playerid];
    new bool:nativeOpen=gPhoneFitNativeOpen[playerid];
    gPhoneFitNativeOpen[playerid]=false;gPhoneFitPreview[playerid]=false;gPhoneFit[playerid][PF_EDIT_AT]=0;
    gPhoneFit[playerid][PF_POSE]=0;gPhoneFitMenu[playerid]=0;gPhoneFitMenuGen[playerid]=0;
    if(gPhoneFitOwner==playerid)gPhoneFitOwner=INVALID_PLAYER_ID;
    if(pose)gPhoneFitLastEnd[playerid]=GetTickCount();
    if(IsPlayerConnected(playerid))
    {
        if(menu)HidePlayerDialog(playerid);
        if(pose&&nativeOpen&&cancelNative)CancelEdit(playerid);
        if(gPhoneFitAttached[playerid])RemovePlayerAttachedObject(playerid,PHONE_ANIM_SLOT);
        if(gPhoneFitAnimated[playerid]&&!gMedPose[playerid])
        {
            if(pose==2)
            {
                new SPECIAL_ACTION:action=GetPlayerSpecialAction(playerid);
                if(action==SPECIAL_ACTION_USECELLPHONE||(action==SPECIAL_ACTION_NONE&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT))SetPlayerSpecialAction(playerid,SPECIAL_ACTION_STOPUSECELLPHONE);
            }
            else if(pose==1&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT)ClearAnimations(playerid,SYNC_ALL);
        }
    }
    gPhoneFitAttached[playerid]=false;gPhoneFitAnimated[playerid]=false;
    return 1;
}
stock PhoneFitOpenNative(playerid)
{
    if(gPhoneFitNativeOpen[playerid])return 1;
    gPhoneFit[playerid][PF_EDIT_AT]=0;
    if(!PhoneFitStillValid(playerid)||!gPhoneFitAttached[playerid]||
        !IsPlayerAttachedObjectSlotUsed(playerid,PHONE_ANIM_SLOT)||!EditAttachedObject(playerid,PHONE_ANIM_SLOT))
    {
        PhoneFitCancel(playerid);return PhoneFitNotice(playerid,"Obje duzenleyici acilamadi.");
    }
    gPhoneFitNativeOpen[playerid]=true;
    return PhoneFitNotice(playerid,"Konum, rotasyon ve olcek ayarla. Disket = herkes icin kaydet; ESC = iptal. /telefonayariptal");
}
stock PhoneFitTick(playerid)
{
    if(!PhoneFitEditing(playerid))return 1;
    new now=GetTickCount();
    if(now-gPhoneFit[playerid][PF_LAST_TICK]<250)return 1;
    gPhoneFit[playerid][PF_LAST_TICK]=now;
    if(!PhoneFitStillValid(playerid))
    {
        PhoneFitCancel(playerid);
        return PhoneFitNotice(playerid,"Duzenleme iptal edildi. Kayit degismedi.");
    }
    // No new timer: the existing editor tick opens the native editor once.
    if(!gPhoneFitPreview[playerid]&&!gPhoneFitNativeOpen[playerid]&&now-gPhoneFit[playerid][PF_EDIT_AT]>=0)
        return PhoneFitOpenNative(playerid);
    return 1;
}
stock PhoneFitRefresh(pose)
{
    // No SQL here. Update only real, already-owned phone attachment slots.
    for(new i,limit=PlayerSlotLimit();i<limit;i++)
    {
        if(!IsPlayerConnected(i)||IsPlayerNPC(i)||!CharacterReady(i)||PhoneFitEditing(i))continue;
        if(!IsPlayerAttachedObjectSlotUsed(i,PHONE_ANIM_SLOT))continue;
        if(pose!=0&&gCallMode[i]==3&&gCallPose[i]&&gCallAttached[i])PhonePropSet(i,true);
        else if(pose!=1&&gPhoneHeld[i]&&gPhoneAttached[i])PhonePropSet(i,false);
    }
    return 1;
}
stock bool:PhoneFitWrite(pose,const Float:v[])
{
    if(pose<0||pose>1||!AccessoryValuesValid(v))return false;
    new query[768];
    mysql_format(gDB,query,sizeof query,"INSERT INTO phone_prop_settings(pose,off_x,off_y,off_z,rot_x,rot_y,rot_z,scale_x,scale_y,scale_z) VALUES(%d,%f,%f,%f,%f,%f,%f,%f,%f,%f) ON DUPLICATE KEY UPDATE off_x=VALUES(off_x),off_y=VALUES(off_y),off_z=VALUES(off_z),rot_x=VALUES(rot_x),rot_y=VALUES(rot_y),rot_z=VALUES(rot_z),scale_x=VALUES(scale_x),scale_y=VALUES(scale_y),scale_z=VALUES(scale_z)",pose,v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8]);
    return InvSQL(query);
}
stock bool:PhoneFitSave(playerid,pose,const Float:v[])
{
    if(AdminLevel(playerid)!=ADMIN_OWNER||!PhoneFitStillValid(playerid)||!AccessoryValuesValid(v)||pose!=gPhoneFit[playerid][PF_POSE]-1)return false;
    if(!InvSQL("START TRANSACTION"))return false;
    new detail[128];
    format(detail,sizeof detail,"pose=%d XYZ=%.3f,%.3f,%.3f ROT=%.2f,%.2f,%.2f SCALE=%.3f,%.3f,%.3f",pose,v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8]);
    if(!PhoneFitWrite(pose,v)||!AdminAudit(playerid,playerid,"phone_prop_save",pose,0,detail)||!InvSQL("COMMIT"))
    {
        InvSQL("ROLLBACK");return false;
    }
    // Publish only after both the settings and the audit entry commit.
    for(new j;j<9;j++)gPhonePropValues[pose][j]=v[j];
    printf("[SAVANA][PHONEFIT] saved account=%d pose=%d",gAccountId[playerid],pose);
    return true;
}
stock PhoneFitResetDefaults(playerid,pose)
{
    if(AdminLevel(playerid)!=ADMIN_OWNER||!PhoneFitContext(playerid)||AccessoryEditing(playerid)||gPhoneFitOwner!=INVALID_PLAYER_ID||pose<0||pose>2)return PhoneFitNotice(playerid,"Yetki veya duzenleme durumu gecersiz.");
    if(!InvSQL("START TRANSACTION"))return PhoneFitNotice(playerid,"Veritabani mesgul.");
    new bool:ok=true;
    if(pose!=1)ok=PhoneFitWrite(0,gPhonePropDefaults[0]);
    if(ok&&pose!=0)ok=PhoneFitWrite(1,gPhonePropDefaults[1]);
    if(!ok||!AdminAudit(playerid,playerid,"phone_prop_reset",pose,0,"global default")||!InvSQL("COMMIT"))
    {
        InvSQL("ROLLBACK");return PhoneFitNotice(playerid,"Varsayilan ayarlar kaydedilemedi.");
    }
    if(pose!=1)PhoneFitDefaults(0);
    if(pose!=0)PhoneFitDefaults(1);
    PhoneFitRefresh(pose);
    printf("[SAVANA][PHONEFIT] reset account=%d pose=%d",gAccountId[playerid],pose);
    return PhoneFitNotice(playerid,"Varsayilan ayarlar tum oyunculara uygulandi.");
}
stock PhoneFitBegin(playerid,pose,bool:preview=false)
{
    if(pose<0||pose>1||AdminLevel(playerid)!=ADMIN_OWNER||!PhoneFitContext(playerid)||AccessoryEditing(playerid)||gPhoneFitOwner!=INVALID_PLAYER_ID||IsPlayerAttachedObjectSlotUsed(playerid,PHONE_ANIM_SLOT)||GetPlayerSpecialAction(playerid)!=SPECIAL_ACTION_NONE)
        return PhoneFitNotice(playerid,"Once acik islemleri bitir ve yaya iken dene. Baska bir yetkili duzenliyor olabilir.");
    if(gPhoneFitLastEnd[playerid]&&GetTickCount()-gPhoneFitLastEnd[playerid]<750)return PhoneFitNotice(playerid,"Bir saniye sonra tekrar dene.");
    if(!PhonePropAvailable(playerid,pose!=0))return PhoneFitNotice(playerid,"Ozel telefon modeli henuz yuklenmedi. Tekrar baglanip deneyin.");
    AnimInterrupt(playerid,true);
    gPhoneFitOwner=playerid;
    gPhoneFit[playerid][PF_POSE]=pose+1;
    gPhoneFit[playerid][PF_MODEL]=pose?PHONE_CUSTOM_CALL_MODEL:PHONE_CUSTOM_MODEL;
    gPhoneFit[playerid][PF_CHAR]=gCharId[playerid];gPhoneFit[playerid][PF_ACCOUNT]=gAccountId[playerid];gPhoneFit[playerid][PF_GENERATION]=gGeneration[playerid];
    gPhoneFit[playerid][PF_WORLD]=GetPlayerVirtualWorld(playerid);gPhoneFit[playerid][PF_INTERIOR]=GetPlayerInterior(playerid);
    gPhoneFit[playerid][PF_DEADLINE]=gettime()+PHONE_FIT_TTL;gPhoneFit[playerid][PF_LAST_TICK]=GetTickCount();
    gPhoneFit[playerid][PF_EDIT_AT]=0;gPhoneFitNativeOpen[playerid]=false;
    GetPlayerPos(playerid,gPhoneFit[playerid][PF_X],gPhoneFit[playerid][PF_Y],gPhoneFit[playerid][PF_Z]);
    if(pose)gPhoneFitAnimated[playerid]=SetPlayerSpecialAction(playerid,SPECIAL_ACTION_USECELLPHONE);
    else gPhoneFitAnimated[playerid]=PhoneReadPose(playerid);
    // Use exactly the same custom pose and attachment as normal phone use.
    if(gPhoneFitAnimated[playerid])gPhoneFitAttached[playerid]=PhonePropSet(playerid,pose!=0);
    if(!gPhoneFitAttached[playerid])
    {
        PhoneFitCancel(playerid);return PhoneFitNotice(playerid,"Obje duzenleyici acilamadi.");
    }
    if(preview&&!pose)
    {
        gPhoneFitPreview[playerid]=true;gPhoneFitDraftMs[playerid]=gPhoneReadMs;gPhoneFitDraftSpeed[playerid]=gPhoneReadSpeed;
        return PhoneFitNotice(playerid,"/telefonpozileri /telefonpozgeri (100ms), /telefonpozhiz (1/2/4.1), /telefonpoztekrar /telefonpozkaydet /telefonayariptal");
    }
    if(pose)return PhoneFitOpenNative(playerid);
    gPhoneFit[playerid][PF_EDIT_AT]=GetTickCount()+(gPhoneReadMs?gPhoneReadMs+250:floatround(PHONE_FIT_READ_SETTLE_MS*4.1/gPhoneReadSpeed));
    return PhoneFitNotice(playerid,"Kol sabitleniyor. Duzenleyici birazdan acilacak. Iptal: /telefonayariptal");
}
stock PhoneFitPreviewCommand(playerid,const cmdtext[])
{
    if(!strcmp(cmdtext,"/telefonpoztest",true))return PhoneFitBegin(playerid,0,true);
    if(!gPhoneFitPreview[playerid])return 0;
    if(!PhoneFitStillValid(playerid)||AdminLevel(playerid)!=ADMIN_OWNER)
    {PhoneFitCancel(playerid);return PhoneFitNotice(playerid,"Poz denemesi iptal.");}
    new ms=gPhoneFitDraftMs[playerid];new Float:speed=gPhoneFitDraftSpeed[playerid];
    if(!strcmp(cmdtext,"/telefonpozileri",true))ms=ms?ms+100:300;
    else if(!strcmp(cmdtext,"/telefonpozgeri",true))ms=ms<=300?0:ms-100;
    else if(!strcmp(cmdtext,"/telefonpozhiz",true))speed=speed==4.1?1.0:(speed==1.0?2.0:4.1);
    else if(!strcmp(cmdtext,"/telefonpozkaydet",true))
    {
        new query[160];mysql_format(gDB,query,sizeof query,"UPDATE phone_pose_settings SET read_ms=%d,read_speed=%.1f WHERE id=1",ms,speed);
        if(!InvSQL("START TRANSACTION"))return PhoneFitNotice(playerid,"Veritabani mesgul.");
        if(!InvSQL(query)||!AdminAudit(playerid,playerid,"phone_pose_preview",ms,0)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return PhoneFitNotice(playerid,"Poz kaydedilemedi.");}
        gPhoneReadMs=ms;gPhoneReadSpeed=speed;PhoneFitCancel(playerid);
        return PhoneFitNotice(playerid,"Poz sure/hiz ayari kaydedildi. Tam kare dondurma desteklenmez.");
    }
    else if(strcmp(cmdtext,"/telefonpoztekrar",true))return 0;
    if(ms>3600)ms=3600;
    gPhoneFitDraftMs[playerid]=ms;gPhoneFitDraftSpeed[playerid]=speed;
    ClearAnimations(playerid,SYNC_ALL);
    gPhoneFitAnimated[playerid]=PhoneReadPoseTimed(playerid,speed,ms);
    SendClientMessage(playerid,COLOR_INFO,"Savana | Poz deneme: %d ms, %.1f hiz. Tam kare secimi native API'de yok.",ms,speed);
    return 1;
}
stock PhoneFitCommand(playerid,const cmdtext[])
{
    if(!strcmp(cmdtext,"/telefonayariptal",true))
    {
        if(PhoneFitEditing(playerid)||gPhoneFitMenu[playerid])
        {PhoneFitCancel(playerid);return PhoneFitNotice(playerid,"Iptal edildi. Kayit degismedi.");}
        return PhoneFitNotice(playerid,"Acik telefon duzenlemesi yok.");
    }
    if(PhoneFitPreviewCommand(playerid,cmdtext))return 1;
    if(!strcmp(cmdtext,"/telefonpoz",true,11)&&(cmdtext[11]==EOS||cmdtext[11]==' '))
    {
        if(AdminLevel(playerid)!=ADMIN_OWNER||!PhoneFitContext(playerid)||AccessoryEditing(playerid)||gPhoneFitOwner!=INVALID_PLAYER_ID)return PhoneFitNotice(playerid,"Once editoru kapat ve uygun durumda tekrar dene.");
        if(cmdtext[11]==EOS){SendClientMessage(playerid,COLOR_INFO,"Savana | Mevcut poz suresi: %d ms. /telefonpoz 300-3600 veya 0 (varsayilan). Ardindan /telefonayar.",gPhoneReadMs);return 1;}
        new start=12;while(cmdtext[start]==' ')start++;
        if(!cmdtext[start]||strlen(cmdtext[start])>4)return PhoneFitNotice(playerid,"Kullanim: /telefonpoz [0 veya 300-3600 ms]");
        for(new i=start;cmdtext[i];i++)if(cmdtext[i]<'0'||cmdtext[i]>'9')return PhoneFitNotice(playerid,"Gecersiz sure.");
        new ms=strval(cmdtext[start]),query[160];
        if(ms!=0&&(ms<300||ms>3600))return PhoneFitNotice(playerid,"Sure 300-3600 ms olmali.");
        if(!InvSQL("START TRANSACTION"))return PhoneFitNotice(playerid,"Veritabani mesgul.");
        mysql_format(gDB,query,sizeof query,"UPDATE phone_pose_settings SET read_ms=%d WHERE id=1",ms);
        if(!InvSQL(query)||!AdminAudit(playerid,playerid,"phone_pose_time",ms,0)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return PhoneFitNotice(playerid,"Sure kaydedilemedi.");}
        gPhoneReadMs=ms;return PhoneFitNotice(playerid,"Sure kaydedildi. /telefonayar ile pozu test et.");
    }
    if(strcmp(cmdtext,"/telefonayar",true))return 0;
    if(AdminLevel(playerid)!=ADMIN_OWNER)return PhoneFitNotice(playerid,"Bu komut yalnizca ust duzey yetkililere ozel.");
    if(!PhoneFitContext(playerid)||AccessoryEditing(playerid))return PhoneFitNotice(playerid,"Once acik islemleri bitir ve yaya iken dene.");
    if(gPhoneFitOwner!=INVALID_PLAYER_ID)return PhoneFitNotice(playerid,"Baska bir yetkili telefon ayari yapiyor.");
    gPhoneFitMenu[playerid]=1;gPhoneFitMenuGen[playerid]=gGeneration[playerid];
    if(!ShowPlayerDialog(playerid,PHONE_FIT_MENU,DIALOG_STYLE_LIST,"Savana | Telefon ayari","Telefona bakma\nTelefonla konusma\nBakma ayarini sifirla\nKonusma ayarini sifirla\nIki ayari da sifirla","Sec","Iptal"))gPhoneFitMenu[playerid]=0;
    return 1;
}
stock PhoneFitDialog(playerid,dialogid,response,listitem)
{
    if(dialogid!=PHONE_FIT_MENU&&dialogid!=PHONE_FIT_CONFIRM)return 0;
    new choice=gPhoneFitMenu[playerid],generation=gPhoneFitMenuGen[playerid];
    gPhoneFitMenu[playerid]=0;gPhoneFitMenuGen[playerid]=0;
    if(!response||!choice||generation!=gGeneration[playerid]||AdminLevel(playerid)!=ADMIN_OWNER||!PhoneFitContext(playerid)||AccessoryEditing(playerid))return 1;
    if(dialogid==PHONE_FIT_MENU&&choice==1)
    {
        if(listitem>=0&&listitem<=1)return PhoneFitBegin(playerid,listitem);
        if(listitem>=2&&listitem<=4)
        {
            gPhoneFitMenu[playerid]=listitem;gPhoneFitMenuGen[playerid]=gGeneration[playerid];
            if(!ShowPlayerDialog(playerid,PHONE_FIT_CONFIRM,DIALOG_STYLE_MSGBOX,"Savana | Onay","Secilen global telefon ayari varsayilana donsun mu? Tum oyuncular etkilenir.","Onayla","Vazgec"))gPhoneFitMenu[playerid]=0;
        }
    }
    else if(dialogid==PHONE_FIT_CONFIRM&&choice>=2&&choice<=4)return PhoneFitResetDefaults(playerid,choice-2);
    return 1;
}
stock PhoneFitEdited(playerid,EDIT_RESPONSE:response,index,modelid,boneid,
    Float:fOffsetX,Float:fOffsetY,Float:fOffsetZ,Float:fRotX,Float:fRotY,Float:fRotZ,Float:fScaleX,Float:fScaleY,Float:fScaleZ)
{
    if(!PhoneFitEditing(playerid)||!gPhoneFitNativeOpen[playerid]||response==EDIT_RESPONSE_UPDATE)return 1;
    if(response!=EDIT_RESPONSE_FINAL)
    {
        PhoneFitCancel(playerid,false);return PhoneFitNotice(playerid,"Iptal edildi. Kayit degismedi.");
    }
    new pose=gPhoneFit[playerid][PF_POSE]-1;
    new Float:v[9];v[0]=fOffsetX;v[1]=fOffsetY;v[2]=fOffsetZ;v[3]=fRotX;v[4]=fRotY;v[5]=fRotZ;v[6]=fScaleX;v[7]=fScaleY;v[8]=fScaleZ;
    new bool:ok=index==PHONE_ANIM_SLOT&&modelid==gPhoneFit[playerid][PF_MODEL]&&boneid==PhonePropBone(pose!=0)&&gPhoneFitAttached[playerid]
        && IsPlayerAttachedObjectSlotUsed(playerid,PHONE_ANIM_SLOT)&&PhoneFitStillValid(playerid)&&PhoneFitSave(playerid,pose,v);
    PhoneFitCancel(playerid,false);
    if(!ok)return PhoneFitNotice(playerid,"Ayar kaydedilemedi. Onceki ayar korundu.");
    PhoneFitRefresh(pose);
    return PhoneFitNotice(playerid,"Kaydedildi. Yeni ayar tum oyuncular icin aktif.");
}

