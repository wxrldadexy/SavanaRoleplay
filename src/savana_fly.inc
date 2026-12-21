// Admin-only mapping flight. Safe return to the original grounded position.
new bool:gAdminFly[MAX_PLAYERS];
new Float:gAdminFlyOrigin[MAX_PLAYERS][4],gAdminFlyTick[MAX_PLAYERS];
stock bool:AdminFlyActive(playerid){return gAdminFly[playerid];}
stock AdminFlyStop(playerid,bool:restore)
{
    if(!gAdminFly[playerid])return 1;
    gAdminFly[playerid]=false;
    if(restore&&IsPlayerConnected(playerid)&&CharacterReady(playerid)&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT)
    {
        SetPlayerVelocity(playerid,0.0,0.0,0.0);
        SetPlayerPos(playerid,gAdminFlyOrigin[playerid][0],gAdminFlyOrigin[playerid][1],gAdminFlyOrigin[playerid][2]);
        SetPlayerFacingAngle(playerid,gAdminFlyOrigin[playerid][3]);SetCameraBehindPlayer(playerid);
    }
    return 1;
}
stock AdminFlyCommand(playerid,const cmdtext[])
{
    if(strcmp(cmdtext,"/fly",true))return 0;
    if(gAdminFly[playerid]){AdminFlyStop(playerid,true);AdminAudit(playerid,playerid,"fly_off");return AdminNotice(playerid,"Fly kapatildi; baslangic konumuna donuldu.");}
    if(AdminLevel(playerid)<ADMIN_MOD||!AdminIdle(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return AdminNotice(playerid,"Yaya, uygun dis mekan ve admin yetkisi gerekli.");
    PositionCapture(playerid,true);
    if(!PositionSave(playerid)||!AdminAudit(playerid,playerid,"fly_on"))return AdminNotice(playerid,"Konum veya admin kaydi basarisiz.");
    GetPlayerPos(playerid,gAdminFlyOrigin[playerid][0],gAdminFlyOrigin[playerid][1],gAdminFlyOrigin[playerid][2]);GetPlayerFacingAngle(playerid,gAdminFlyOrigin[playerid][3]);
    gAdminFly[playerid]=true;gAdminFlyTick[playerid]=GetTickCount();
    return AdminNotice(playerid,"Fly aktif: WASD hareket, SPACE yukari, C asagi. /fly kapatir ve geri dondurur.");
}
stock AdminFlyUpdate(playerid)
{
    if(!gAdminFly[playerid])return 0;
    if(AdminLevel(playerid)<ADMIN_MOD||!AdminIdle(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0){AdminFlyStop(playerid,true);return 1;}
    new tick=GetTickCount();
    if(tick-gAdminFlyTick[playerid]<80)return 1;
    gAdminFlyTick[playerid]=tick;
    new KEY:keys,updown,leftright,Float:cx,Float:cy,Float:cz,Float:x,Float:y,Float:z;
    GetPlayerKeys(playerid,keys,updown,leftright);GetPlayerCameraFrontVector(playerid,cx,cy,cz);GetPlayerPos(playerid,x,y,z);
    if(floatabs(x)>2950.0||floatabs(y)>2950.0||z>400.0||z<-20.0){AdminFlyStop(playerid,true);return 1;}
    new Float:forwardMove=updown<0?0.45:updown>0?-0.45:0.0,Float:sideMove=leftright>0?0.45:leftright<0?-0.45:0.0;
    SetPlayerVelocity(playerid,cx*forwardMove+cy*sideMove,cy*forwardMove-cx*sideMove,(keys&KEY_SPRINT)?0.35:(keys&KEY_CROUCH)?-0.35:0.05);
    return 1;
}
