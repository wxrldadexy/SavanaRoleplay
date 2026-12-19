// Cosmetic actions start only after the authoritative inventory transaction commits.
#define ITEM_ANIM_SLOT (9)
new gItemAnimTimer[MAX_PLAYERS], gItemAnimSerial[MAX_PLAYERS], bool:gItemAnimAttached[MAX_PLAYERS];
forward ItemAnimFinish(playerid,generation,serial);

stock ItemAnimStop(playerid,bool:clearAnim)
{
    new bool:hadAnim = gItemAnimTimer[playerid] != 0;
    if (gItemAnimTimer[playerid]) KillTimer(gItemAnimTimer[playerid]);
    gItemAnimTimer[playerid] = 0;
    gItemAnimSerial[playerid]++;
    if (IsPlayerConnected(playerid))
    {
        if (gItemAnimAttached[playerid]) RemovePlayerAttachedObject(playerid,ITEM_ANIM_SLOT);
        if (hadAnim && clearAnim && GetPlayerState(playerid) == PLAYER_STATE_ONFOOT) ClearAnimations(playerid,SYNC_ALL);
    }
    gItemAnimAttached[playerid] = false;
}
stock ItemAnimPreload(playerid)
{
    ApplyAnimation(playerid,"VENDING","null",4.1,false,false,false,false,0);
    ApplyAnimation(playerid,"FOOD","null",4.1,false,false,false,false,0);
    ApplyAnimation(playerid,"BOMBER","null",4.1,false,false,false,false,0);
    ApplyAnimation(playerid,"BD_FIRE","null",4.1,false,false,false,false,0);
}
stock ItemAnimPlay(playerid,action,item)
{
    if (!CharacterReady(playerid) || GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return 0;
    ItemAnimStop(playerid,true);
    new duration = 1200, model = -1, bone = 6;
    new Float:scale = 1.0;
    if (action == 1)
    {
        switch (item)
        {
            case 0: { duration = 2500; model = 19570; bone = 5; ApplyAnimation(playerid,"VENDING","VEND_Drink_P",4.1,false,false,false,false,duration,SYNC_ALL); }
            case 1: { duration = 2500; model = 2703; ApplyAnimation(playerid,"FOOD","EAT_Burger",4.1,false,false,false,false,duration,SYNC_ALL); }
            case 2: { duration = 3000; model = 11736; bone = 5; scale = 0.60; ApplyAnimation(playerid,"BD_FIRE","wash_up",4.1,false,false,false,false,duration,SYNC_ALL); }
        }
    }
    else if (action == 2 || action == 4)
    {
        ApplyAnimation(playerid,"BOMBER","BOM_Plant",4.1,false,false,false,false,duration,SYNC_ALL);
        if (item == 0) model = 19570;
        else if (item == 1) model = 2703;
        else if (item == 2) model = 11736;
    }
    else return 0;
    // Reserve slot 9 only if free; never overwrite an unrelated attachment.
    if (model > 0 && !IsPlayerAttachedObjectSlotUsed(playerid,ITEM_ANIM_SLOT))
    {
        gItemAnimAttached[playerid] = SetPlayerAttachedObject(playerid,ITEM_ANIM_SLOT,model,bone,0.08,0.02,0.0,0.0,0.0,0.0,scale,scale,scale);
    }
    gItemAnimSerial[playerid]++;
    gItemAnimTimer[playerid] = SetTimerEx("ItemAnimFinish",duration,false,"iii",playerid,gGeneration[playerid],gItemAnimSerial[playerid]);
    return 1;
}
public ItemAnimFinish(playerid,generation,serial)
{
    if (!SessionMatches(playerid,generation,AUTH_READY) || serial != gItemAnimSerial[playerid]) return 1;
    ItemAnimStop(playerid,true);
    return 1;
}
