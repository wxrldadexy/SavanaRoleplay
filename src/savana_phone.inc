// v0.11.1: RP phone. Authoritative handset, permanent line, private SMS and wallet transfers.
#define PHONE_MODE (9)
#define PHONE_PRICE (250)
#define PHONE_LINE_PRICE (100)
#define PHONE_FIRST (1000000)
#define PHONE_ANIM_SLOT (8)
#define PHONE_MODEL (18868)
#define PHONE_CUSTOM_MODEL (-20120)
#define PHONE_CUSTOM_CALL_MODEL (-20121)
#define PHONE_NUMBER_TRIES (32)
#define PHONE_LAST (9999999)
new gPhoneRevision[MAX_PLAYERS],gPhoneLastAction[MAX_PLAYERS],gPhoneLastRead[MAX_PLAYERS],gPhoneCloseTimer[MAX_PLAYERS];
forward PhoneCloseTimeout(playerid,generation,browserid);
new bool:gPhoneHeld[MAX_PLAYERS],bool:gPhoneAttached[MAX_PLAYERS];
new bool:gPhoneCustomEnabled,bool:gPhoneCallCustomEnabled,bool:gPhoneCustomReady[MAX_PLAYERS];

// Server-wide pose transforms, loaded once at startup. The two custom meshes
// retain their approved baked angles; these are hand-bone attachment values.
new const Float:gPhonePropDefaults[2][9] = {
    {0.075,0.025,0.0,0.0,90.0,90.0,1.0,1.0,1.0},
    {0.075,0.025,0.0,0.0,90.0,270.0,1.0,1.0,1.0}
};
new Float:gPhonePropValues[2][9];

// The package builds the original handset from scripts/build_phone.py.
// Do not advertise custom artwork when the files are absent.
stock PhonePropStart(){
    if(fexist("phone_prop.enabled"))
    {
        gPhoneCustomEnabled=AddSimpleModel(-1,PHONE_MODEL,PHONE_CUSTOM_MODEL,"mobilephone4.dff","mobilephone4.txd");
        gPhoneCallCustomEnabled=AddSimpleModel(-1,PHONE_MODEL,PHONE_CUSTOM_CALL_MODEL,"mobilephone4_call.dff","mobilephone4.txd");
    }
    printf("[SAVANA][PHONE] custom prop=%d call prop=%d fallback=%d",_:gPhoneCustomEnabled,_:gPhoneCallCustomEnabled,PHONE_MODEL);
    return 1;
}
stock PhonePropAvailable(playerid,bool:atEar=false){
    return gPhoneCustomReady[playerid]&&(atEar?gPhoneCallCustomEnabled:gPhoneCustomEnabled);
}
// Reading uses the left hand in the approved watch-check animation.
// Calls keep the right-hand bone and walking-compatible native action.
stock PhonePropBone(bool:atEar)
{
    return atEar ? 6 : 5;
}
new gPhoneReadMs;
new Float:gPhoneReadSpeed=4.1;
stock bool:PhoneReadPoseTimed(playerid,Float:speed,ms)
{
    // Native freeze holds the end frame, not an arbitrary frame seek.
    return ApplyAnimation(playerid,"CLOTHES","CLO_Pose_Watch",speed,false,false,false,true,ms,SYNC_ALL);
}
stock bool:PhoneReadPose(playerid)
{
    return PhoneReadPoseTimed(playerid,gPhoneReadSpeed,gPhoneReadMs);
}
stock bool:PhonePropSet(playerid,bool:atEar=false,bool:forceStock=false)
{
    new pose=atEar?1:0;
    new bool:custom=!forceStock&&PhonePropAvailable(playerid,atEar)!=0;
    new model=custom?(atEar ? PHONE_CUSTOM_CALL_MODEL : PHONE_CUSTOM_MODEL):PHONE_MODEL;
    // Stock fallback has its original 90-degree Z baseline in both poses.
    // Apply the same saved delta without swapping its local model orientation.
    new Float:turn=gPhonePropValues[pose][5];
    if(!custom&&atEar)turn-=180.0;
    if(turn<-360.0)turn+=360.0;
    return SetPlayerAttachedObject(playerid,PHONE_ANIM_SLOT,model,PhonePropBone(atEar),
        gPhonePropValues[pose][0],gPhonePropValues[pose][1],gPhonePropValues[pose][2],
        gPhonePropValues[pose][3],gPhonePropValues[pose][4],turn,
        gPhonePropValues[pose][6],gPhonePropValues[pose][7],gPhonePropValues[pose][8]);
}
stock bool:PhonePropAttach(playerid,bool:atEar=false)
{
    if(IsPlayerAttachedObjectSlotUsed(playerid,PHONE_ANIM_SLOT))return false;
    if(PhonePropSet(playerid,atEar))return true;
    // Preserve the original fallback orientation and saved global deltas.
    return PhonePropSet(playerid,atEar,true);
}

