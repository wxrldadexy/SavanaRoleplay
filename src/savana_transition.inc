// Common, generation-guarded interior handoff.
new gEntryTimer[MAX_PLAYERS],gEntryToken[MAX_PLAYERS],gEntryUntil[MAX_PLAYERS],gEntryLabel[MAX_PLAYERS];
new bool:gEntryGhost[MAX_PLAYERS];
new Float:gEntryHealth[MAX_PLAYERS],Float:gEntryArmour[MAX_PLAYERS];
stock bool:TransitionActive(playerid){return playerid>=0&&playerid<MAX_PLAYERS&&gEntryUntil[playerid]!=0;}
stock TransitionStop(playerid,bool:restore=true)
{
    if(gEntryTimer[playerid])KillTimer(gEntryTimer[playerid]);gEntryTimer[playerid]=0;
    if(gEntryLabel[playerid])Delete3DTextLabel(Text3D:(gEntryLabel[playerid]-1));gEntryLabel[playerid]=0;
    if(!gEntryUntil[playerid])return 1;
    gEntryUntil[playerid]=0;gEntryToken[playerid]++;
    if(IsPlayerConnected(playerid))
    {
        if(gEntryGhost[playerid]&&!MedicalIsDown(playerid))TogglePlayerGhostMode(playerid,false);
        if(restore&&!MedicalBlocked(playerid)&&GetPlayerState(playerid)!=PLAYER_STATE_WASTED&&!LawRestricted(playerid))
        {
            SetPlayerHealth(playerid,gEntryHealth[playerid]);SetPlayerArmour(playerid,gEntryArmour[playerid]);
            TogglePlayerControllable(playerid,true);
        }
    }
    gEntryGhost[playerid]=false;
    return 1;
}
forward TransitionEnd(playerid,generation,token);
public TransitionEnd(playerid,generation,token)
{
    if(!IsPlayerConnected(playerid)||gGeneration[playerid]!=generation||gEntryToken[playerid]!=token)return 1;
    gEntryTimer[playerid]=0;return TransitionStop(playerid);
}
stock TransitionBegin(playerid)
{
    if(!CharacterReady(playerid)||MedicalBlocked(playerid)||TransitionActive(playerid))return 0;
    GetPlayerHealth(playerid,gEntryHealth[playerid]);GetPlayerArmour(playerid,gEntryArmour[playerid]);
    gEntryUntil[playerid]=GetTickCount()+2500;
    gEntryGhost[playerid]=!GetPlayerGhostMode(playerid)&&TogglePlayerGhostMode(playerid,true);
    TogglePlayerControllable(playerid,false);
    new Text3D:l=Create3DTextLabel("(Spawn Korumasi)",0x92D39AFF,0.0,0.0,0.0,20.0,GetPlayerVirtualWorld(playerid),true);
    if(l!=Text3D:INVALID_3DTEXT_ID){Attach3DTextLabelToPlayer(l,playerid,0.0,0.0,0.23);gEntryLabel[playerid]=_:l+1;}
    gEntryTimer[playerid]=SetTimerEx("TransitionEnd",2500,false,"iii",playerid,gGeneration[playerid],++gEntryToken[playerid]);
    if(!gEntryTimer[playerid])return TransitionStop(playerid);
    return 1;
}
stock bool:TransitionDamage(playerid,issuerid,Float:amount)
{
    if(TransitionActive(playerid))
    {
        SetPlayerHealth(playerid,gEntryHealth[playerid]);SetPlayerArmour(playerid,gEntryArmour[playerid]);return true;
    }
    if(TransitionActive(issuerid))
    {
        // The protected attacker cannot move or fire. Refund any late sync hit.
        new Float:hp;GetPlayerHealth(playerid,hp);SetPlayerHealth(playerid,(hp+amount>100.0)?100.0:hp+amount);return true;
    }
    return false;
}
