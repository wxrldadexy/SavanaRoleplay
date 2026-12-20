// Private night terrace at the previously verified control coordinates.
#define SCENE_X (1481.0)
#define SCENE_Y (-1771.0)
#define SCENE_Z (500.0)
#define SCENE_INTERIOR (0)
#define SCENE_OBJECT_COUNT (9)
#define SCENE_WORLD_BASE (1000)
#define SCENE_SLOT_COUNT (2)
#define SCENE_SPACING (1.40)
#define SCENE_GROUP_RADIUS (6.2)
#define SCENE_ANCHOR_RADIUS (9.0)
#define SCENE_CAM_RADIUS (4.35)
#define SCENE_CAM_Z (SCENE_Z+1.25)
#define SCENE_LOOK_Z (SCENE_Z+0.70)
#define SAVANA_SPAWN_X (1481.0)
#define SAVANA_SPAWN_Y (-1771.0)
#define SAVANA_SPAWN_Z (18.8)

new gSceneObjects[MAX_PLAYERS][SCENE_OBJECT_COUNT];
new gSceneCheckTimer[MAX_PLAYERS];
new gSceneNPCSerial;
new bool:gSceneControl[MAX_PLAYERS];
new gSceneNPC[MAX_PLAYERS][SCENE_SLOT_COUNT]; // stored ID + 1, zero = none
new gSceneSkin[MAX_PLAYERS][SCENE_SLOT_COUNT];
new bool:gScenePose[MAX_PLAYERS][SCENE_SLOT_COUNT];
new gSceneIdleTimer[MAX_PLAYERS], gSceneSlot[MAX_PLAYERS];
new bool:gSceneStarted[MAX_PLAYERS];
new Float:gSceneAngle[MAX_PLAYERS];
new Float:gSceneFrom[MAX_PLAYERS][3], Float:gSceneTo[MAX_PLAYERS][3];
new Float:gSceneLookFrom[MAX_PLAYERS][3], Float:gSceneLookTo[MAX_PLAYERS][3];
new gSceneStartTick[MAX_PLAYERS], gSceneDuration[MAX_PLAYERS];

forward SceneIdle(playerid, generation);
forward SceneCheck(playerid, generation, attempt);

stock Float:SceneX(playerid) { return gSceneControl[playerid] ? 1482.62 : SCENE_X; }
stock Float:SceneY(playerid) { return gSceneControl[playerid] ? -1201.95 : SCENE_Y; }
stock Float:SceneZ(playerid) { return gSceneControl[playerid] ? 86.5 : SCENE_Z; }
stock Float:SceneCamZ(playerid) { return SceneZ(playerid)+1.25; }
stock Float:SceneLookZ(playerid) { return SceneZ(playerid)+0.70; }