stock PhoneShopState(playerid,&owned,&number)
{
    new query[320],id=gCharId[playerid];
    mysql_format(gDB,query,sizeof query,"SELECT COALESCE((SELECT quantity FROM character_inventory WHERE character_id=%d AND item_id=4),0) AS qty,COALESCE((SELECT number FROM phone_profiles WHERE character_id=%d),0) AS num",id,id);
    new Cache:r=mysql_query(gDB,query);
    new bool:ok=r!=MYSQL_INVALID_CACHE && mysql_errno(gDB)==0 && cache_num_rows()==1;
    if(ok){cache_get_value_name_int(0,"qty",owned);cache_get_value_name_int(0,"num",number);}
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    return ok ? 1 : 0;
}
stock PhoneSeed(playerid)
{
    new query[128];mysql_format(gDB,query,sizeof query,"INSERT IGNORE INTO phone_profiles(character_id) VALUES(%d)",gCharId[playerid]);
    return InvSQL(query) ? 1 : 0;
}
// Request-local only. A profile without its inventory handset cannot authorize an action.
enum E_PHONE_PROFILE { PH_NUMBER, PH_SILENT, PH_POWERED, PH_THEME, PH_WALLPAPER, PH_UNREAD, PH_AIRPLANE, PH_AVATAR }
stock bool:PhoneProfile(charid,profile[E_PHONE_PROFILE],bool:countUnread)
{
    new query[512];
    mysql_format(gDB,query,sizeof query,"SELECT COALESCE(p.number,0) AS num,p.silent,p.powered,p.theme,p.wallpaper,p.airplane,p.avatar,%s AS unread_count FROM phone_profiles p JOIN character_inventory i ON i.character_id=p.character_id AND i.item_id=4 AND i.quantity>0 WHERE p.character_id=%d",
        countUnread ? "(SELECT COUNT(*) FROM phone_messages WHERE receiver_id=p.character_id AND read_at=0)" : "0",charid);
    new Cache:r=mysql_query(gDB,query);
    new bool:ok=r!=MYSQL_INVALID_CACHE && mysql_errno(gDB)==0 && cache_num_rows()==1;
    if(ok)
    {
        cache_get_value_name_int(0,"num",profile[PH_NUMBER]);
        cache_get_value_name_int(0,"silent",profile[PH_SILENT]);
        cache_get_value_name_int(0,"powered",profile[PH_POWERED]);
        cache_get_value_name_int(0,"theme",profile[PH_THEME]);
        cache_get_value_name_int(0,"wallpaper",profile[PH_WALLPAPER]);
        cache_get_value_name_int(0,"unread_count",profile[PH_UNREAD]);
        cache_get_value_name_int(0,"airplane",profile[PH_AIRPLANE]);cache_get_value_name_int(0,"avatar",profile[PH_AVATAR]);
    }
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    return ok;
}
stock PhoneFind(number)
{
    if(number<PHONE_FIRST || number>PHONE_LAST)return 0;
    new query[224];mysql_format(gDB,query,sizeof query,"SELECT p.character_id FROM phone_profiles p JOIN character_inventory i ON i.character_id=p.character_id AND i.item_id=4 AND i.quantity>0 WHERE p.number=%d",number);
    new Cache:r=mysql_query(gDB,query);new id;
    if(r!=MYSQL_INVALID_CACHE && mysql_errno(gDB)==0 && cache_num_rows()==1)cache_get_value_name_int(0,"character_id",id);
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    return id;
}
stock PhoneOnline(charid)
{
    if(charid<=0)return INVALID_PLAYER_ID;
    for(new i,limit=PlayerSlotLimit();i<limit;i++)
        if(gCharId[i]==charid && IsPlayerConnected(i) && CharacterReady(i))return i;
    return INVALID_PLAYER_ID;
}
// The unique DB index is authoritative; duplicate candidates affect zero rows.
// This runs inside the same purchase transaction as the wallet and business update.
stock PhoneAssignNumber(playerid)
{
    new query[192];
    for(new attempt;attempt<PHONE_NUMBER_TRIES;attempt++)
    {
        new candidate=PHONE_FIRST+random(PHONE_LAST-PHONE_FIRST+1);
        mysql_format(gDB,query,sizeof query,"UPDATE IGNORE phone_profiles SET number=%d WHERE character_id=%d AND number IS NULL",candidate,gCharId[playerid]);
        new Cache:r=mysql_query(gDB,query);
        new err=mysql_errno(gDB),affected=0;
        if(err==0)affected=cache_affected_rows();
        if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
        if(err!=0)return 0;
        if(affected==1)return candidate;
    }
    return 0;
}
stock PhoneShopBuy(playerid,product,payment,revision)
{
    if(!MarketValid(playerid))return MarketClose(playerid);
    if(revision!=gMarketRevision[playerid] || (product!=1 && product!=2) || payment<0 || payment>1)return MarketNotice(playerid,"Gecersiz telefon islemi.");
    gMarketRevision[playerid]++;
    if(!InvSQL("START TRANSACTION"))return MarketNotice(playerid,"Veritabani mesgul.");
    new biz=gMarketBiz[playerid],owner,till,sale,cash,bank,owned,number,cost=product==1?PHONE_PRICE:PHONE_LINE_PRICE;
    if(!MarketBusiness(biz,owner,till,sale,true) || owner!=0 || !MarketWallet(playerid,cash,bank) || !InvSeedSync(playerid) || !InvReadRows(playerid,true) || !PhoneShopState(playerid,owned,number))return MarketAbort(playerid,"Telefon verisi okunamadi.");
    if((product==1 && owned>0) || (product==2 && (owned<=0 || number!=0 || gCharId[playerid]<=0)))
        return MarketAbort(playerid,"Telefon veya hat zaten mevcut ya da telefonunuz yok.");
    if((payment==0?cash:bank)<cost || (product==1 && InvWeight(playerid)+gInvGrams[_:INV_PHONE]>INV_CAPACITY))return MarketAbort(playerid,"Bakiye veya kapasite yetersiz.");
    if(payment==0)cash-=cost;else bank-=cost;
    if(!MarketWriteWallet(playerid,cash,bank) || !PhoneSeed(playerid))return MarketAbort(playerid,"Odeme basarisiz.");
    if(product==1)
    {
        if(!InvAdjust(playerid,_:INV_PHONE,1))return MarketAbort(playerid,"Telefon eklenemedi.");
    }
    else
    {
        if(!PhoneAssignNumber(playerid))return MarketAbort(playerid,"Hat etkinlestirilemedi. Tekrar deneyin.");
    }
    if(!GovernmentPost(playerid,cost,product==1?"phone":"phone_line",biz) || !InvSQL("COMMIT"))return MarketAbort(playerid,"Telefon islemi tamamlanamadi.");
    MarketWalletHUD(playerid,cash,bank);MarketSnapshot(playerid);
    return MarketNotice(playerid,product==1?"Telefon satin alindi.":"Hat telefona tanimlandi.");
}
stock PhoneValid(playerid)
{
    return (InvCanOpenPersonal(playerid) && gInvState[playerid]==INV_CLOSED && gBankReady[playerid] && gBankPhase[playerid]==BANK_CLOSED && !gVehicleMode[playerid] && !gMarketBiz[playerid] && !gItemAnimTimer[playerid]) ? 1 : 0;
}
new gPhoneCameraTimer[MAX_PLAYERS],gPhoneCameraMode[MAX_PLAYERS],gPhoneCameraZoom[MAX_PLAYERS],gPhoneCameraMoveTick[MAX_PLAYERS];
new Float:gPhoneCameraYaw[MAX_PLAYERS],Float:gPhoneCameraHeight[MAX_PLAYERS];
new bool:gPhoneCameraKeysMode[MAX_PLAYERS];
new Float:gPhoneCameraAnchor[MAX_PLAYERS][4];
stock PhoneCameraPose(playerid)
{
    new Float:x,Float:y,Float:z,Float:a;GetPlayerPos(playerid,x,y,z);GetPlayerFacingAngle(playerid,a);
    if(gPhoneCameraKeysMode[playerid]){x=gPhoneCameraAnchor[playerid][0];y=gPhoneCameraAnchor[playerid][1];z=gPhoneCameraAnchor[playerid][2];a=gPhoneCameraAnchor[playerid][3];}
    a+=gPhoneCameraYaw[playerid];
    new Float:dx=-floatsin(a,degrees),Float:dy=floatcos(a,degrees);
    new Float:zoom=1.8+float(gPhoneCameraZoom[playerid])*0.018,Float:h=gPhoneCameraHeight[playerid];
    if(gPhoneCameraMode[playerid])
    {
        SetPlayerCameraPos(playerid,x+dx*zoom,y+dy*zoom,z+0.85+h);
        SetPlayerCameraLookAt(playerid,x,y,z+0.7);
    }
    else
    {
        SetPlayerCameraPos(playerid,x+dx*(zoom-0.4),y+dy*(zoom-0.4),z+0.72+h);
        SetPlayerCameraLookAt(playerid,x+dx*12.0,y+dy*12.0,z+0.72+h);
    }
    return 1;
}
stock PhoneCameraMove(playerid,direction)
{
    if(!gPhoneCamera[playerid]||gPhoneCameraTimer[playerid]||gPhoneCloseTimer[playerid]||direction<1||direction>4||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||MedicalBlocked(playerid)||LawRestricted(playerid)||TransitionActive(playerid))return 1;
    new now=GetTickCount();
    if(gPhoneCameraMoveTick[playerid]&&now-gPhoneCameraMoveTick[playerid]<85)return 1;
    gPhoneCameraMoveTick[playerid]=now;
    if(direction==1)gPhoneCameraHeight[playerid]+=0.12;
    if(direction==2)gPhoneCameraHeight[playerid]-=0.12;
    if(direction==3)gPhoneCameraYaw[playerid]-=5.0;
    if(direction==4)gPhoneCameraYaw[playerid]+=5.0;
    if(gPhoneCameraHeight[playerid]>1.4)gPhoneCameraHeight[playerid]=1.4;
    if(gPhoneCameraHeight[playerid]<-0.65)gPhoneCameraHeight[playerid]=-0.65;
    if(gPhoneCameraYaw[playerid]>180.0)gPhoneCameraYaw[playerid]-=360.0;
    if(gPhoneCameraYaw[playerid]<-180.0)gPhoneCameraYaw[playerid]+=360.0;
    return PhoneCameraPose(playerid);
}
stock PhoneCameraKeyboard(playerid,bool:enabled)
{
    if(!gPhoneCamera[playerid]||gPhoneCameraTimer[playerid]||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||MedicalBlocked(playerid)||LawRestricted(playerid)||TransitionActive(playerid))return 1;
    if(enabled&&!gPhoneCameraKeysMode[playerid])
    {
        GetPlayerPos(playerid,gPhoneCameraAnchor[playerid][0],gPhoneCameraAnchor[playerid][1],gPhoneCameraAnchor[playerid][2]);
        GetPlayerFacingAngle(playerid,gPhoneCameraAnchor[playerid][3]);
        SetPlayerArmedWeapon(playerid,WEAPON_FIST);ClearAnimations(playerid,SYNC_ALL);
    }
    if(!enabled&&gPhoneCameraKeysMode[playerid])
    {
        SetPlayerPos(playerid,gPhoneCameraAnchor[playerid][0],gPhoneCameraAnchor[playerid][1],gPhoneCameraAnchor[playerid][2]);
        SetPlayerFacingAngle(playerid,gPhoneCameraAnchor[playerid][3]);
    }
    gPhoneCameraKeysMode[playerid]=enabled;
    TogglePlayerControllable(playerid,enabled);
    CEF_FocusBrowser(playerid,gCefBrowser[playerid],!enabled);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:camerakeys",CEF_INT(enabled?1:0));
    PhoneCameraPose(playerid);return 1;
}
stock PhoneCameraHud(playerid,bool:visible)
{
    if(!IsPlayerConnected(playerid)||!CEF_PlayerHasPlugin(playerid))return 1;
    CEF_ToggleHudComponent(playerid,HUD_COMPONENT_ALL,visible);
    if(visible&&gHudPage[playerid])HudNative(playerid,false);
    if(gHudPage[playerid])HudModalState(playerid,true);
    return 1;
}
forward PhoneCameraRestore(playerid,generation,browserid);
stock PhoneCameraEnd(playerid)
{
    if(gPhoneCameraTimer[playerid])KillTimer(gPhoneCameraTimer[playerid]);gPhoneCameraTimer[playerid]=0;
    if(gPhoneCamera[playerid]&&IsPlayerConnected(playerid))
    {
        if(gPhoneCameraKeysMode[playerid]){SetPlayerPos(playerid,gPhoneCameraAnchor[playerid][0],gPhoneCameraAnchor[playerid][1],gPhoneCameraAnchor[playerid][2]);SetPlayerFacingAngle(playerid,gPhoneCameraAnchor[playerid][3]);}
        gPhoneCameraKeysMode[playerid]=false;gPhoneCamera[playerid]=false;PhoneCameraHud(playerid,true);SetCameraBehindPlayer(playerid);
        if(!MedicalBlocked(playerid)&&!LawRestricted(playerid)&&!TransitionActive(playerid)&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT)TogglePlayerControllable(playerid,true);
    }
    gPhoneCameraKeysMode[playerid]=false;gPhoneCamera[playerid]=false;gPhoneCameraYaw[playerid]=0.0;gPhoneCameraHeight[playerid]=0.0;gPhoneCameraMoveTick[playerid]=0;return 1;
}
public PhoneCameraRestore(playerid,generation,browserid)
{
    gPhoneCameraTimer[playerid]=0;
    if(!SessionMatches(playerid,generation,AUTH_READY)||gCefMode[playerid]!=PHONE_MODE||gCefBrowser[playerid]!=browserid)return 1;
    CEF_FocusBrowser(playerid,browserid,true);
    CEF_EmitEvent(playerid,browserid,"savana:camerarestore",CEF_INT(1));return 1;
}
stock PhoneCameraAction(playerid,action,mode,angle)
{
    if(action==64)return PhoneCameraKeyboard(playerid,mode!=0);
    if(action==57){PhoneCameraEnd(playerid);CEF_FocusBrowser(playerid,gCefBrowser[playerid],true);return PhoneSnapshot(playerid);}
    if(GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||MedicalBlocked(playerid)||LawRestricted(playerid)||TransitionActive(playerid))return PhoneNotice(playerid,"Kamera icin yaya ve uygun durumda olmalisin.");
    if(action==58)
    {
        if(!gPhoneCamera[playerid]||gPhoneCameraTimer[playerid]||mode<0||mode>1)return PhoneNotice(playerid,"Once kadraji ayarla.");
        new seconds=mode?4:8;
        gPhoneCameraTimer[playerid]=SetTimerEx("PhoneCameraRestore",seconds*1000,false,"iii",playerid,gGeneration[playerid],gCefBrowser[playerid]);
        if(!gPhoneCameraTimer[playerid]){PhoneCameraEnd(playerid);return PhoneNotice(playerid,"Kamera hazirlanamadi.");}
        CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:cameracapture",CEF_INT(seconds));
        if(!mode)CEF_FocusBrowser(playerid,gCefBrowser[playerid],false);else PlayerPlaySound(playerid,1132,0.0,0.0,0.0);return 1;
    }
    if(action!=56||mode<0||mode>1||angle< -60||angle>60||gPhoneCameraTimer[playerid])return PhoneNotice(playerid,"Gecersiz kamera ayari.");
    if(!gPhoneCamera[playerid]||gPhoneCameraMode[playerid]!=mode)
    {
        gPhoneCameraYaw[playerid]=0.0;gPhoneCameraHeight[playerid]=0.0;gPhoneCameraMoveTick[playerid]=0;
    }
    if(!gPhoneCamera[playerid]){
        if(gPhoneAttached[playerid])RemovePlayerAttachedObject(playerid,PHONE_ANIM_SLOT);
        if(gPhoneHeld[playerid])ClearAnimations(playerid,SYNC_ALL);
        gPhoneHeld[playerid]=false;gPhoneAttached[playerid]=false;
        gPhoneCamera[playerid]=true;PhoneCameraHud(playerid,false);TogglePlayerControllable(playerid,false);
    }
    gPhoneCameraMode[playerid]=mode;gPhoneCameraZoom[playerid]=angle;PhoneCameraPose(playerid);
    CEF_FocusBrowser(playerid,gCefBrowser[playerid],true);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:cameraready",CEF_INT(1));return 1;
}
stock PhoneRelease(playerid)
{
    PhoneMediaRelease(playerid);
    if(gPhoneCloseTimer[playerid])KillTimer(gPhoneCloseTimer[playerid]);
    gPhoneCloseTimer[playerid]=0;
    PhoneCameraEnd(playerid);
    if(IsPlayerConnected(playerid))
    {
        if(gPhoneAttached[playerid])RemovePlayerAttachedObject(playerid,PHONE_ANIM_SLOT);
        if(gPhoneHeld[playerid] && GetPlayerState(playerid)==PLAYER_STATE_ONFOOT)ClearAnimations(playerid,SYNC_ALL);
    }
    gPhoneHeld[playerid]=false;gPhoneAttached[playerid]=false;gPhoneRevision[playerid]++;
    return 1;
}
stock PhoneReset(playerid)
{
    PhoneRelease(playerid);gPhoneLastAction[playerid]=0;gPhoneLastRead[playerid]=0;return 1;
}
// Forced medical/session/vehicle closes still use SavanaCefClose immediately.
stock PhoneCloseAnimated(playerid)
{
    if(gCefMode[playerid]!=PHONE_MODE)return 1;
    if(!gCefPage[playerid]||!CEF_PlayerHasPlugin(playerid))return SavanaCefClose(playerid);
    if(gPhoneCloseTimer[playerid])return 1;
    gPhoneCloseTimer[playerid]=SetTimerEx("PhoneCloseTimeout",450,false,"iii",playerid,gGeneration[playerid],gCefBrowser[playerid]);
    if(!gPhoneCloseTimer[playerid])return SavanaCefClose(playerid);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:phoneclosing",CEF_INT(1));
    return 1;
}
public PhoneCloseTimeout(playerid,generation,browserid)
{
    if(!SessionMatches(playerid,generation,AUTH_READY)||gCefMode[playerid]!=PHONE_MODE||gCefBrowser[playerid]!=browserid)return 1;
    gPhoneCloseTimer[playerid]=0;
    return SavanaCefClose(playerid);
}
stock PhoneOpen(playerid)
{
    if(!InvCanOpenPersonal(playerid))return 1;
    if(gCefMode[playerid]==PHONE_MODE)return PhoneCloseAnimated(playerid);
    if((gCefOpen[playerid] && gCefMode[playerid]!=1)||gMarketBiz[playerid]||gVehicleMode[playerid]||gBankPhase[playerid]!=BANK_CLOSED||!gBankReady[playerid]||gItemAnimTimer[playerid]||
        (gInvState[playerid]!=INV_CLOSED && gInvState[playerid]!=INV_OPEN))return InvNotice(playerid,"Once mevcut islemi tamamla.");
    new owned,number;
    if(!PhoneShopState(playerid,owned,number)||owned<=0)return InvNotice(playerid,"Telefonun yok. Devlet marketinden satin al.");
    if(!PhoneSeed(playerid))return InvNotice(playerid,"Telefon verisi hazirlanamadi.");
    if(gInvState[playerid]==INV_OPEN)InvClose(playerid);
    return SavanaCefOpenMode(playerid,PHONE_MODE);
}
stock PhoneCommand(playerid,const cmdtext[])
{
    if(strcmp(cmdtext,"/t",true) && strcmp(cmdtext,"/telefon",true))return 0;
    return PhoneOpen(playerid);
}
stock PhoneUnread(charid)
{
    new query[160];mysql_format(gDB,query,sizeof query,"SELECT COUNT(*) AS total FROM phone_messages WHERE receiver_id=%d AND read_at=0",charid);
    new Cache:r=mysql_query(gDB,query);new count;
    if(r!=MYSQL_INVALID_CACHE && mysql_errno(gDB)==0 && cache_num_rows()==1)cache_get_value_name_int(0,"total",count);
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    return count;
}
#define PHONE_PHOTO_LIMIT (1800)
stock bool:PhonePhotoValid(const photo[])
{
    new len=strlen(photo);
    if(!len)return true;
    if(len<32||len>PHONE_PHOTO_LIMIT||len%4||strfind(photo,"/9j/",false)!=0)return false;
    for(new i;i<len;i++)
    {
        new c=photo[i];
        if(c=='='&&i>=len-2)continue;
        if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='+'||c=='/')continue;
        return false;
    }
    return true;
}
#include <savana_phone_media>
stock PhoneReadPhoto(charid,photo[],size)
{
    new q[160];mysql_format(gDB,q,sizeof q,"SELECT profile_photo FROM phone_profiles WHERE character_id=%d",charid);
    new Cache:r=mysql_query(gDB,q);photo[0]=EOS;
    if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1)cache_get_value_name(0,"profile_photo",photo,size);
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(!PhonePhotoValid(photo))photo[0]=EOS;
    return 1;
}
stock PhoneSendProfile(playerid,const profile[E_PHONE_PROFILE])
{
    if(!gPhoneCamera[playerid] && GetPlayerState(playerid)==PLAYER_STATE_ONFOOT && CallMode(playerid)!=3 && !gPhoneHeld[playerid] && GetPlayerSpecialAction(playerid)==SPECIAL_ACTION_NONE)
    {
        // Reading and the native editor share precisely the same pose.
        gPhoneHeld[playerid]=PhoneReadPose(playerid);
        if(gPhoneHeld[playerid] && !IsPlayerAttachedObjectSlotUsed(playerid,PHONE_ANIM_SLOT))
            gPhoneAttached[playerid]=PhonePropAttach(playerid);
    }
    new display[25];CharDisplayName(gCharName[playerid],display,sizeof display);
    gPhoneRevision[playerid]++;
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:phone",CEF_INT(profile[PH_NUMBER]),CEF_INT(profile[PH_SILENT]),CEF_INT(profile[PH_POWERED]),
        CEF_INT(profile[PH_THEME]),CEF_INT(profile[PH_WALLPAPER]),CEF_INT(gBankBalance[playerid]),CEF_INT(profile[PH_UNREAD]),CEF_INT(gPhoneRevision[playerid]),CEF_INT(profile[PH_AIRPLANE]),CEF_INT(profile[PH_AVATAR]),CEF_STR(display));
    new photo[PHONE_PHOTO_LIMIT+1];PhoneReadPhoto(gCharId[playerid],photo,sizeof photo);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:profilephoto",CEF_STR(photo));
    CallEmit(playerid);
    return 1;
}
stock PhoneSnapshot(playerid)
{
    new profile[E_PHONE_PROFILE];
    if(!PhoneValid(playerid)||!PhoneProfile(gCharId[playerid],profile,true))return SavanaCefClose(playerid);
    return PhoneSendProfile(playerid,profile);
}
stock PhoneNotice(playerid,const message[])
{
    SavanaCefNotice(playerid,message);return 1;
}
stock bool:PhoneHex(const value[],maxlen)
{
    new len=strlen(value);
    if(!len || len>maxlen || len%2)return false;
    for(new i;i<len;i++)if(!((value[i]>='0'&&value[i]<='9')||(value[i]>='a'&&value[i]<='f')))return false;
    return true;
}
// Only called synchronously from PhoneAction after the handset, line and power checks.
stock PhoneList(playerid,kind,a,b,unread,peer=0)
{
    new query[1024],id=gCharId[playerid];
    if(kind==1)mysql_format(gDB,query,sizeof query,"SELECT number,name_hex,favorite FROM phone_contacts WHERE owner_id=%d ORDER BY number LIMIT 100",id);
    else if(kind==2)mysql_format(gDB,query,sizeof query,"SELECT m.id,m.sender_id,m.receiver_id,m.body_hex,m.created_at,m.read_at,p.number FROM phone_messages m JOIN (SELECT peer,MAX(last_id) AS last_id FROM (SELECT receiver_id AS peer,MAX(id) AS last_id FROM phone_messages WHERE sender_id=%d GROUP BY receiver_id UNION ALL SELECT sender_id AS peer,MAX(id) AS last_id FROM phone_messages WHERE receiver_id=%d GROUP BY sender_id) grouped GROUP BY peer ORDER BY last_id DESC LIMIT 50) latest ON latest.last_id=m.id JOIN phone_profiles p ON p.character_id=latest.peer ORDER BY m.id DESC",id,id);
    else if(kind==3)
    {
        if(!peer)peer=PhoneFind(a);
        if(!peer || peer==id || b<0)return PhoneNotice(playerid,"Numara gecersiz.");
        mysql_format(gDB,query,sizeof query,"UPDATE phone_messages SET read_at=%d WHERE receiver_id=%d AND sender_id=%d AND read_at=0",gettime(),id,peer);
        if(!InvSQL(query))return PhoneNotice(playerid,"Mesajlar okunamadi.");
        mysql_format(gDB,query,sizeof query,"SELECT id,sender_id,receiver_id,body_hex,created_at,read_at,image_b64,(LENGTH(image_hd)>0) AS hd,(location_x IS NOT NULL) AS has_location,location_x,location_y FROM phone_messages WHERE ((sender_id=%d AND receiver_id=%d) OR (sender_id=%d AND receiver_id=%d)) AND (%d=0 OR id<%d) ORDER BY id DESC LIMIT 50",id,peer,peer,id,b,b);
    }
    else if(kind==7)mysql_format(gDB,query,sizeof query,"SELECT bank_delta,bank_after,UNIX_TIMESTAMP(created_at) AS stamp FROM wallet_transactions WHERE character_id=%d AND bank_delta<>0 ORDER BY id DESC LIMIT 30",id);
    else return 1;
    new Cache:r=mysql_query(gDB,query);
    if(r==MYSQL_INVALID_CACHE || mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return PhoneNotice(playerid,"Veri okunamadi.");}
    new rows=cache_num_rows(),browserid=gCefBrowser[playerid];CEF_EmitEvent(playerid,browserid,"savana:phlist",CEF_INT(kind),CEF_INT(a),CEF_INT(b),CEF_INT(rows));
    for(new i;i<rows;i++)
    {
        if(kind==1)
        {
            new n,favorite,hex[257];cache_get_value_name_int(i,"number",n);cache_get_value_name_int(i,"favorite",favorite);cache_get_value_name(i,"name_hex",hex,sizeof hex);
            CEF_EmitEvent(playerid,browserid,"savana:phcontact",CEF_INT(n),CEF_STR(hex),CEF_INT(favorite));
        }
        else if(kind==7)
        {
            new delta,after,stamp;cache_get_value_name_int(i,"bank_delta",delta);cache_get_value_name_int(i,"bank_after",after);cache_get_value_name_int(i,"stamp",stamp);
            CEF_EmitEvent(playerid,browserid,"savana:phbank",CEF_INT(delta),CEF_INT(after),CEF_INT(stamp));
        }
        else
        {
            new mid,sender,stamp,readAt,peerNumber=a,hex[1281];
            cache_get_value_name_int(i,"id",mid);cache_get_value_name_int(i,"sender_id",sender);cache_get_value_name_int(i,"created_at",stamp);cache_get_value_name_int(i,"read_at",readAt);cache_get_value_name(i,"body_hex",hex,sizeof hex);
            if(kind==2)cache_get_value_name_int(i,"number",peerNumber);
            new image[PHONE_PHOTO_LIMIT+1],hasLocation,hd,zone[40];
            if(kind==3){
                cache_get_value_name(i,"image_b64",image,sizeof image);
                if(!PhonePhotoValid(image))image[0]=EOS;
                cache_get_value_name_int(i,"has_location",hasLocation);cache_get_value_name_int(i,"hd",hd);
                if(hasLocation){new Float:x,Float:y;cache_get_value_name_float(i,"location_x",x);cache_get_value_name_float(i,"location_y",y);AddressZone(x,y,zone,sizeof zone);}
            }
            CEF_EmitEvent(playerid,browserid,"savana:phmessage",CEF_INT(kind),CEF_INT(mid),CEF_INT(peerNumber),CEF_INT(sender==id?1:0),CEF_INT(stamp),CEF_INT(readAt),CEF_STR(hex),CEF_STR(image),CEF_INT(hasLocation),CEF_INT(hd),CEF_STR(zone));
        }
    }
    cache_delete(r);
    // Opening a conversation changes the count. All other lists use the same request's count.
    if(kind==3)unread=PhoneUnread(id);
    CEF_EmitEvent(playerid,browserid,"savana:phlistend",CEF_INT(kind),CEF_INT(unread));
    return 1;
}
new gPhoneToneUntil[MAX_PLAYERS];
stock PhoneSoundNear(playerid,sound)
{
    new Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
    new world=GetPlayerVirtualWorld(playerid),interior=GetPlayerInterior(playerid),now=GetTickCount();
    for(new i,limit=PlayerSlotLimit();i<limit;i++)
    {
        if(!IsPlayerConnected(i)||!CharacterReady(i)||IsPlayerNPC(i)||GetPlayerVirtualWorld(i)!=world||GetPlayerInterior(i)!=interior||!IsPlayerInRangeOfPoint(i,10.0,x,y,z))continue;
        if(gPhoneToneUntil[i]&&now-gPhoneToneUntil[i]<750)continue;
        gPhoneToneUntil[i]=now;
        if(gHudPage[i]&&CEF_PlayerHasPlugin(i))
        {
            new volume=100-floatround(GetPlayerDistanceFromPoint(i,x,y,z)*9.5);
            if(volume<5)volume=5;
            CEF_EmitEvent(i,gHudBrowser[i],"savana:phonesound",CEF_INT(playerid),CEF_INT(sound==1052?1:2),CEF_INT(volume));
        }
        else PlayerPlaySound(i,sound,x,y,z);
    }
    return 1;
}
stock PhoneRingStop(playerid)
{
    for(new i,limit=PlayerSlotLimit();i<limit;i++)
        if(IsPlayerConnected(i)&&gHudPage[i]&&CEF_PlayerHasPlugin(i))
            CEF_EmitEvent(i,gHudBrowser[i],"savana:phoneringstop",CEF_INT(playerid));
    return 1;
}
stock PhoneVibrate(playerid,silent)
{
    if(CallMode(playerid)!=2)SetPlayerChatBubble(playerid,"* Telefonu titredi.",0x92D39AFF,15.0,3000);
    if(!silent)PhoneSoundNear(playerid,1058);
    return 1;
}
// The passive HUD never focuses a CEF browser, opens the handset, or changes a pose.
stock PhonePeekNotify(playerid,kind,const sender[],const textHex[],attachment=0,const aliasHex[]="")
{
    if(!CharacterReady(playerid)||gCefOpen[playerid]||gPhoneHeld[playerid]||gPhoneAttached[playerid]||CallMode(playerid)!=0||!gHudPage[playerid]||!CEF_PlayerHasPlugin(playerid))return 1;
    CEF_EmitEvent(playerid,gHudBrowser[playerid],"savana:phonepeek",CEF_INT(kind),CEF_STR(sender),CEF_STR(textHex),CEF_INT(attachment),CEF_STR(aliasHex));
    return 1;
}
stock PhoneAlert(charid,bool:money=false,senderNumber=0,playerid=INVALID_PLAYER_ID,const bodyHex[]="",attachment=0,transferAmount=0)
{
    if(playerid==INVALID_PLAYER_ID)playerid=PhoneOnline(charid);
    if(playerid==INVALID_PLAYER_ID || gCharId[playerid]!=charid)return 1;
    new profile[E_PHONE_PROFILE];
    new bool:visible=gCefMode[playerid]==PHONE_MODE && gCefPage[playerid];
    if(!PhoneProfile(charid,profile,visible)||!profile[PH_NUMBER]||!profile[PH_POWERED]||profile[PH_AIRPLANE])return 1;
    if(!money||transferAmount>0)PhoneVibrate(playerid,profile[PH_SILENT]);
    if(money&&transferAmount>0&&!visible){new amountText[24];format(amountText,sizeof amountText,"$%d",transferAmount);PhonePeekNotify(playerid,4,amountText,"");}
    if(!profile[PH_SILENT])SendClientMessage(playerid,COLOR_INFO,money?"Savana Mobil | Banka hesabiniza transfer geldi.":"Savana Mobil | Yeni SMS aldiniz.");
    if(!money&&!visible&&!gCefOpen[playerid]&&gHudPage[playerid])
    {
        new sender[16],aliasHex[257],query[192];format(sender,sizeof sender,"%d",senderNumber);
        mysql_format(gDB,query,sizeof query,"SELECT name_hex FROM phone_contacts WHERE owner_id=%d AND number=%d LIMIT 1",charid,senderNumber);
        new Cache:r=mysql_query(gDB,query);
        if(r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1)
        {
            cache_get_value_name(0,"name_hex",aliasHex,sizeof aliasHex);
            if(!PhoneHex(aliasHex,256))aliasHex[0]=EOS;
        }
        if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
        PhonePeekNotify(playerid,1,sender,bodyHex,attachment,aliasHex);
    }
    if(visible)
    {
        CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:phalert",CEF_INT(profile[PH_UNREAD]),CEF_INT(_:money),CEF_INT(gBankBalance[playerid]),CEF_INT(profile[PH_SILENT]),CEF_INT(senderNumber),CEF_INT(transferAmount));
    }
    return 1;
}
// other is the server-resolved character ID from PhoneFind, never a CEF-supplied ID.
stock PhoneTransfer(playerid,other,amount)
{
    new id=gCharId[playerid];
    if(!other || other==id || amount<=0 || amount>BANK_MAX)return PhoneNotice(playerid,"Gecersiz numara veya tutar.");
    new online=PhoneOnline(other);
    if(online!=INVALID_PLAYER_ID && (gBankPhase[online]==BANK_LOADING||gBankPhase[online]==BANK_WRITING))return PhoneNotice(playerid,"Alicinin banka islemi devam ediyor.");
    if(!InvSQL("START TRANSACTION"))return PhoneNotice(playerid,"Veritabani mesgul.");
    new query[384];mysql_format(gDB,query,sizeof query,"SELECT character_id,cash,bank FROM character_wallets WHERE character_id IN (%d,%d) ORDER BY character_id FOR UPDATE",id,other);
    new Cache:r=mysql_query(gDB,query);new cash,bank,otherCash,otherBank;
    new bool:ok=r!=MYSQL_INVALID_CACHE && mysql_errno(gDB)==0 && cache_num_rows()==2;
    if(ok)for(new i;i<2;i++)
    {
        new who;cache_get_value_name_int(i,"character_id",who);
        if(who==id){cache_get_value_name_int(i,"cash",cash);cache_get_value_name_int(i,"bank",bank);}
        else if(who==other){cache_get_value_name_int(i,"cash",otherCash);cache_get_value_name_int(i,"bank",otherBank);}
        else ok=false;
    }
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(!ok || bank<amount || otherBank>BANK_MAX-amount){InvSQL("ROLLBACK");return PhoneNotice(playerid,"Bakiye veya hesap limiti yetersiz.");}
    mysql_format(gDB,query,sizeof query,"UPDATE character_wallets SET bank=bank-%d WHERE character_id=%d AND bank>=%d",amount,id,amount);
    ok=InvSQL(query,1);
    mysql_format(gDB,query,sizeof query,"UPDATE character_wallets SET bank=bank+%d WHERE character_id=%d AND bank<=%d",amount,other,BANK_MAX-amount);
    if(ok)ok=InvSQL(query,1);
    mysql_format(gDB,query,sizeof query,"INSERT INTO phone_transfers(sender_id,receiver_id,amount,created_at) VALUES(%d,%d,%d,%d)",id,other,amount,gettime());
    if(!ok || !InvSQL(query,1) || !InvSQL("COMMIT")){InvSQL("ROLLBACK");return PhoneNotice(playerid,"Transfer tamamlanamadi.");}
    MarketWalletHUD(playerid,cash,bank-amount);
    if(online!=INVALID_PLAYER_ID && gBankReady[online]){MarketWalletHUD(online,otherCash,otherBank+amount);if(gBankPhase[online]==BANK_MENU)SavanaCefBankSnapshot(online);}
    if(online!=INVALID_PLAYER_ID)PhoneAlert(other,true,0,online,"",0,amount);
    return PhoneNotice(playerid,"Transfer tamamlandi.");
}
// The long SMS query must leave the stack before snapshots and list serialization.
stock bool:PhoneStoreSms(id,peer,const hex[])
{
    new query[1700];
    mysql_format(gDB,query,sizeof query,"INSERT INTO phone_messages(sender_id,receiver_id,body_hex,created_at) VALUES(%d,%d,'%e',%d)",id,peer,hex,gettime());
    return InvSQL(query,1);
}
stock bool:PhoneStoreAttachment(playerid,peer,action,const image[])
{
    static q[PHONE_MEDIA_LIMIT+2500];new id=gCharId[playerid];
    if(action==60){
        if(!strlen(image)||!PhonePhotoValid(image))return false;
        if(gMediaCommit>=0)mysql_format(gDB,q,sizeof q,"INSERT INTO phone_messages(sender_id,receiver_id,body_hex,created_at,image_b64,image_hd) VALUES(%d,%d,'466f746fc49f726166',%d,'%e','%s')",id,peer,gettime(),image,gMediaData[gMediaCommit]);
        else mysql_format(gDB,q,sizeof q,"INSERT INTO phone_messages(sender_id,receiver_id,body_hex,created_at,image_b64) VALUES(%d,%d,'466f746fc49f726166',%d,'%e')",id,peer,gettime(),image);
    }else if(action==61){
        if(GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return false;
        new Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
        mysql_format(gDB,q,sizeof q,"INSERT INTO phone_messages(sender_id,receiver_id,body_hex,created_at,location_x,location_y,location_z) VALUES(%d,%d,'4b6f6e756d',%d,%f,%f,%f)",id,peer,gettime(),x,y,z);
    }else return false;
    return InvSQL(q,1);
}
#include <savana_phone_social>

stock PhoneAction(playerid,action,a,b,revision,const hex[])
{
    if(!PhoneValid(playerid))return SavanaCefClose(playerid);
    if(gPhoneCloseTimer[playerid])return 1;
    // Call controls target the current linked peer, not an app snapshot/revision.
    // A background list refresh must not block accepting or rejecting a ringing call.
    if(action==13||action==14)
    {
        if(!CallMode(playerid)||(action==13&&CallMode(playerid)!=2)||a!=CallNumber(playerid))return 1;
        new callProfile[E_PHONE_PROFILE];
        if(!PhoneProfile(gCharId[playerid],callProfile,false)||!callProfile[PH_POWERED]||!callProfile[PH_NUMBER]||callProfile[PH_AIRPLANE])return 1;
        return CallAction(playerid,action,a,callProfile[PH_NUMBER],callProfile[PH_SILENT]);
    }
    new tick=GetTickCount();if(gPhoneLastRead[playerid] && tick-gPhoneLastRead[playerid]<150)return PhoneNotice(playerid,"Biraz bekleyip tekrar deneyin.");
    gPhoneLastRead[playerid]=tick;
    if(revision!=gPhoneRevision[playerid]||action==10)return PhoneSnapshot(playerid);
    new profile[E_PHONE_PROFILE],id=gCharId[playerid];
    // Threads count after marking messages read. Settings re-read after the update, calls use no count.
    new bool:countUnread=(action>=1 && action<=8 && action!=3);
    if(!PhoneProfile(id,profile,countUnread))return SavanaCefClose(playerid);
    new number=profile[PH_NUMBER];
    if(action==9)
    {
        new query[256];
        if(a==1 && b>=0 && b<=1)mysql_format(gDB,query,sizeof query,"UPDATE phone_profiles SET silent=%d WHERE character_id=%d",b,id);
        else if(a==2 && b>=0 && b<=1)mysql_format(gDB,query,sizeof query,"UPDATE phone_profiles SET powered=%d WHERE character_id=%d",b,id);
        else if(a==3 && b>=0 && b<=1)mysql_format(gDB,query,sizeof query,"UPDATE phone_profiles SET theme=%d WHERE character_id=%d",b,id);
        else if(a==4 && b>=0 && b<=2)mysql_format(gDB,query,sizeof query,"UPDATE phone_profiles SET wallpaper=%d WHERE character_id=%d",b,id);
        else if(a==5 && b>=0 && b<=1)mysql_format(gDB,query,sizeof query,"UPDATE phone_profiles SET airplane=%d WHERE character_id=%d",b,id);
        
        else return PhoneNotice(playerid,"Gecersiz ayar.");
        if(!InvSQL(query))return PhoneNotice(playerid,"Ayar kaydedilemedi.");
        if((a==2&&b==0)||(a==5&&b==1)){CallFinish(playerid,4);TaxiResetPlayer(playerid);PropertyGpsReset(playerid);}
        if(a==1)CallSilentSet(playerid,b);
        return PhoneSnapshot(playerid);
    }
    if(action==59)
    {
        if(!profile[PH_POWERED]||!PhonePhotoValid(hex))return PhoneNotice(playerid,"Profil fotografi gecersiz.");
        new q[2000];mysql_format(gDB,q,sizeof q,"UPDATE phone_profiles SET profile_photo='%e' WHERE character_id=%d",hex,id);
        if(!InvSQL(q))return PhoneNotice(playerid,"Profil fotografi kaydedilemedi.");
        return PhoneSnapshot(playerid);
    }
    if((action>=56&&action<=58)||action==64){if(!profile[PH_POWERED])return PhoneNotice(playerid,"Telefon acik olmali.");return PhoneCameraAction(playerid,action,a,b);}
    if(profile[PH_AIRPLANE])return PhoneNotice(playerid,"Ucak modu acik. Ayarlardan kapatin.");
    if(action==41){if(!profile[PH_POWERED]||!number)return PhoneNotice(playerid,"Telefon hatti gerekli.");return TaxiSearch(playerid,hex);}
    if(action>=21&&action<=24){if(!profile[PH_POWERED])return PhoneNotice(playerid,"Telefon acik olmali.");return PhoneGpsAction(playerid,action,a);}
    if(action>=33&&action<=40){if(!profile[PH_POWERED])return PhoneNotice(playerid,"Telefon acik olmali.");return PhoneSaleAction(playerid,action,a,b);}
    if(action>=25&&action<=30){if(!profile[PH_POWERED])return PhoneNotice(playerid,"Telefon acik olmali.");return action<=26?PhoneBillAction(playerid,action,a):PhoneVehicleAction(playerid,action,a);}
    if(!profile[PH_POWERED] || (!number&&action!=7))return PhoneNotice(playerid,"Telefon acik ve hat aktif olmali.");
    if(action==63){
        if(a<1||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return PhoneNotice(playerid,"Konum icin dis mekanda olmalisin.");
        new q[256];mysql_format(gDB,q,sizeof q,"SELECT location_x,location_y,location_z FROM phone_messages WHERE id=%d AND (sender_id=%d OR receiver_id=%d) AND location_x IS NOT NULL",a,id,id);
        new Cache:loc=mysql_query(gDB,q);
        if(loc==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0||cache_num_rows()!=1){if(loc!=MYSQL_INVALID_CACHE)cache_delete(loc);return PhoneNotice(playerid,"Konum okunamadi.");}
        new Float:x,Float:y,Float:z;cache_get_value_name_float(0,"location_x",x);cache_get_value_name_float(0,"location_y",y);cache_get_value_name_float(0,"location_z",z);cache_delete(loc);
        if(!PropertyGpsShared(playerid,x,y,z))return PhoneNotice(playerid,"Konum isaretlenemedi.");
        return PhoneNotice(playerid,"Paylasilan konum haritada isaretlendi.");
    }
    if(action==62){
        new t=GetTickCount();if(gPhoneLastAction[playerid]&&t-gPhoneLastAction[playerid]<800)return PhoneNotice(playerid,"Biraz bekle.");
        gPhoneLastAction[playerid]=t;return SocialWritePhoto(playerid,hex);
    }
    if(action>=43&&action<=55)
    {
        if(action>=45){new t=GetTickCount();if(gPhoneLastAction[playerid]&&t-gPhoneLastAction[playerid]<800)return PhoneNotice(playerid,"Biraz bekleyip tekrar deneyin.");gPhoneLastAction[playerid]=t;}
        return SocialAction(playerid,action,a,b,hex);
    }
    if(action==42)
    {
        if(a<PHONE_FIRST||a>PHONE_LAST||b<0||b>1)return PhoneNotice(playerid,"Gecersiz favori.");
        new q[192];mysql_format(gDB,q,sizeof q,"UPDATE phone_contacts SET favorite=%d WHERE owner_id=%d AND number=%d",b,id,a);
        if(!InvSQL(q))return PhoneNotice(playerid,"Favori kaydedilemedi.");
        return PhoneList(playerid,1,0,0,PhoneUnread(id));
    }
    if(action==11)PhoneList(playerid,1,0,0,PhoneUnread(id));
    if(action>=18&&action<=20)return PhoneNotice(playerid,"Sehir ilanlari SNVNEWS tarafindan sohbette yayinlanir.");
    if((action>=15&&action<=17)||action==31||action==32)return TaxiPhoneAction(playerid,action,a,b);
    if(action>=11&&action<=14)return CallAction(playerid,action,a,number,profile[PH_SILENT]);
    if(action==2)PhoneList(playerid,1,0,0,profile[PH_UNREAD]); // Contacts first for thread aliases.
    if(action==1 || action==2 || action==3 || action==7)return PhoneList(playerid,action,a,b,profile[PH_UNREAD]);
    if(action!=4 && action!=5 && action!=6 && action!=8 && action!=60 && action!=61)return PhoneNotice(playerid,"Gecersiz islem.");
    new now=GetTickCount();if(gPhoneLastAction[playerid] && now-gPhoneLastAction[playerid]<800)return PhoneNotice(playerid,"Biraz bekleyip tekrar deneyin.");
    gPhoneLastAction[playerid]=now;gPhoneRevision[playerid]++;
    new peer=PhoneFind(a);
    if(!peer || peer==id){PhoneSendProfile(playerid,profile);return PhoneNotice(playerid,"Gecersiz telefon numarasi.");}
    if(action==4)
    {
        if(!PhoneHex(hex,256)){PhoneSendProfile(playerid,profile);return PhoneNotice(playerid,"Gecersiz kisi adi.");}
        new query[640];
        mysql_format(gDB,query,sizeof query,"INSERT INTO phone_contacts(owner_id,number,name_hex) SELECT %d,%d,'%e' FROM DUAL WHERE (SELECT COUNT(*) FROM phone_contacts WHERE owner_id=%d)<100 OR EXISTS (SELECT 1 FROM phone_contacts WHERE owner_id=%d AND number=%d) ON DUPLICATE KEY UPDATE name_hex=VALUES(name_hex)",id,a,hex,id,id,a);
        if(!InvSQL(query)){PhoneSendProfile(playerid,profile);return PhoneNotice(playerid,"Kisi kaydedilemedi.");}
    }
    else if(action==5)
    {
        new query[192];
        mysql_format(gDB,query,sizeof query,"DELETE FROM phone_contacts WHERE owner_id=%d AND number=%d",id,a);
        if(!InvSQL(query)){PhoneSendProfile(playerid,profile);return PhoneNotice(playerid,"Kisi silinemedi.");}
    }
    else if(action==6)
    {
        if(!PhoneHex(hex,1280)){PhoneSendProfile(playerid,profile);return PhoneNotice(playerid,"Gecersiz mesaj.");}
        if(!PhoneStoreSms(id,peer,hex)){PhoneSendProfile(playerid,profile);return PhoneNotice(playerid,"Mesaj gonderilemedi.");}
        PhoneAlert(peer,false,number,INVALID_PLAYER_ID,hex);
    }
    else if(action==60||action==61){
        if(!PhoneStoreAttachment(playerid,peer,action,hex)){PhoneSendProfile(playerid,profile);return PhoneNotice(playerid,"Fotograf veya konum gonderilemedi.");}
        PhoneAlert(peer,false,number,INVALID_PLAYER_ID,"",action==60?1:2);
    }
    else PhoneTransfer(playerid,peer,b);
    if((action==4 || action==5) && CallMode(playerid))CallContactLoad(playerid);
    PhoneSendProfile(playerid,profile);
    if(action==4 || action==5)return PhoneList(playerid,1,0,0,profile[PH_UNREAD]);
    if(action==6||action==60||action==61)return PhoneList(playerid,3,a,0,profile[PH_UNREAD],peer);
    return PhoneList(playerid,7,0,0,profile[PH_UNREAD]);
}


stock PhoneCameraNativeKeys(playerid)
{
    if(!gPhoneCamera[playerid]||gPhoneCameraTimer[playerid]||gCefMode[playerid]!=PHONE_MODE)return 1;
    if(gPhoneCameraKeysMode[playerid]){
        new Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
        if(floatabs(x-gPhoneCameraAnchor[playerid][0])>0.22||floatabs(y-gPhoneCameraAnchor[playerid][1])>0.22||floatabs(z-gPhoneCameraAnchor[playerid][2])>0.22){
            SetPlayerPos(playerid,gPhoneCameraAnchor[playerid][0],gPhoneCameraAnchor[playerid][1],gPhoneCameraAnchor[playerid][2]);SetPlayerFacingAngle(playerid,gPhoneCameraAnchor[playerid][3]);PhoneCameraPose(playerid);
        }
    }
    new KEY:keys,updown,leftright;
    GetPlayerKeys(playerid,keys,updown,leftright);
    if(updown<0)PhoneCameraMove(playerid,1);else if(updown>0)PhoneCameraMove(playerid,2);
    else if(leftright<0)PhoneCameraMove(playerid,3);else if(leftright>0)PhoneCameraMove(playerid,4);
    return 1;
}
