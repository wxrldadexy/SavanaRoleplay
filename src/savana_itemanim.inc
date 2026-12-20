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
    ApplyAnimation(playerid,"FOOD","null",4.1,false,false,false,false,0);
    ApplyAnimation(playerid,"BD_FIRE","null",4.1,false,false,false,false,0);
    ApplyAnimation(playerid,"VENDING","null",4.1,false,false,false,false,0);
    ApplyAnimation(playerid,"CLOTHES","null",4.1,false,false,false,false,0);
}
stock ItemAnimPlay(playerid,item)
{
    if (!CharacterReady(playerid) || GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return 0;
    AnimInterrupt(playerid,true);
    ItemAnimStop(playerid,true);
    new duration, model = -1, bone = 6;
    switch (item)
    {
        case 0: { duration = 3500; model = 2601; bone = 5; }
        case 1: { duration = 2500; model = 2703; }
        case 2: { duration = 3000; }
        default: return 0;
    }
    // Allocate cleanup first. A failed timer never leaves a prop or animation behind.
    gItemAnimSerial[playerid]++;
    gItemAnimTimer[playerid] = SetTimerEx("ItemAnimFinish",duration,false,"iii",playerid,gGeneration[playerid],gItemAnimSerial[playerid]);
    if (!gItemAnimTimer[playerid]) return 0;
    // The stock VENDING clip raises the left hand automatically; no native
    // special-action bottle, extra input, or recurring animation timer.
    new bool:played;
    switch (item)
    {
        case 0: played = ApplyAnimation(playerid,"VENDING","VEND_Drink2_P",4.1,false,false,false,false,duration,SYNC_ALL);
        case 1: played = ApplyAnimation(playerid,"FOOD","EAT_Burger",4.1,false,false,false,false,duration,SYNC_ALL);
        case 2: played = ApplyAnimation(playerid,"BD_FIRE","wash_up",4.1,false,false,false,false,duration,SYNC_ALL);
    }
    if (!played) { ItemAnimStop(playerid,false); return 0; }
    // Reserve slot 9 only if free; never overwrite an unrelated attachment.
    if (model > 0 && !IsPlayerAttachedObjectSlotUsed(playerid,ITEM_ANIM_SLOT))
    {
        if (item == 0)
            gItemAnimAttached[playerid] = SetPlayerAttachedObject(playerid,ITEM_ANIM_SLOT,model,bone,0.10,0.04,0.0,180.0,0.0,0.0,0.72,0.72,0.72);
        else
            gItemAnimAttached[playerid] = SetPlayerAttachedObject(playerid,ITEM_ANIM_SLOT,model,bone,0.08,0.02,0.0,0.0,0.0,0.0);
    }
    return 1;
}
public ItemAnimFinish(playerid,generation,serial)
{
    if (!SessionMatches(playerid,generation,AUTH_READY) || serial != gItemAnimSerial[playerid]) return 1;
    ItemAnimStop(playerid,true);
    return 1;
}
