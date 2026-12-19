// Persistent SQL ground rows are projected as nearby per-player objects.
// No global object pool, no object ID is accepted as an inventory pickup ID.
#define GROUND_VIEW_LIMIT (32)
#define GROUND_VIEW_RADIUS (35.0)
#define GROUND_TICK_MS (500)
#define GROUND_REFRESH_TICKS (4)
#define GROUND_PENDING_TICKS (16)
#define GROUND_IDLE_TICKS (20)
#define GROUND_EVENT_TICKS (2)
#define GROUND_MOVE_DISTANCE (2.0)
#define GROUND_REPORT_TICKS (120)

new gGroundRow[MAX_PLAYERS][GROUND_VIEW_LIMIT], gGroundObject[MAX_PLAYERS][GROUND_VIEW_LIMIT];
new gGroundSerial[MAX_PLAYERS], gGroundWorld[MAX_PLAYERS], gGroundInterior[MAX_PLAYERS];
new gGroundPending[MAX_PLAYERS], gGroundCooldown[MAX_PLAYERS], bool:gGroundActive[MAX_PLAYERS];
new gGroundIdle[MAX_PLAYERS], bool:gGroundDirty[MAX_PLAYERS], bool:gGroundUIRefresh[MAX_PLAYERS];
new Float:gGroundLastX[MAX_PLAYERS], Float:gGroundLastY[MAX_PLAYERS], Float:gGroundLastZ[MAX_PLAYERS];
new gGroundTimer, gGroundRequests, gGroundEvents, gGroundReports;
forward GroundTick();
forward GroundLoaded(playerid,generation,serial,world,interior);

