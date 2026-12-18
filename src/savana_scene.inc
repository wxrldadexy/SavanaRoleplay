// Per-player cinematic stage: no public-world actors or player spawn before auth.
#define SCENE_X (1481.0)
#define SCENE_Y (-1771.0)
#define SCENE_Z (18.8)
#define SCENE_WORLD_BASE (1000)
#define SCENE_CAM_RADIUS (4.8)
#define SCENE_CAM_Z (20.15)
#define SCENE_LOOK_Z (19.65)

new gSceneActor[MAX_PLAYERS]; // actor ID + 1; zero means no actor
new gSceneSkin[MAX_PLAYERS], gSceneSlot[MAX_PLAYERS], gSceneIdleTimer[MAX_PLAYERS];
new bool:gScenePose[MAX_PLAYERS], bool:gSceneStarted[MAX_PLAYERS];
new Float:gSceneAngle[MAX_PLAYERS];
new Float:gSceneFrom[MAX_PLAYERS][3], Float:gSceneTo[MAX_PLAYERS][3];
new gSceneStartTick[MAX_PLAYERS], gSceneDuration[MAX_PLAYERS];

forward SceneIdle(playerid, generation);

stock SceneRemoveActor(playerid)
{
    if (gSceneIdleTimer[playerid]) KillTimer(gSceneIdleTimer[playerid]);
    gSceneIdleTimer[playerid] = 0;
    if (gSceneActor[playerid])
    {
        DestroyActor(gSceneActor[playerid]-1);
        gSceneActor[playerid] = 0;
    }
    gSceneSkin[playerid] = -1;
    gScenePose[playerid] = false;
}
stock SceneReset(playerid)
{
    SceneRemoveActor(playerid);
    gSceneStarted[playerid] = false;
    gSceneSlot[playerid] = 0;
    gSceneDuration[playerid] = 0;
    gSceneAngle[playerid] = 0.0;
}
stock SceneLoginCamera(playerid)
{
    SetPlayerVirtualWorld(playerid, SCENE_WORLD_BASE + playerid);
    SetPlayerCameraPos(playerid, 1471.0, -1705.0, 30.0);
    SetPlayerCameraLookAt(playerid, SCENE_X, SCENE_Y, SCENE_LOOK_Z);
    // PED is also loaded explicitly before an actor streams to the legacy client.
    ApplyAnimation(playerid, "PED", "null", 4.1, false, false, false, false, 0);
}
stock SceneApplyPose(playerid)
{
    if (!gSceneActor[playerid]) return 1;
    if (gScenePose[playerid])
        ApplyActorAnimation(gSceneActor[playerid]-1, "PED", "IDLE_chat", 4.1, true, false, false, false, 0);
    else
        ApplyActorAnimation(gSceneActor[playerid]-1, "PED", "IDLE_stance", 4.1, true, false, false, false, 0);
    return 1;
}
public SceneIdle(playerid, generation)
{
    if (!SessionMatches(playerid, generation, AUTH_READY) || !gSceneActor[playerid]) return 1;
    gScenePose[playerid] = !gScenePose[playerid];
    return SceneApplyPose(playerid);
}
stock SceneStreamIn(actorid, forplayerid)
{
    if (SessionReady(forplayerid) && gSceneActor[forplayerid] == actorid+1)
        SceneApplyPose(forplayerid);
    return 1;
}
stock SceneEnsureActor(playerid, model)
{
    if (model < 0)
    {
        SceneRemoveActor(playerid);
        return 0;
    }
    if (!gSceneActor[playerid])
    {
        new actorid = CreateActor(model, SCENE_X, SCENE_Y, SCENE_Z, 0.0);
        if (actorid == INVALID_ACTOR_ID) return 0;
        gSceneActor[playerid] = actorid+1;
        gSceneSkin[playerid] = model;
        SetActorVirtualWorld(actorid, SCENE_WORLD_BASE + playerid);
        SetActorInvulnerable(actorid, true);
        SceneApplyPose(playerid);
        gSceneIdleTimer[playerid] = SetTimerEx("SceneIdle", 4500, true, "ii", playerid, gGeneration[playerid]);
    }
    else if (gSceneSkin[playerid] != model)
    {
        SetActorSkin(gSceneActor[playerid]-1, model);
        gSceneSkin[playerid] = model;
        gScenePose[playerid] = false;
        SceneApplyPose(playerid);
    }
    return 1;
}
stock SceneMove(playerid, Float:angle, duration, Float:radius = SCENE_CAM_RADIUS)
{
    new Float:cx, Float:cy, Float:cz;
    if (!gSceneStarted[playerid])
    {
        cx = 1471.0;
        cy = -1705.0;
        cz = 30.0;
        gSceneStarted[playerid] = true;
    }
    else
    {
        new Float:t = 1.0;
        if (gSceneDuration[playerid] > 0)
        {
            t = float(GetTickCount()-gSceneStartTick[playerid])/float(gSceneDuration[playerid]);
            if (t < 0.0) t = 0.0;
            if (t > 1.0) t = 1.0;
        }
        cx = gSceneFrom[playerid][0] + (gSceneTo[playerid][0]-gSceneFrom[playerid][0])*t;
        cy = gSceneFrom[playerid][1] + (gSceneTo[playerid][1]-gSceneFrom[playerid][1])*t;
        cz = gSceneFrom[playerid][2] + (gSceneTo[playerid][2]-gSceneFrom[playerid][2])*t;
    }
    new Float:x = SCENE_X + radius*floatsin(angle, degrees);
    new Float:y = SCENE_Y + radius*floatcos(angle, degrees);
    new Float:z = SCENE_CAM_Z;
    gSceneFrom[playerid][0] = cx;
    gSceneFrom[playerid][1] = cy;
    gSceneFrom[playerid][2] = cz;
    gSceneTo[playerid][0] = x;
    gSceneTo[playerid][1] = y;
    gSceneTo[playerid][2] = z;
    gSceneAngle[playerid] = angle;
    gSceneDuration[playerid] = duration;
    gSceneStartTick[playerid] = GetTickCount();
    InterpolateCameraPos(playerid, cx, cy, cz, x, y, z, duration, CAMERA_MOVE);
    InterpolateCameraLookAt(playerid, SCENE_X, SCENE_Y, SCENE_LOOK_Z, SCENE_X, SCENE_Y, SCENE_LOOK_Z, duration, CAMERA_MOVE);
    return 1;
}
stock ScenePresent(playerid, model, slot)
{
    new bool:first = !gSceneStarted[playerid];
    new bool:changed = gSceneSlot[playerid] != slot;
    gSceneSlot[playerid] = slot;
    new available = SceneEnsureActor(playerid, model);
    if (first || changed)
        SceneMove(playerid, slot == 1 ? -16.0 : 16.0, first ? 1900 : 750);
    return available;
}
stock SceneOrbit(playerid, Float:delta)
{
    // Keep the camera in front of the actor. The enter sequence uses the side.
    new Float:angle = gSceneAngle[playerid] + delta;
    if (angle > 55.0) angle = 55.0;
    if (angle < -55.0) angle = -55.0;
    return SceneMove(playerid, angle, 650);
}