stock Float:SceneSlotX(playerid, slot)
{
    if (slot == 1) return SceneX(playerid)+SCENE_SPACING;
    if (slot == 2) return SceneX(playerid)-SCENE_SPACING;
    return SceneX(playerid);
}
stock SceneRemoveNPC(playerid, index)
{
    if (gSceneNPC[playerid][index])
    {
        new npcid = gSceneNPC[playerid][index]-1;
        gSceneNPC[playerid][index] = 0;
        if (NPC_IsValid(npcid)) NPC_Destroy(npcid);
    }
    gSceneSkin[playerid][index] = -1;
    gScenePose[playerid][index] = false;
}
stock SceneReset(playerid)
{
    if (gSceneCheckTimer[playerid]) KillTimer(gSceneCheckTimer[playerid]);
    gSceneCheckTimer[playerid] = 0;
    for (new i = 0; i < SCENE_OBJECT_COUNT; i++)
    {
        if (gSceneObjects[playerid][i]) DestroyPlayerObject(playerid, gSceneObjects[playerid][i]-1);
        gSceneObjects[playerid][i] = 0;
    }
    if (gSceneIdleTimer[playerid]) KillTimer(gSceneIdleTimer[playerid]);
    gSceneIdleTimer[playerid] = 0;
    for (new i = 0; i < SCENE_SLOT_COUNT; i++) SceneRemoveNPC(playerid, i);
    gSceneStarted[playerid] = false;
    gSceneSlot[playerid] = -1;
    gSceneDuration[playerid] = 0;
    gSceneAngle[playerid] = 0.0;
}
stock SceneLoginCamera(playerid)
{
    SetPlayerVirtualWorld(playerid, SCENE_WORLD_BASE + playerid);
    // Keep the client and actor streamer near the selection scene from login onward.
    SetPlayerInterior(playerid, SCENE_INTERIOR);
    SetPlayerPos(playerid, SceneX(playerid), SceneY(playerid)+SCENE_ANCHOR_RADIUS, SceneZ(playerid));
    SetPlayerTime(playerid, 23, 30);
    SetPlayerCameraPos(playerid, SceneX(playerid), SceneY(playerid)+SCENE_GROUP_RADIUS, SceneCamZ(playerid));
    SetPlayerCameraLookAt(playerid, SceneX(playerid), SceneY(playerid), SceneLookZ(playerid));
    ApplyAnimation(playerid, "PED", "null", 4.1, false, false, false, false, 0);
}
stock SceneTerracePanel(playerid, index, model, Float:x, Float:y, Float:z, Float:ry, Float:rz, colour)
{
    new obj = CreatePlayerObject(playerid, model, x, y, z, 0.0, ry, rz, 80.0);
    if (obj == INVALID_OBJECT_ID) return 0;
    gSceneObjects[playerid][index] = obj+1;
    SetPlayerObjectMaterial(playerid, obj, 0, -1, "none", "none", colour);
    return 1;
}
stock SceneTerraceProp(playerid, index, model, Float:x, Float:y, Float:z, Float:rz)
{
    new obj = CreatePlayerObject(playerid, model, x, y, z, 0.0, 0.0, rz, 80.0);
    if (obj == INVALID_OBJECT_ID) return 0;
    gSceneObjects[playerid][index] = obj+1;
    return 1;
}
stock SceneTerraceBuild(playerid)
{
    // Two private deck panels cover the entire camera path. The scenery is the actual
    // exterior world, not a skybox. No roof or tall back wall blocks the city.
    SceneTerracePanel(playerid, 0, 19377, SceneX(playerid), SceneY(playerid)-0.8, SceneZ(playerid)-1.0, 90.0, 0.0, 0xFFC5C0B9);
    SceneTerracePanel(playerid, 1, 19377, SceneX(playerid), SceneY(playerid)+8.8, SceneZ(playerid)-1.0, 90.0, 0.0, 0xFFC5C0B9);
    // Sink the standard 3.5m wall models under the deck; only the low parapet is visible.
    SceneTerracePanel(playerid, 2, 19450, SceneX(playerid), SceneY(playerid)-4.85, SceneZ(playerid)-2.0, 0.0, 90.0, 0xFF9E9B94);
    SceneTerracePanel(playerid, 3, 19450, SceneX(playerid)-4.81, SceneY(playerid)-0.03, SceneZ(playerid)-2.0, 0.0, 0.0, 0xFF9E9B94);
    SceneTerracePanel(playerid, 4, 19450, SceneX(playerid)+4.81, SceneY(playerid)-0.03, SceneZ(playerid)-2.0, 0.0, 0.0, 0xFF9E9B94);
    // Low shrubs and lights stay off the character and camera axes.
    SceneTerraceProp(playerid, 5, 638, SceneX(playerid)-4.0, SceneY(playerid)-3.0, SceneZ(playerid)-0.25, 0.0);
    SceneTerraceProp(playerid, 6, 638, SceneX(playerid)+4.0, SceneY(playerid)-3.0, SceneZ(playerid)-0.25, 0.0);
    SceneTerraceProp(playerid, 7, 1215, SceneX(playerid)-3.2, SceneY(playerid)-3.2, SceneZ(playerid)-0.35, 0.0);
    SceneTerraceProp(playerid, 8, 1215, SceneX(playerid)+3.2, SceneY(playerid)-3.2, SceneZ(playerid)-0.35, 0.0);
    return 1;
}
stock ScenePrepare(playerid)
{
    if (gSceneStarted[playerid]) return 1;
    SetPlayerVirtualWorld(playerid, SCENE_WORLD_BASE + playerid);
    SetPlayerInterior(playerid, SCENE_INTERIOR);
    // Exterior engine world with a fully private rooftop stage.
    SetPlayerPos(playerid, SceneX(playerid), SceneY(playerid)+SCENE_ANCHOR_RADIUS, SceneZ(playerid));
    SetPlayerTime(playerid, 23, 30);
    SceneTerraceBuild(playerid);
    new Float:x = SceneX(playerid), Float:y = SceneY(playerid)+SCENE_GROUP_RADIUS, Float:z = SceneCamZ(playerid);
    SetPlayerCameraPos(playerid, x, y, z);
    SetPlayerCameraLookAt(playerid, SceneX(playerid), SceneY(playerid), SceneLookZ(playerid));
    gSceneFrom[playerid][0] = x;
    gSceneFrom[playerid][1] = y;
    gSceneFrom[playerid][2] = z;
    gSceneTo[playerid][0] = x;
    gSceneTo[playerid][1] = y;
    gSceneTo[playerid][2] = z;
    gSceneLookFrom[playerid][0] = SceneX(playerid);
    gSceneLookFrom[playerid][1] = SceneY(playerid);
    gSceneLookFrom[playerid][2] = SceneLookZ(playerid);
    gSceneLookTo[playerid][0] = SceneX(playerid);
    gSceneLookTo[playerid][1] = SceneY(playerid);
    gSceneLookTo[playerid][2] = SceneLookZ(playerid);
    gSceneDuration[playerid] = 0;
    gSceneSlot[playerid] = 0;
    gSceneStarted[playerid] = true;
    gSceneCheckTimer[playerid] = SetTimerEx("SceneCheck", 1800, false, "iii", playerid, gGeneration[playerid], 0);
    return 1;
}
stock SceneReport(playerid)
{
    new created, streamed;
    for (new i = 0; i < SCENE_SLOT_COUNT; i++)
    {
        if (!gSceneNPC[playerid][i]) continue;
        new npcid = gSceneNPC[playerid][i]-1;
        if(!NPC_IsValid(npcid))continue;
        created++;
        new bool:visible = NPC_IsStreamedIn(npcid, playerid);
        if (visible) streamed++;
        new Float:ax, Float:ay, Float:az;
        NPC_GetPos(npcid, ax, ay, az);
        printf("[SAVANA][NPC] player=%d slot=%d id=%d skin=%d world=%d streamed=%d pos=%.1f,%.1f,%.1f",
            playerid, i+1, npcid, gSceneSkin[playerid][i], NPC_GetVirtualWorld(npcid), visible, ax, ay, az);
    }
    new Float:x, Float:y, Float:z, Float:px, Float:py, Float:pz;
    GetPlayerCameraPos(playerid, x, y, z);
    GetPlayerPos(playerid, px, py, pz);
    printf("[SAVANA][SCENE] player=%d world=%d interior=%d state=%d control=%d npcs=%d streamed=%d camera=%.1f,%.1f,%.1f playerpos=%.1f,%.1f,%.1f",
        playerid, GetPlayerVirtualWorld(playerid), GetPlayerInterior(playerid), _:GetPlayerState(playerid), gSceneControl[playerid], created, streamed, x, y, z, px, py, pz);
    return created-streamed;
}
public SceneCheck(playerid, generation, attempt)
{
    if (!SessionMatches(playerid, generation, AUTH_READY) || !gSceneStarted[playerid]) return 1;
    gSceneCheckTimer[playerid] = 0;
    if (SceneReport(playerid) > 0 && attempt < 2)
    {
        // Diagnostics only: never reposition the player or snap the active camera.
        gSceneCheckTimer[playerid] = SetTimerEx("SceneCheck", 1800, false, "iii", playerid, generation, attempt+1);
    }
    return 1;
}
stock SceneApplyPose(playerid, index)
{
    if (!gSceneNPC[playerid][index]||!NPC_IsValid(gSceneNPC[playerid][index]-1)) return 1;
    if (gScenePose[playerid][index])
        NPC_ApplyAnimation(gSceneNPC[playerid][index]-1, "PED", "IDLE_chat", 4.1, true, false, false, false, 0);
    else
        NPC_ApplyAnimation(gSceneNPC[playerid][index]-1, "PED", "IDLE_stance", 4.1, true, false, false, false, 0);
    return 1;
}
public SceneIdle(playerid, generation)
{
    if (!SessionMatches(playerid, generation, AUTH_READY)) return 1;
    for (new i = 0; i < SCENE_SLOT_COUNT; i++)
    {
        if (!gSceneNPC[playerid][i]) continue;
        // Animate the chosen actor; in overview each has an alternating idle pose.
        if (gSceneSlot[playerid] > 0 && gSceneSlot[playerid] != i+1)
            gScenePose[playerid][i] = false;
        else gScenePose[playerid][i] = !gScenePose[playerid][i];
        SceneApplyPose(playerid, i);
    }
    return 1;
}
// NPCs are real networked peds, not TextDraw model previews.
stock SceneNPCSpawn(npcid, model, world, Float:x, Float:y, Float:z)
{
    NPC_SetVirtualWorld(npcid, world);
    NPC_SetInterior(npcid, SCENE_INTERIOR);
    NPC_SetSkin(npcid, model);
    NPC_SetPos(npcid, x, y, z);
    if (!NPC_Spawn(npcid)) return 0;
    NPC_SetVirtualWorld(npcid, world);
    NPC_SetInterior(npcid, SCENE_INTERIOR);
    NPC_SetSkin(npcid, model);
    NPC_SetPos(npcid, x, y, z);
    NPC_SetFacingAngle(npcid, 0.0);
    NPC_SetInvulnerable(npcid, true);
    return 1;
}
stock SceneNPCSmoke()
{
    new npcid = NPC_Create("SavanaSceneProbe");
    if (npcid == INVALID_NPC_ID) return 0;
    new ready = SceneNPCSpawn(npcid, 21, 30000, SCENE_X, SCENE_Y, SCENE_Z);
    NPC_Destroy(npcid);
    // Verify immediate replacement with a fresh name, as on scene refresh.
    npcid=NPC_Create("SavanaSceneProbe2");
    if(npcid==INVALID_NPC_ID)return 0;
    new second=SceneNPCSpawn(npcid,21,30000,SCENE_X,SCENE_Y,SCENE_Z);
    NPC_Destroy(npcid);
    return (ready&&second)?1:0;
}
stock SceneEnsureNPC(playerid, index, model)
{
    if (index < 0 || index >= SCENE_SLOT_COUNT) return 0;
    if (model < 0)
    {
        SceneRemoveNPC(playerid, index);
        return 0;
    }
    if(gSceneNPC[playerid][index]&&!NPC_IsValid(gSceneNPC[playerid][index]-1))gSceneNPC[playerid][index]=0;
    if (!gSceneNPC[playerid][index])
    {
        // Native NPC disconnect is asynchronous: never reuse a just-destroyed name.
        if(++gSceneNPCSerial>=1000000000)gSceneNPCSerial=1;
        new name[24];
        format(name, sizeof name, "SVS_%d_%d_%d", playerid, index,gSceneNPCSerial);
        new npcid = NPC_Create(name);
        if (npcid == INVALID_NPC_ID)
        {
            printf("[SAVANA][NPC] creation failed player=%d slot=%d", playerid, index+1);
            return 0;
        }
        if (!SceneNPCSpawn(npcid, model, SCENE_WORLD_BASE + playerid, SceneSlotX(playerid, index+1), SceneY(playerid), SceneZ(playerid)))
        {
            printf("[SAVANA][NPC] spawn failed player=%d slot=%d", playerid, index+1);
            NPC_Destroy(npcid);
            return 0;
        }
        gSceneNPC[playerid][index] = npcid+1;
        gSceneSkin[playerid][index] = model;
        gScenePose[playerid][index] = (index == 1);
        ShowPlayerNameTagForPlayer(playerid, npcid, false);
        if (!gSceneIdleTimer[playerid])
            gSceneIdleTimer[playerid] = SetTimerEx("SceneIdle", 4200, true, "ii", playerid, gGeneration[playerid]);
    }
    else if (gSceneSkin[playerid][index] != model)
    {
        NPC_SetSkin(gSceneNPC[playerid][index]-1, model);
        gSceneSkin[playerid][index] = model;
        gScenePose[playerid][index] = false;
        SceneApplyPose(playerid, index);
    }
    return 1;
}
stock SceneRefreshUnstreamed(playerid)
{
    new refreshed;
    for(new i;i<SCENE_SLOT_COUNT;i++)
    {
        if(!gSceneNPC[playerid][i])continue;
        new npcid=gSceneNPC[playerid][i]-1,model=gSceneSkin[playerid][i];
        if(NPC_IsValid(npcid)&&NPC_IsStreamedIn(npcid,playerid))continue;
        SceneRemoveNPC(playerid,i);
        if(model>=0)SceneEnsureNPC(playerid,i,model);
        refreshed++;
    }
    return refreshed;
}
stock SceneMove(playerid, slot, Float:angle, duration, Float:radius = SCENE_CAM_RADIUS)
{
    ScenePrepare(playerid);
    // Estimate the current position AND look target so rapid slot changes do not
    // snap the camera back to a prior endpoint.
    new Float:t = 1.0;
    if (gSceneDuration[playerid] > 0)
    {
        t = float(GetTickCount()-gSceneStartTick[playerid])/float(gSceneDuration[playerid]);
        if (t < 0.0) t = 0.0;
        if (t > 1.0) t = 1.0;
    }
    new Float:from[3], Float:look[3];
    for (new i = 0; i < 3; i++)
    {
        from[i] = gSceneFrom[playerid][i]+(gSceneTo[playerid][i]-gSceneFrom[playerid][i])*t;
        look[i] = gSceneLookFrom[playerid][i]+(gSceneLookTo[playerid][i]-gSceneLookFrom[playerid][i])*t;
        gSceneFrom[playerid][i] = from[i];
        gSceneLookFrom[playerid][i] = look[i];
    }
    new Float:targetX = SceneSlotX(playerid, slot);
    new Float:x = targetX+radius*floatsin(angle, degrees);
    new Float:y = SceneY(playerid)+radius*floatcos(angle, degrees);
    gSceneTo[playerid][0] = x;
    gSceneTo[playerid][1] = y;
    gSceneTo[playerid][2] = SceneCamZ(playerid);
    gSceneLookTo[playerid][0] = targetX;
    gSceneLookTo[playerid][1] = SceneY(playerid);
    gSceneLookTo[playerid][2] = SceneLookZ(playerid);
    gSceneAngle[playerid] = angle;
    gSceneSlot[playerid] = slot;
    gSceneDuration[playerid] = duration;
    gSceneStartTick[playerid] = GetTickCount();
    InterpolateCameraPos(playerid, from[0], from[1], from[2], x, y, SceneCamZ(playerid), duration, CAMERA_MOVE);
    InterpolateCameraLookAt(playerid, look[0], look[1], look[2], targetX, SceneY(playerid), SceneLookZ(playerid), duration, CAMERA_MOVE);
    return 1;
}
stock ScenePresentPair(playerid, model1, model2, focusSlot)
{
    ScenePrepare(playerid);
    // Updating one slot does not destroy, replace, or move the other.
    new first = SceneEnsureNPC(playerid, 0, model1);
    new second = SceneEnsureNPC(playerid, 1, model2);
    if (gSceneSlot[playerid] != focusSlot)
    {
        if (focusSlot == 0) SceneMove(playerid, 0, 0.0, 950, SCENE_GROUP_RADIUS);
        else
        {
            SceneMove(playerid, focusSlot, 0.0, 1050);
            gScenePose[playerid][focusSlot-1] = true;
            SceneApplyPose(playerid, focusSlot-1);
        }
    }
    if (focusSlot == 1) return first;
    if (focusSlot == 2) return second;
    return (first || second) ? 1 : 0;
}
stock SceneOrbit(playerid, Float:delta)
{
    if (gSceneSlot[playerid] <= 0) return 1;
    new Float:angle = gSceneAngle[playerid]+delta;
    if (angle > 35.0) angle = 35.0;
    if (angle < -35.0) angle = -35.0;
    return SceneMove(playerid, gSceneSlot[playerid], angle, 650);
}
