// Remaining active-play seconds: 1 hunger point / 180s; 1 thirst point / 120s.
// No offline clock. Save bounded values periodically, on disconnect, and with item consumption.
#define NEED_HUNGER_STEP (180)
#define NEED_THIRST_STEP (120)
#define NEED_HUNGER_FULL (18000)
#define NEED_THIRST_FULL (12000)
#define NEED_FOOD_GAIN (25)
#define NEED_WATER_GAIN (30)
#define NEED_SAVE_TICKS (30)
// HUD-only breath reserve; per-second rates, no native health or movement changes.
#define NEED_BREATH_FULL (100)
#define NEED_BREATH_RUN (3)
#define NEED_BREATH_SWIM (4)
#define NEED_BREATH_DIVE (8)
#define NEED_BREATH_REGEN (7)
new bool:gNeedsReady[MAX_PLAYERS], bool:gNeedsDirty[MAX_PLAYERS];
new gNeedsCharacter[MAX_PLAYERS], gNeedsHunger[MAX_PLAYERS], gNeedsThirst[MAX_PLAYERS];
new gNeedsSaveTicks[MAX_PLAYERS], gNeedsTimer;
new gNeedsBreath[MAX_PLAYERS];
forward NeedsTick();

stock bool:NeedsActive(playerid)
{
    return gNeedsReady[playerid] && CharacterReady(playerid) && gNeedsCharacter[playerid] == gCharId[playerid];
}
stock NeedsPercent(seconds,step)
{
    return (seconds+step-1)/step;
}
stock bool:NeedsWrite(playerid, hunger, thirst)
{
    if (!DatabaseReady() || !gNeedsReady[playerid] || gNeedsCharacter[playerid] <= 0) return false;
    new query[192];
    mysql_format(gDB,query,sizeof query,"UPDATE character_needs SET hunger_seconds=%d,thirst_seconds=%d WHERE character_id=%d",hunger,thirst,gNeedsCharacter[playerid]);
    new Cache:result = mysql_query(gDB,query);
    new bool:ok = mysql_errno(gDB) == 0;
    if (result != MYSQL_INVALID_CACHE) cache_delete(result);
    return ok;
}
stock NeedsSave(playerid)
{
    if (!gNeedsReady[playerid] || !gNeedsDirty[playerid]) return 1;
    if (!NeedsWrite(playerid,gNeedsHunger[playerid],gNeedsThirst[playerid]))
    {
        printf("[SAVANA][NEEDS] save failed character=%d",gNeedsCharacter[playerid]);
        gNeedsSaveTicks[playerid] = 5;
        return 0;
    }
    gNeedsDirty[playerid] = false;
    gNeedsSaveTicks[playerid] = NEED_SAVE_TICKS;
    return 1;
}
stock NeedsReset(playerid)
{
    if (gNeedsReady[playerid]) NeedsSave(playerid);
    gNeedsReady[playerid] = false;
    gNeedsDirty[playerid] = false;
    gNeedsCharacter[playerid] = 0;
    gNeedsHunger[playerid] = 0;
    gNeedsThirst[playerid] = 0;
    gNeedsBreath[playerid] = NEED_BREATH_FULL;
    gNeedsSaveTicks[playerid] = 0;
}
stock NeedsLoad(playerid)
{
    if (!CharacterReady(playerid) || !DatabaseReady()) return 0;
    if (NeedsActive(playerid)) return 1;
    NeedsReset(playerid);
    new query[180];
    mysql_format(gDB,query,sizeof query,"INSERT IGNORE INTO character_needs(character_id) VALUES (%d)",gCharId[playerid]);
    new Cache:result = mysql_query(gDB,query);
    new bool:seeded = mysql_errno(gDB) == 0;
    if (result != MYSQL_INVALID_CACHE) cache_delete(result);
    if (!seeded) return 0;
    mysql_format(gDB,query,sizeof query,"SELECT hunger_seconds,thirst_seconds FROM character_needs WHERE character_id=%d",gCharId[playerid]);
    result = mysql_query(gDB,query);
    new bool:ok = mysql_errno(gDB) == 0 && result != MYSQL_INVALID_CACHE && cache_num_rows() == 1;
    if (ok)
    {
        cache_get_value_name_int(0,"hunger_seconds",gNeedsHunger[playerid]);
        cache_get_value_name_int(0,"thirst_seconds",gNeedsThirst[playerid]);
        ok = gNeedsHunger[playerid] >= 0 && gNeedsHunger[playerid] <= NEED_HUNGER_FULL && gNeedsThirst[playerid] >= 0 && gNeedsThirst[playerid] <= NEED_THIRST_FULL;
    }
    if (result != MYSQL_INVALID_CACHE) cache_delete(result);
    if (!ok) return 0;
    gNeedsCharacter[playerid] = gCharId[playerid];
    gNeedsReady[playerid] = true;
    gNeedsDirty[playerid] = false;
    // Spread simultaneous logins across the same 30-second save window.
    gNeedsSaveTicks[playerid] = NEED_SAVE_TICKS-(playerid%NEED_SAVE_TICKS);
    return 1;
}
stock bool:NeedsCanConsume(playerid,bool:water)
{
    if (!NeedsActive(playerid)) return false;
    // Reject use at a displayed value of 100.
    return water ? gNeedsThirst[playerid] <= NEED_THIRST_FULL-NEED_THIRST_STEP : gNeedsHunger[playerid] <= NEED_HUNGER_FULL-NEED_HUNGER_STEP;
}
stock bool:NeedsStageConsume(playerid,bool:water,&hunger,&thirst)
{
    if (!NeedsCanConsume(playerid,water)) return false;
    hunger = gNeedsHunger[playerid];
    thirst = gNeedsThirst[playerid];
    if (water)
    {
        thirst += NEED_WATER_GAIN*NEED_THIRST_STEP;
        if (thirst > NEED_THIRST_FULL) thirst = NEED_THIRST_FULL;
    }
    else
    {
        hunger += NEED_FOOD_GAIN*NEED_HUNGER_STEP;
        if (hunger > NEED_HUNGER_FULL) hunger = NEED_HUNGER_FULL;
    }
    // Called inside the same synchronous transaction as the inventory debit.
    new query[160];
    mysql_format(gDB,query,sizeof query,"SELECT character_id FROM character_needs WHERE character_id=%d FOR UPDATE",gNeedsCharacter[playerid]);
    new Cache:result = mysql_query(gDB,query);
    new bool:ok = mysql_errno(gDB) == 0 && result != MYSQL_INVALID_CACHE && cache_num_rows() == 1;
    if (result != MYSQL_INVALID_CACHE) cache_delete(result);
    return ok && NeedsWrite(playerid,hunger,thirst);
}
stock NeedsCommitConsume(playerid,hunger,thirst)
{
    // Only after successful SQL COMMIT.
    gNeedsHunger[playerid] = hunger;
    gNeedsThirst[playerid] = thirst;
    gNeedsDirty[playerid] = false;
    gNeedsSaveTicks[playerid] = NEED_SAVE_TICKS;
    HudSnapshot(playerid);
}
stock NeedsStart()
{
    if (!DatabaseReady()) return 0;
    gNeedsTimer = SetTimer("NeedsTick",1000,true);
    return gNeedsTimer != 0;
}
stock NeedsStop()
{
    if (gNeedsTimer) KillTimer(gNeedsTimer);
    gNeedsTimer = 0;
    for (new i, slotLimit = PlayerSlotLimit(); i < slotLimit; i++) if (gNeedsReady[i]) NeedsReset(i);
}
// Swimming animations include idle treading water. Never infer water from Z height:
// many bridges, interiors and low-lying streets are below the water-level coordinate.
stock NeedsBreathDelta(playerid)
{
    if (MedicalIsDown(playerid) || TransitionActive(playerid) || AdminFlyActive(playerid)) return 0;
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return NEED_BREATH_REGEN;
    new index = GetPlayerAnimationIndex(playerid);
    new library[32], anim[32];
    if (!index || !GetAnimationName(index,library,sizeof library,anim,sizeof anim)) return NEED_BREATH_REGEN;
    if (!strcmp(library,"SWIM",true) || !strcmp(anim,"SWIM_TREAD",true))
    {
        if (!strcmp(anim,"SWIM_JUMPOUT",true)) return NEED_BREATH_REGEN;
        if (!strcmp(anim,"SWIM_UNDER",true) || !strcmp(anim,"SWIM_DIVE_UNDER",true) || !strcmp(anim,"SWIM_GLIDE",true)) return -NEED_BREATH_DIVE;
        return -NEED_BREATH_SWIM;
    }
    // Check actual horizontal motion as well as the locomotion animation.
    // Pressing the sprint key while stationary does not consume breath.
    if ((strfind(anim,"RUN_",true)==0 && strfind(anim,"RUN_STOP",true)!=0) ||
        strfind(anim,"SPRINT_",true)==0 || !strcmp(anim,"SWAT_RUN",true))
    {
        new Float:vx, Float:vy, Float:vz;
        GetPlayerVelocity(playerid,vx,vy,vz);
        if (vx*vx+vy*vy > 0.0004) return -NEED_BREATH_RUN;
    }
    return NEED_BREATH_REGEN;
}
stock NeedsBreathTick(playerid)
{
    new value = gNeedsBreath[playerid] + NeedsBreathDelta(playerid);
    if (value < 0) value = 0;
    if (value > NEED_BREATH_FULL) value = NEED_BREATH_FULL;
    gNeedsBreath[playerid] = value;
}
public NeedsTick()
{
    if (!DatabaseReady()) return 1;
    for (new i, slotLimit = PlayerSlotLimit(); i < slotLimit; i++)
    {
        if (!NeedsActive(i) || !IsPlayerConnected(i) || IsPlayerNPC(i)) continue;
        new Float:hp;
        GetPlayerHealth(i,hp);
        if (hp <= 0.0 || GetPlayerState(i) == PLAYER_STATE_WASTED) continue;
        if (gNeedsHunger[i] > 0 || gNeedsThirst[i] > 0)
        {
            if (gNeedsHunger[i] > 0) gNeedsHunger[i]--;
            if (gNeedsThirst[i] > 0) gNeedsThirst[i]--;
            gNeedsDirty[i] = true;
        }
        // Keep retrying a failed write even when the last counter reaches zero.
        if (gNeedsDirty[i] && --gNeedsSaveTicks[i] <= 0) NeedsSave(i);
        NeedsBreathTick(i);
        HudTick(i,hp);
    }
    return 1;
}

