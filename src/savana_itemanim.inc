// Cosmetic actions start only after the authoritative inventory transaction commits.
#define ITEM_ANIM_SLOT (9)
new gItemAnimTimer[MAX_PLAYERS], gItemAnimSerial[MAX_PLAYERS], bool:gItemAnimAttached[MAX_PLAYERS], bool:gItemAnimDrink[MAX_PLAYERS];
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
        if (gItemAnimDrink[playerid] && GetPlayerSpecialAction(playerid) == SPECIAL_ACTION_DRINK_SPRUNK) SetPlayerSpecialAction(playerid,SPECIAL_ACTION_NONE);
        if (hadAnim && clearAnim && !gItemAnimDrink[playerid] && GetPlayerState(playerid) == PLAYER_STATE_ONFOOT) ClearAnimations(playerid,SYNC_ALL);
    }
    gItemAnimAttached[playerid] = false;
    gItemAnimDrink[playerid] = false;
}
stock ItemAnimPreload(playerid)
{
    ApplyAnimation(playerid,"FOOD","null",4.1,false,false,false,false,0);
    ApplyAnimation(playerid,"BD_FIRE","null",4.1,false,false,false,false,0);
    ApplyAnimation(playerid,"CASINO","null",4.1,false,false,false,false,0);
}
stock ItemAnimPlay(playerid,action,item)
{
    if (!CharacterReady(playerid) || GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return 0;
    ItemAnimStop(playerid,true);
    new duration = 2500, model = -1;
    if (action == 1)
    {
        switch (item)
        {
            case 0: { duration = 4500; gItemAnimDrink[playerid] = SetPlayerSpecialAction(playerid,SPECIAL_ACTION_DRINK_SPRUNK); if (!gItemAnimDrink[playerid]) return 0; }
            case 1: { duration = 2500; model = 2703; ApplyAnimation(playerid,"FOOD","EAT_Burger",4.1,false,false,false,false,duration,SYNC_ALL); }
            case 2: { duration = 3000; ApplyAnimation(playerid,"BD_FIRE","wash_up",4.1,false,false,false,false,duration,SYNC_ALL); }
        }
    }
    else return 0;
    // Reserve slot 9 only if free; never overwrite an unrelated attachment.
    if (model > 0 && !IsPlayerAttachedObjectSlotUsed(playerid,ITEM_ANIM_SLOT))
    {
        gItemAnimAttached[playerid] = SetPlayerAttachedObject(playerid,ITEM_ANIM_SLOT,model,6,0.08,0.02,0.0,0.0,0.0,0.0);
    }
    gItemAnimSerial[playerid]++;
    gItemAnimTimer[playerid] = SetTimerEx("ItemAnimFinish",duration,false,"iii",playerid,gGeneration[playerid],gItemAnimSerial[playerid]);
    if (!gItemAnimTimer[playerid]) { ItemAnimStop(playerid,true);return 0; }
    return 1;
}
public ItemAnimFinish(playerid,generation,serial)
{
    if (!SessionMatches(playerid,generation,AUTH_READY) || serial != gItemAnimSerial[playerid]) return 1;
    ItemAnimStop(playerid,true);
    return 1;
}
