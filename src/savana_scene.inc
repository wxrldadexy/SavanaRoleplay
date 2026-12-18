// Two independent Actor slots in a private, indoor character-selection stage.
#define SCENE_X (1412.1472)
#define SCENE_Y (-2.2836)
#define SCENE_Z (1000.9241)
#define SCENE_INTERIOR (1)
#define SCENE_WORLD_BASE (1000)
#define SCENE_SLOT_COUNT (2)
#define SCENE_SPACING (1.15)
#define SCENE_GROUP_RADIUS (6.2)
#define SCENE_CAM_RADIUS (3.9)
#define SCENE_CAM_Z (1002.15)
#define SCENE_LOOK_Z (1001.65)
#define SAVANA_SPAWN_X (1481.0)
#define SAVANA_SPAWN_Y (-1771.0)
#define SAVANA_SPAWN_Z (18.8)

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

stock Float:SceneSlotX(slot)
{
    if (slot == 1) return SCENE_X-SCENE_SPACING;
    if (slot == 2) return SCENE_X+SCENE_SPACING;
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
    SetPlayerCameraPos(playerid, 1471.0, -1705.0, 30.0);
    SetPlayerCameraLookAt(playerid, SAVANA_SPAWN_X, SAVANA_SPAWN_Y, 19.65);
    ApplyAnimation(playerid, "PED", "null", 4.1, false, false, false, false, 0);
}
stock ScenePrepare(playerid)
{
    if (gSceneStarted[playerid]) return 1;
    SetPlayerVirtualWorld(playerid, SCENE_WORLD_BASE + playerid);
    SetPlayerInterior(playerid, SCENE_INTERIOR);
    // Move the spectator's streaming origin into the same interior as both actors.
    SetPlayerPos(playerid, SCENE_X, SCENE_Y+SCENE_GROUP_RADIUS, SCENE_Z);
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