stock GroundModel(item)
{
    if (item == _:INV_WATER) return 19570; // native bottle prop
    if (item == _:INV_FOOD) return 2703; // native burger/food prop
    if (item == _:INV_BANDAGE) return 11736; // medical satchel
    return -1;
}
// Visual-only foot-level calibration. Keep SQL coordinates and pickup radius unchanged.
// v0.5.3: per-prop midpoint calibration from client screenshot.
// Native prop pivots differ, and player-centre Z is not a terrain raycast.
stock Float:GroundZOffset(item)
{
    if (item == _:INV_WATER) return 0.90;
    if (item == _:INV_FOOD) return 0.95;
    if (item == _:INV_BANDAGE) return 0.98;
    return 0.90;
}
stock GroundRemoveSlot(playerid,slot)
{
    if (gGroundRow[playerid][slot] > 0)
    {
        if (IsPlayerConnected(playerid)) DestroyPlayerObject(playerid,gGroundObject[playerid][slot]);
        gGroundRow[playerid][slot] = 0;
        gGroundObject[playerid][slot] = 0;
    }
}
stock GroundReset(playerid)
{
    gGroundSerial[playerid]++;
    gGroundActive[playerid] = false;
    gGroundPending[playerid] = 0;
    gGroundCooldown[playerid] = 0;
    gGroundIdle[playerid] = 0;
    gGroundDirty[playerid] = true;
    gGroundUIRefresh[playerid] = false;
    for (new slot; slot < GROUND_VIEW_LIMIT; slot++) GroundRemoveSlot(playerid,slot);
}
stock GroundSlot(playerid,row)
{
    for (new slot; slot < GROUND_VIEW_LIMIT; slot++)
        if (gGroundRow[playerid][slot] == row) return slot;
    return -1;
}
stock GroundRequest(playerid)
{
    new Float:x,Float:y,Float:z, query[640];
    GetPlayerPos(playerid,x,y,z);
    new world = GetPlayerVirtualWorld(playerid), interior = GetPlayerInterior(playerid);
    // The index narrows by world/interior and X; the distance limits the view.
    mysql_format(gDB,query,sizeof query,"SELECT id,item_id,x,y,z FROM ground_inventory WHERE world_id=%d AND interior_id=%d AND item_id IN (1,2,3) AND quantity>0 AND x BETWEEN %.5f AND %.5f AND y BETWEEN %.5f AND %.5f AND POW(x-(%.5f),2)+POW(y-(%.5f),2)+POW(z-(%.5f),2)<=1225 ORDER BY POW(x-(%.5f),2)+POW(y-(%.5f),2)+POW(z-(%.5f),2),id LIMIT %d",world,interior,x-GROUND_VIEW_RADIUS,x+GROUND_VIEW_RADIUS,y-GROUND_VIEW_RADIUS,y+GROUND_VIEW_RADIUS,x,y,z,x,y,z,GROUND_VIEW_LIMIT);
    gGroundActive[playerid] = true;
    gGroundWorld[playerid] = world;
    gGroundInterior[playerid] = interior;
    gGroundPending[playerid] = GROUND_PENDING_TICKS;
    gGroundCooldown[playerid] = GROUND_REFRESH_TICKS;
    gGroundIdle[playerid] = GROUND_IDLE_TICKS + playerid%4;
    gGroundLastX[playerid] = x;
    gGroundLastY[playerid] = y;
    gGroundLastZ[playerid] = z;
    gGroundDirty[playerid] = false;
    gGroundRequests++;
    gGroundSerial[playerid]++;
    mysql_tquery(gDB,query,"GroundLoaded","iiiii",playerid,gGeneration[playerid],gGroundSerial[playerid],world,interior);
}
public GroundLoaded(playerid,generation,serial,world,interior)
{
    if (!SessionMatches(playerid,generation,AUTH_READY) || !CharacterReady(playerid) || !gGroundActive[playerid] || serial != gGroundSerial[playerid]) return 1;
    gGroundPending[playerid] = 0;
    if (GetPlayerVirtualWorld(playerid) != world || GetPlayerInterior(playerid) != interior)
    {
        GroundReset(playerid);
        return 1;
    }
    // A committed change during this request invalidates its snapshot.
    if (gGroundDirty[playerid]) return 1;
    new rows[GROUND_VIEW_LIMIT], items[GROUND_VIEW_LIMIT], Float:px[GROUND_VIEW_LIMIT], Float:py[GROUND_VIEW_LIMIT], Float:pz[GROUND_VIEW_LIMIT], count;
    new total = cache_num_rows();
    for (new i; i < total && count < GROUND_VIEW_LIMIT; i++)
    {
        new row, item, Float:x,Float:y,Float:z;
        cache_get_value_name_int(i,"id",row);
        cache_get_value_name_int(i,"item_id",item);
        cache_get_value_name_float(i,"x",x);
        cache_get_value_name_float(i,"y",y);
        cache_get_value_name_float(i,"z",z);
        item--;
        if (row <= 0 || !InvCanDrop(item) || !IsPlayerInRangeOfPoint(playerid,GROUND_VIEW_RADIUS,x,y,z)) continue;
        rows[count] = row;
        items[count] = item;
        px[count] = x;
        py[count] = y;
        pz[count] = z;
        count++;
    }
    // Destroy obsolete projections before allocating replacements.
    for (new slot; slot < GROUND_VIEW_LIMIT; slot++)
    {
        if (!gGroundRow[playerid][slot]) continue;
        new bool:keep;
        for (new i; i < count; i++) if (gGroundRow[playerid][slot] == rows[i]) { keep = true; break; }
        if (!keep) GroundRemoveSlot(playerid,slot);
    }
    for (new i; i < count; i++)
    {
        if (GroundSlot(playerid,rows[i]) >= 0) continue;
        new slot = GroundSlot(playerid,0), model = GroundModel(items[i]);
        if (slot < 0 || model < 0) continue;
        // SQL stores player-centre Z for the 3m pickup test; display the prop at foot level.
        new objectid = CreatePlayerObject(playerid,model,px[i],py[i],pz[i]-GroundZOffset(items[i]),0.0,0.0,0.0,GROUND_VIEW_RADIUS);
        if (objectid == INVALID_OBJECT_ID) continue;
        gGroundRow[playerid][slot] = rows[i];
        gGroundObject[playerid][slot] = objectid;
    }
    if (gGroundUIRefresh[playerid])
    {
        gGroundUIRefresh[playerid] = false;
        if (gInvState[playerid] == INV_OPEN) SavanaCefSnapshot(playerid);
    }
    return 1;
}
public GroundTick()
{
    if (!DatabaseReady()) return 1;
    new active;
    for (new playerid; playerid < MAX_PLAYERS; playerid++)
    {
        if (!IsPlayerConnected(playerid) || IsPlayerNPC(playerid) || !CharacterReady(playerid) || GetPlayerState(playerid) == PLAYER_STATE_WASTED)
        {
            if (gGroundActive[playerid]) GroundReset(playerid);
            continue;
        }
        if (gGroundActive[playerid] && (gGroundWorld[playerid] != GetPlayerVirtualWorld(playerid) || gGroundInterior[playerid] != GetPlayerInterior(playerid))) GroundReset(playerid);
        active++;
        if (gGroundIdle[playerid] > 0) gGroundIdle[playerid]--;
        if (gGroundCooldown[playerid] > 0) gGroundCooldown[playerid]--;
        if (gGroundPending[playerid] > 0)
        {
            if (--gGroundPending[playerid] > 0) continue;
            gGroundSerial[playerid]++;
            gGroundDirty[playerid] = true;
        }
        if (gGroundCooldown[playerid] > 0) continue;
        if (gGroundActive[playerid] && !gGroundDirty[playerid] && gGroundIdle[playerid] > 0 && IsPlayerInRangeOfPoint(playerid,GROUND_MOVE_DISTANCE,gGroundLastX[playerid],gGroundLastY[playerid],gGroundLastZ[playerid])) continue;
        GroundRequest(playerid);
    }
    if (++gGroundReports >= GROUND_REPORT_TICKS)
    {
        if (active || gGroundRequests) printf("[SAVANA][GROUND] 60s players=%d queries=%d change_notifications=%d",active,gGroundRequests,gGroundEvents);
        gGroundReports = 0;
        gGroundRequests = 0;
        gGroundEvents = 0;
    }
    return 1;
}
stock GroundChanged(playerid,removedRow)
{
    new Float:x,Float:y,Float:z, world = GetPlayerVirtualWorld(playerid), interior = GetPlayerInterior(playerid);
    GetPlayerPos(playerid,x,y,z);
    for (new viewer; viewer < MAX_PLAYERS; viewer++)
    {
        if (!IsPlayerConnected(viewer) || IsPlayerNPC(viewer) || !CharacterReady(viewer)) continue;
        if (removedRow > 0)
        {
            new slot = GroundSlot(viewer,removedRow);
            if (slot >= 0) GroundRemoveSlot(viewer,slot);
        }
        if (GetPlayerVirtualWorld(viewer) != world || GetPlayerInterior(viewer) != interior || !IsPlayerInRangeOfPoint(viewer,GROUND_VIEW_RADIUS+3.0,x,y,z)) continue;
        // Coalesce nearby commits; do not enqueue another query while pending.
        if (!gGroundDirty[viewer]) gGroundEvents++;
        gGroundDirty[viewer] = true;
        if (gGroundCooldown[viewer] > GROUND_EVENT_TICKS) gGroundCooldown[viewer] = GROUND_EVENT_TICKS;
        if (viewer != playerid && gInvState[viewer] == INV_OPEN && IsPlayerInRangeOfPoint(viewer,6.0,x,y,z)) gGroundUIRefresh[viewer] = true;
    }
}
stock GroundStart()
{
    if (!DatabaseReady()) return 0;
    gGroundTimer = SetTimer("GroundTick",GROUND_TICK_MS,true);
    return gGroundTimer != 0;
}
stock GroundStop()
{
    if (gGroundTimer) KillTimer(gGroundTimer);
    gGroundTimer = 0;
    for (new i; i < MAX_PLAYERS; i++) if (gGroundActive[i]) GroundReset(i);
}
