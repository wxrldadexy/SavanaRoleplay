// Private rooftop stage overlooking the existing downtown Los Santos skyline.
#define SCENE_X (1482.62)
#define SCENE_Y (-1201.95)
#define SCENE_Z (86.5)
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
new gSceneActor[MAX_PLAYERS][SCENE_SLOT_COUNT]; // stored ID + 1, zero = none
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

stock Float:SceneSlotX(slot)
{
    if (slot == 1) return SCENE_X+SCENE_SPACING;
    if (slot == 2) return SCENE_X-SCENE_SPACING;
    return SCENE_X;
}
stock SceneRemoveActor(playerid, index)
{
    if (gSceneActor[playerid][index])
    {
        DestroyActor(gSceneActor[playerid][index]-1);
        gSceneActor[playerid][index] = 0;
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
    for (new i = 0; i < SCENE_SLOT_COUNT; i++) SceneRemoveActor(playerid, i);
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
    SetPlayerPos(playerid, SCENE_X, SCENE_Y+SCENE_ANCHOR_RADIUS, SCENE_Z);
    SetPlayerTime(playerid, 23, 30);
    SetPlayerCameraPos(playerid, SCENE_X, SCENE_Y+SCENE_GROUP_RADIUS, SCENE_CAM_Z);
    SetPlayerCameraLookAt(playerid, SCENE_X, SCENE_Y, SCENE_LOOK_Z);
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
    SceneTerracePanel(playerid, 0, 19377, SCENE_X, SCENE_Y-0.8, SCENE_Z-1.0, 90.0, 0.0, 0xFFC5C0B9);
    SceneTerracePanel(playerid, 1, 19377, SCENE_X, SCENE_Y+8.8, SCENE_Z-1.0, 90.0, 0.0, 0xFFC5C0B9);
    // Sink the standard 3.5m wall models under the deck; only the low parapet is visible.
    SceneTerracePanel(playerid, 2, 19450, SCENE_X, SCENE_Y-4.85, SCENE_Z-2.0, 0.0, 90.0, 0xFF9E9B94);
    SceneTerracePanel(playerid, 3, 19450, SCENE_X-4.81, SCENE_Y-0.03, SCENE_Z-2.0, 0.0, 0.0, 0xFF9E9B94);
    SceneTerracePanel(playerid, 4, 19450, SCENE_X+4.81, SCENE_Y-0.03, SCENE_Z-2.0, 0.0, 0.0, 0xFF9E9B94);
    // Low shrubs and lights stay off the character and camera axes.
    SceneTerraceProp(playerid, 5, 638, SCENE_X-4.0, SCENE_Y-3.0, SCENE_Z-0.25, 0.0);
    SceneTerraceProp(playerid, 6, 638, SCENE_X+4.0, SCENE_Y-3.0, SCENE_Z-0.25, 0.0);
    SceneTerraceProp(playerid, 7, 1215, SCENE_X-3.2, SCENE_Y-3.2, SCENE_Z-0.35, 0.0);
    SceneTerraceProp(playerid, 8, 1215, SCENE_X+3.2, SCENE_Y-3.2, SCENE_Z-0.35, 0.0);
    return 1;
}
stock ScenePrepare(playerid)
{
    if (gSceneStarted[playerid]) return 1;
    SetPlayerVirtualWorld(playerid, SCENE_WORLD_BASE + playerid);
    SetPlayerInterior(playerid, SCENE_INTERIOR);
    // Exterior engine world with a fully private rooftop stage.
    SetPlayerPos(playerid, SCENE_X, SCENE_Y+SCENE_ANCHOR_RADIUS, SCENE_Z);
    SetPlayerTime(playerid, 23, 30);
    SceneTerraceBuild(playerid);
    new Float:x = SCENE_X, Float:y = SCENE_Y+SCENE_GROUP_RADIUS, Float:z = SCENE_CAM_Z;
    SetPlayerCameraPos(playerid, x, y, z);
    SetPlayerCameraLookAt(playerid, SCENE_X, SCENE_Y, SCENE_LOOK_Z);
    gSceneFrom[playerid][0] = x;
    gSceneFrom[playerid][1] = y;
    gSceneFrom[playerid][2] = z;
    gSceneTo[playerid][0] = x;
    gSceneTo[playerid][1] = y;
    gSceneTo[playerid][2] = z;
    gSceneLookFrom[playerid][0] = SCENE_X;
    gSceneLookFrom[playerid][1] = SCENE_Y;
    gSceneLookFrom[playerid][2] = SCENE_LOOK_Z;
    gSceneLookTo[playerid][0] = SCENE_X;
    gSceneLookTo[playerid][1] = SCENE_Y;
    gSceneLookTo[playerid][2] = SCENE_LOOK_Z;
    gSceneDuration[playerid] = 0;
    gSceneStarted[playerid] = true;
    gSceneCheckTimer[playerid] = SetTimerEx("SceneCheck", 1800, false, "iii", playerid, gGeneration[playerid], 0);
    return 1;
}
stock SceneReport(playerid)
{
    new created, streamed;
    for (new i = 0; i < SCENE_SLOT_COUNT; i++)
    {
        if (!gSceneActor[playerid][i]) continue;
        created++;
        new actorid = gSceneActor[playerid][i]-1;
        new bool:visible = IsActorStreamedIn(actorid, playerid);
        if (visible) streamed++;
        new Float:ax, Float:ay, Float:az;
        GetActorPos(actorid, ax, ay, az);
        printf("[SAVANA][ACTOR] player=%d slot=%d id=%d skin=%d world=%d streamed=%d pos=%.1f,%.1f,%.1f",
            playerid, i+1, actorid, gSceneSkin[playerid][i], GetActorVirtualWorld(actorid), visible, ax, ay, az);
    }
    new Float:x, Float:y, Float:z, Float:px, Float:py, Float:pz;
    GetPlayerCameraPos(playerid, x, y, z);
    GetPlayerPos(playerid, px, py, pz);
    printf("[SAVANA][SCENE] player=%d world=%d interior=%d state=%d actors=%d streamed=%d camera=%.1f,%.1f,%.1f playerpos=%.1f,%.1f,%.1f",
        playerid, GetPlayerVirtualWorld(playerid), GetPlayerInterior(playerid), _:GetPlayerState(playerid), created, streamed, x, y, z, px, py, pz);
    return created-streamed;
}
public SceneCheck(playerid, generation, attempt)
{
    if (!SessionMatches(playerid, generation, AUTH_READY) || !gSceneStarted[playerid]) return 1;
    gSceneCheckTimer[playerid] = 0;
    if (SceneReport(playerid) > 0 && attempt < 2)
    {
        // Bounded retries for spectator streaming; never loop indefinitely.
        SetPlayerVirtualWorld(playerid, SCENE_WORLD_BASE + playerid);
        SetPlayerInterior(playerid, SCENE_INTERIOR);
        SetPlayerPos(playerid, SCENE_X, SCENE_Y+SCENE_ANCHOR_RADIUS, SCENE_Z);
        SetPlayerCameraPos(playerid, gSceneTo[playerid][0], gSceneTo[playerid][1], gSceneTo[playerid][2]);
        SetPlayerCameraLookAt(playerid, gSceneLookTo[playerid][0], gSceneLookTo[playerid][1], gSceneLookTo[playerid][2]);
        gSceneDuration[playerid] = 0;
        gSceneCheckTimer[playerid] = SetTimerEx("SceneCheck", 1800, false, "iii", playerid, generation, attempt+1);
    }
    return 1;
}
stock SceneApplyPose(playerid, index)
{
    if (!gSceneActor[playerid][index]) return 1;
    if (gScenePose[playerid][index])
        ApplyActorAnimation(gSceneActor[playerid][index]-1, "PED", "IDLE_chat", 4.1, true, false, false, false, 0);
    else
        ApplyActorAnimation(gSceneActor[playerid][index]-1, "PED", "IDLE_stance", 4.1, true, false, false, false, 0);
    return 1;
}
public SceneIdle(playerid, generation)
{
    if (!SessionMatches(playerid, generation, AUTH_READY)) return 1;
    for (new i = 0; i < SCENE_SLOT_COUNT; i++)
    {
        if (!gSceneActor[playerid][i]) continue;
        // Animate the chosen actor; in overview each has an alternating idle pose.
        if (gSceneSlot[playerid] > 0 && gSceneSlot[playerid] != i+1)
            gScenePose[playerid][i] = false;
        else gScenePose[playerid][i] = !gScenePose[playerid][i];
        SceneApplyPose(playerid, i);
    }
    return 1;
}
stock SceneStreamIn(actorid, forplayerid)
{
    if (!SessionReady(forplayerid)) return 1;
    for (new i = 0; i < SCENE_SLOT_COUNT; i++)
        if (gSceneActor[forplayerid][i] == actorid+1) SceneApplyPose(forplayerid, i);
    return 1;
}
stock SceneEnsureActor(playerid, index, model)
{
    if (index < 0 || index >= SCENE_SLOT_COUNT) return 0;
    if (model < 0)
    {
        SceneRemoveActor(playerid, index);
        return 0;
    }
    if (!gSceneActor[playerid][index])
    {
        new actorid = CreateActor(model, SceneSlotX(index+1), SCENE_Y, SCENE_Z, 0.0);
        if (actorid == INVALID_ACTOR_ID) return 0;
        gSceneActor[playerid][index] = actorid+1;
        gSceneSkin[playerid][index] = model;
        gScenePose[playerid][index] = (index == 1);
        SetActorVirtualWorld(actorid, SCENE_WORLD_BASE + playerid);
        SetActorInvulnerable(actorid, true);
        SceneApplyPose(playerid, index);
        if (!gSceneIdleTimer[playerid])
            gSceneIdleTimer[playerid] = SetTimerEx("SceneIdle", 4200, true, "ii", playerid, gGeneration[playerid]);
    }
    else if (gSceneSkin[playerid][index] != model)
    {
        SetActorSkin(gSceneActor[playerid][index]-1, model);
        gSceneSkin[playerid][index] = model;
        gScenePose[playerid][index] = false;
        SceneApplyPose(playerid, index);
    }
    return 1;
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
    new Float:targetX = SceneSlotX(slot);
    new Float:x = targetX+radius*floatsin(angle, degrees);
    new Float:y = SCENE_Y+radius*floatcos(angle, degrees);
    gSceneTo[playerid][0] = x;
    gSceneTo[playerid][1] = y;
    gSceneTo[playerid][2] = SCENE_CAM_Z;
    gSceneLookTo[playerid][0] = targetX;
    gSceneLookTo[playerid][1] = SCENE_Y;
    gSceneLookTo[playerid][2] = SCENE_LOOK_Z;
    gSceneAngle[playerid] = angle;
    gSceneSlot[playerid] = slot;
    gSceneDuration[playerid] = duration;
    gSceneStartTick[playerid] = GetTickCount();
    InterpolateCameraPos(playerid, from[0], from[1], from[2], x, y, SCENE_CAM_Z, duration, CAMERA_MOVE);
    InterpolateCameraLookAt(playerid, look[0], look[1], look[2], targetX, SCENE_Y, SCENE_LOOK_Z, duration, CAMERA_MOVE);
    return 1;
}
stock ScenePresentPair(playerid, model1, model2, focusSlot)
{
    ScenePrepare(playerid);
    // Updating one slot does not destroy, replace, or move the other.
    new first = SceneEnsureActor(playerid, 0, model1);
    new second = SceneEnsureActor(playerid, 1, model2);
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
