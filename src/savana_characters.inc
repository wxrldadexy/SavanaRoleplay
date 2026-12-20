// Character creation is server-authoritative; the account ID never comes from input.
#define CHAR_SLOTS (2)
#define CHAR_UI (64)
#define CHAR_FIELD_COUNT (7)
#define CHAR_COMPLETE_MASK (127)
#define UI_GOLD 0xD8B474FF
#define UI_LIGHT 0xF5E9D3FF
#define UI_MUTED 0xB9B0A3FF
#define UI_PANEL 0x181817E8
#define UI_ROW 0x302D28ED
#define UI_HOVER 0x8E7655FF
#define DIALOG_CHAR_FIELD_BASE (1120)
enum E_CHAR_PHASE { CHAR_NONE, CHAR_LOADING, CHAR_STAGE, CHAR_MENU, CHAR_FORM, CHAR_PREVIEW, CHAR_SAVING, CHAR_SELECTING, CHAR_ENTERING, CHAR_ACTIVE }
enum E_CHAR_STEP { STEP_NAME, STEP_BIRTH, STEP_GENDER, STEP_NATION, STEP_PLACE, STEP_HEIGHT, STEP_WEIGHT }
new E_CHAR_PHASE:gCharPhase[MAX_PLAYERS];
new E_CHAR_STEP:gCharStep[MAX_PLAYERS];
new gCharEnterTimer[MAX_PLAYERS], gCharStageTimer[MAX_PLAYERS];
new bool:gCharStageAnchored[MAX_PLAYERS];
new gCharDialogTimer[MAX_PLAYERS], gCharDialogId[MAX_PLAYERS];
new bool:gCharDialogBank[MAX_PLAYERS];
new gCharTimer[MAX_PLAYERS], gCharSlot[MAX_PLAYERS], gCharId[MAX_PLAYERS];
new gSlotId[MAX_PLAYERS][CHAR_SLOTS], gSlotName[MAX_PLAYERS][CHAR_SLOTS][25];
new gCharName[MAX_PLAYERS][25], gBirth[MAX_PLAYERS][11], gGender[MAX_PLAYERS];
new gNation[MAX_PLAYERS][33], gBirthplace[MAX_PLAYERS][41], gHeight[MAX_PLAYERS], gWeight[MAX_PLAYERS];
new gSlotBirth[MAX_PLAYERS][CHAR_SLOTS][11], gSlotGender[MAX_PLAYERS][CHAR_SLOTS];
new gSlotNation[MAX_PLAYERS][CHAR_SLOTS][33], gSlotPlace[MAX_PLAYERS][CHAR_SLOTS][41];
new gSlotHeight[MAX_PLAYERS][CHAR_SLOTS], gSlotWeight[MAX_PLAYERS][CHAR_SLOTS], gSlotSkin[MAX_PLAYERS][CHAR_SLOTS];
new bool:gCharFocused[MAX_PLAYERS];
new gCharMask[MAX_PLAYERS];
new const gCharFieldLabels[][] = {"Ad Soyad", "Dogum tarihi / Yas", "Cinsiyet", "Uyruk", "Dogum yeri", "Boy", "Kilo"};
new gSkinIndex[MAX_PLAYERS], gActiveSkin[MAX_PLAYERS];
new const gMaleSkins[] = {7, 15, 20, 21, 23, 24, 25, 28, 29, 46, 47, 48, 59, 60, 72, 78, 79, 101, 121, 147, 170, 188, 217, 250, 258, 259, 290};
new const gFemaleSkins[] = {9, 10, 12, 13, 31, 40, 41, 54, 55, 56, 63, 64, 69, 76, 85, 90, 91, 93, 129, 131, 150, 169, 172, 193, 211, 216, 233};
new PlayerText:gCharUI[MAX_PLAYERS][CHAR_UI];
new bool:gCharUIVisible[MAX_PLAYERS];
new gCharCursorTimer[MAX_PLAYERS];
forward CharRestoreCursor(playerid, generation);
forward CharStageReady(playerid, generation);
forward CharStageReveal(playerid, generation);
forward CharShowField(playerid, generation, dialogid);

forward CharLoaded(playerid, generation);
forward CharSaved(playerid, generation);
forward CharSelected(playerid, generation);
forward CharTimeout(playerid, generation);
forward CharEnterSide(playerid, generation);
forward CharEnterFinish(playerid, generation);

stock bool:CharacterReady(playerid)
{
    return SessionReady(playerid) && gCharPhase[playerid] == CHAR_ACTIVE && gCharId[playerid] > 0;
}
stock CharClearTimer(playerid)
{
    if (gCharTimer[playerid]) KillTimer(gCharTimer[playerid]);
    gCharTimer[playerid] = 0;
}
stock CharStopUITimers(playerid)
{
    if (gCharCursorTimer[playerid]) KillTimer(gCharCursorTimer[playerid]);
    gCharCursorTimer[playerid] = 0;
}
stock bool:CharCanSelect(playerid)
{
    return SessionReady(playerid) && gCharUIVisible[playerid] &&
        (gCharPhase[playerid] == CHAR_MENU || gCharPhase[playerid] == CHAR_PREVIEW);
}
stock CharCursorCancelled(playerid)
{
    // ESC invokes the global click callback. Explicit server-side CancelSelectTextDraw
    // also invokes it, but hidden UIs and form phases must never restore the cursor.
    if (!CharCanSelect(playerid)) return 0;
    if (gCharCursorTimer[playerid]) KillTimer(gCharCursorTimer[playerid]);
    gCharCursorTimer[playerid] = SetTimerEx("CharRestoreCursor", 220, false, "ii", playerid, gGeneration[playerid]);
    return 1;
}
public CharRestoreCursor(playerid, generation)
{
    if (!SessionMatches(playerid, generation, AUTH_READY)) return 1;
    gCharCursorTimer[playerid] = 0;
    if (CharCanSelect(playerid)) CharStartSelection(playerid);
    return 1;
}
stock CharHideUI(playerid)
{
    CharStopUITimers(playerid);
    if (!gCharUIVisible[playerid]) return 1;
    gCharUIVisible[playerid] = false;
    CancelSelectTextDraw(playerid);
    for (new i = 0; i < CHAR_UI; i++)
        if (gCharUI[playerid][i] != PlayerText:INVALID_TEXT_DRAW)
            PlayerTextDrawDestroy(playerid, gCharUI[playerid][i]);
    return 1;
}
stock CharacterReset(playerid)
{
    CharClearTimer(playerid);
    if (gCharDialogTimer[playerid]) KillTimer(gCharDialogTimer[playerid]);
    gCharDialogTimer[playerid] = 0;
    gCharDialogId[playerid] = -1;
    gCharDialogBank[playerid] = false;
    CharHideUI(playerid);
    if (gCharEnterTimer[playerid]) KillTimer(gCharEnterTimer[playerid]);
    gCharEnterTimer[playerid] = 0;
    SceneReset(playerid);
    gSceneControl[playerid] = false;
    gCharPhase[playerid] = CHAR_NONE;
    gCharId[playerid] = 0;
    gCharFocused[playerid] = false;
    if (gCharStageTimer[playerid]) KillTimer(gCharStageTimer[playerid]);
    gCharStageTimer[playerid] = 0;
    gCharStageAnchored[playerid] = false;
    gCharName[playerid][0] = EOS;
    gSlotId[playerid][0] = 0;
    gSlotId[playerid][1] = 0;
    return 1;
}
stock CharWait(playerid, E_CHAR_PHASE:phase)
{
    CharClearTimer(playerid);
    gCharPhase[playerid] = phase;
    gCharTimer[playerid] = SetTimerEx("CharTimeout", 15000, false, "ii", playerid, gGeneration[playerid]);
}
stock bool:CharMatches(playerid, generation, E_CHAR_PHASE:phase)
{
    return SessionMatches(playerid, generation, AUTH_READY) && gCharPhase[playerid] == phase;
}
public CharTimeout(playerid, generation)
{
    if (!SessionMatches(playerid, generation, AUTH_READY)) return 1;
    gCharTimer[playerid] = 0;
    if (gCharPhase[playerid] == CHAR_LOADING || gCharPhase[playerid] == CHAR_STAGE || gCharPhase[playerid] == CHAR_SAVING || gCharPhase[playerid] == CHAR_SELECTING)
        AuthClose(playerid, "Karakter veritabani yanit vermedi. Tekrar baglanin.");
    return 1;
}
stock CharRect(playerid, n, Float:x, Float:y, Float:w, Float:h, colour, bool:clickable = false)
{
    new PlayerText:td = CreatePlayerTextDraw(playerid, x, y, "LD_SPAC:white");
    gCharUI[playerid][n] = td;
    if (td == PlayerText:INVALID_TEXT_DRAW) return;
    PlayerTextDrawFont(playerid, td, TEXT_DRAW_FONT_SPRITE_DRAW);
    PlayerTextDrawTextSize(playerid, td, w, h);
    PlayerTextDrawColour(playerid, td, colour);
    if (clickable) PlayerTextDrawSetSelectable(playerid, td, true);
    PlayerTextDrawShow(playerid, td);
}
stock CharText(playerid, n, Float:x, Float:y, const label[], Float:sx = 0.23, Float:sy = 1.10, colour = UI_LIGHT)
{
    new PlayerText:td = CreatePlayerTextDraw(playerid, x, y, label[0] ? label : "_");
    gCharUI[playerid][n] = td;
    if (td == PlayerText:INVALID_TEXT_DRAW) return;
    PlayerTextDrawFont(playerid, td, TEXT_DRAW_FONT_1);
    PlayerTextDrawLetterSize(playerid, td, sx, sy);
    PlayerTextDrawColour(playerid, td, colour);
    PlayerTextDrawSetOutline(playerid, td, 0);
    PlayerTextDrawSetShadow(playerid, td, 0);
    PlayerTextDrawSetProportional(playerid, td, true);
    PlayerTextDrawShow(playerid, td);
}
stock CharBeginUI(playerid)
{
    CharHideUI(playerid);
    for (new i = 0; i < CHAR_UI; i++) gCharUI[playerid][i] = PlayerText:INVALID_TEXT_DRAW;
    gCharUIVisible[playerid] = true;
}
stock CharAge(const birth[])
{
    new y,m,d;
    getdate(y,m,d);
    new age = y-strval(birth);
    new month = (birth[5]-'0')*10+birth[6]-'0', day = (birth[8]-'0')*10+birth[9]-'0';
    if (m < month || (m == month && d < day)) age--;
    return age;
}
stock CharFieldValue(playerid, i, value[], size)
{
    if (!(gCharMask[playerid] & (1 << i))) return format(value, size, "Tikla ve duzenle");
    switch (E_CHAR_STEP:i)
    {
        case STEP_NAME: CharDisplayName(gCharName[playerid], value, size);
        case STEP_BIRTH: format(value, size, "%s  /  %d", gBirth[playerid], CharAge(gBirth[playerid]));
        case STEP_GENDER: format(value, size, "%s", gGender[playerid] == 0 ? ("Erkek") : ("Kadin"));
        case STEP_NATION: format(value, size, "%s", gNation[playerid]);
        case STEP_PLACE: format(value, size, "%s", gBirthplace[playerid]);
        case STEP_HEIGHT: format(value, size, "%d cm", gHeight[playerid]);
        case STEP_WEIGHT: format(value, size, "%d kg", gWeight[playerid]);
    }
    return 1;
}
stock CharScenePair(playerid, bool:editing)
{
    new models[2];
    for (new i = 0; i < CHAR_SLOTS; i++)
        models[i] = gSlotId[playerid][i] ? gSlotSkin[playerid][i] : -1;
    if (editing) models[gCharSlot[playerid]-1] = CharSkin(playerid);
    return ScenePresentPair(playerid, models[0], models[1], (editing || gCharFocused[playerid]) ? gCharSlot[playerid] : 0);
}
stock CharDisplayName(const source[], label[], size)
{
    format(label, size, "%s", source);
    for (new i = 0; label[i] != EOS; i++) if (label[i] == '_') label[i] = ' ';
    return 1;
}
// Mixed-case native Aharoni font, compact and centred, without a backing box.
stock CharCenteredLabel(playerid, n, Float:x, Float:y, const label[], Float:sx, Float:sy, colour, bool:clickable = false, Float:width = 140.0, TEXT_DRAW_FONT:font = TEXT_DRAW_FONT_1)
{
    new PlayerText:td = CreatePlayerTextDraw(playerid, x, y, label[0] ? label : "_");
    gCharUI[playerid][n] = td;
    if (td == PlayerText:INVALID_TEXT_DRAW) return;
    PlayerTextDrawFont(playerid, td, font);
    PlayerTextDrawAlignment(playerid, td, TEXT_DRAW_ALIGN_CENTER);
    PlayerTextDrawLetterSize(playerid, td, sx, sy);
    PlayerTextDrawColour(playerid, td, colour);
    PlayerTextDrawBackgroundColour(playerid, td, 0x111111D0);
    PlayerTextDrawSetOutline(playerid, td, 0);
    PlayerTextDrawSetShadow(playerid, td, 1);
    PlayerTextDrawSetProportional(playerid, td, true);
    PlayerTextDrawUseBox(playerid, td, false);
    if (clickable)
    {
        // For centre alignment TextSize uses height followed by total width.
        PlayerTextDrawTextSize(playerid, td, 18.0, width);
        PlayerTextDrawSetSelectable(playerid, td, true);
    }
    PlayerTextDrawShow(playerid, td);
}
stock CharCompactButton(playerid, n, Float:x, Float:y, Float:w, Float:h, const label[], bool:primary = false)
{
    CharRect(playerid, n, x, y, w, h, primary ? UI_GOLD : UI_ROW, true);
    CharCenteredLabel(playerid, n+1, x+w/2.0, y+(h-8.0)/2.0, label, 0.18, 0.95, primary ? 0x1B1814FF : UI_LIGHT);
    // Avoid a dark outline on the primary gold button.
    if (primary && gCharUI[playerid][n+1] != PlayerText:INVALID_TEXT_DRAW)
    {
        PlayerTextDrawSetOutline(playerid, gCharUI[playerid][n+1], 0);
        PlayerTextDrawSetShadow(playerid, gCharUI[playerid][n+1], 0);
        PlayerTextDrawShow(playerid, gCharUI[playerid][n+1]);
    }
}
stock CharHitRegion(playerid, n, Float:x, Float:y, Float:w, Float:h)
{
    // A non-box textdraw provides an invisible native clickable body area.
    new PlayerText:td = CreatePlayerTextDraw(playerid, x, y, "_");
    gCharUI[playerid][n] = td;
    if (td == PlayerText:INVALID_TEXT_DRAW) return;
    PlayerTextDrawFont(playerid, td, TEXT_DRAW_FONT_1);
    PlayerTextDrawLetterSize(playerid, td, 0.01, 0.01);
    PlayerTextDrawColour(playerid, td, 0xFFFFFF00);
    PlayerTextDrawSetOutline(playerid, td, 0);
    PlayerTextDrawSetShadow(playerid, td, 0);
    PlayerTextDrawUseBox(playerid, td, false);
    PlayerTextDrawTextSize(playerid, td, x+w, h);
    PlayerTextDrawSetSelectable(playerid, td, true);
    PlayerTextDrawShow(playerid, td);
}
stock CharStartSelection(playerid)
{
    // Native SA-MP/open.mp cursor; the colour argument affects hover, not cursor art.
    if (CharCanSelect(playerid)) SelectTextDraw(playerid, UI_HOVER);
}
stock CharMenuLayout(playerid)
{
    CharBeginUI(playerid);
    CharScenePair(playerid, false);
    CharCenteredLabel(playerid, 3, 320.0, 17.0, "SAVANA", 0.52, 2.4, UI_GOLD, false, 140.0, TEXT_DRAW_FONT_2);
    CharCenteredLabel(playerid, 4, 320.0, 45.0, "R O L E P L A Y", 0.24, 1.05, UI_LIGHT, false, 140.0, TEXT_DRAW_FONT_2);
    new line[70];
    if (!gCharFocused[playerid])
    {
        // General camera uses the validated slot screen positions (219/421).
        // Existing characters are selected directly, without floating names.
        for (new i = 0; i < CHAR_SLOTS; i++)
        {
            new Float:center = i == 0 ? 219.0 : 421.0;
            if (gSlotId[playerid][i])
            {
                CharHitRegion(playerid, 60+i, center-56.0, 172.0, 112.0, 208.0);
            }
            else
            {
                // Empty slots stay reachable by a small text-only action.
                CharCenteredLabel(playerid, 10+i*2, center, 259.0, "+ Yeni karakter", 0.19, 1.0, UI_LIGHT, true, 120.0);
            }
        }
        CharStartSelection(playerid);
        return 1;
    }
    new bool:hasProfile = gSlotId[playerid][gCharSlot[playerid]-1] > 0;
    CharCompactButton(playerid, 58, 16.0, 409.0, 104.0, 20.0, "< Karakterlere don");
    if (hasProfile)
    {
        CharRect(playerid, 1, 475.0, 129.0, 147.0, 207.0, UI_PANEL);
        CharRect(playerid, 5, 475.0, 129.0, 147.0, 1.0, UI_GOLD);
        CharDisplayName(gSlotName[playerid][gCharSlot[playerid]-1], line, sizeof line);
        CharText(playerid, 7, 483.0, 139.0, line, 0.23, 1.22, UI_GOLD);
        for (new i = 1; i < CHAR_FIELD_COUNT; i++)
        {
            new n = 25+i*3;
            new Float:y = 162.0+float(i-1)*27.5;
            CharText(playerid, n+1, 483.0, y, gCharFieldLabels[i], 0.18, 0.82, UI_MUTED);
            CharFieldValue(playerid, i, line, sizeof line);
            if (strlen(line) > 24) { line[21] = '.'; line[22] = '.'; line[23] = '.'; line[24] = EOS; }
            CharText(playerid, n+2, 483.0, y+10.0, line, 0.21, 1.02, UI_LIGHT);
        }
        CharCompactButton(playerid, 20, 245.0, 409.0, 25.0, 20.0, "<");
        CharCompactButton(playerid, 22, 370.0, 409.0, 25.0, 20.0, ">");
        CharCompactButton(playerid, 54, 475.0, 342.0, 147.0, 22.0, "OYUNA BASLA", true);
    }
    else
    {
        CharRect(playerid, 1, 475.0, 129.0, 147.0, 70.0, UI_PANEL);
        CharRect(playerid, 5, 475.0, 129.0, 147.0, 1.0, UI_GOLD);
        CharText(playerid, 7, 483.0, 139.0, "YENI KARAKTER", 0.23, 1.22, UI_GOLD);
        CharText(playerid, 16, 483.0, 167.0, "Kimligini ve gorunumunu", 0.20, 1.02, UI_LIGHT);
        CharText(playerid, 17, 483.0, 181.0, "bir sonraki ekranda belirle.", 0.19, 0.95, UI_MUTED);
        CharCompactButton(playerid, 54, 475.0, 204.0, 147.0, 22.0, "KARAKTER OLUSTUR", true);
    }
    CharStartSelection(playerid);
    return 1;
}
stock CharLayout(playerid)
{
    CharBeginUI(playerid);
    CharCenteredLabel(playerid, 3, 320.0, 17.0, "SAVANA", 0.52, 2.4, UI_GOLD, false, 140.0, TEXT_DRAW_FONT_2);
    CharCenteredLabel(playerid, 4, 320.0, 45.0, "R O L E P L A Y", 0.24, 1.05, UI_LIGHT, false, 140.0, TEXT_DRAW_FONT_2);
    // No left instructions panel: leave the terrace and both characters visible.
    CharText(playerid, 6, 475.0, 89.0, "KARAKTER OLUSTUR", 0.23, 1.1, UI_GOLD);
    CharRect(playerid, 2, 475.0, 107.0, 147.0, 230.0, UI_PANEL);
    CharText(playerid, 8, 483.0, 113.0, "KARAKTER BILGILERI", 0.20, 1.05, UI_LIGHT);
    CharRect(playerid, 9, 483.0, 124.0, 131.0, 1.0, UI_GOLD);
    new line[70];
    CharScenePair(playerid, true);

    // Separate compact camera and model controls; keep all four existing actions.
    CharCompactButton(playerid, 20, 255.0, 377.0, 25.0, 20.0, "<");
    CharCenteredLabel(playerid, 24, 320.0, 382.0, "Kamera", 0.18, 0.95, UI_GOLD);
    CharCompactButton(playerid, 22, 360.0, 377.0, 25.0, 20.0, ">");
    CharCompactButton(playerid, 48, 237.0, 405.0, 58.0, 20.0, "< Skin");
    format(line, sizeof line, "MODEL %d", CharSkin(playerid));
    CharCenteredLabel(playerid, 16, 320.0, 410.0, line, 0.18, 0.95, UI_GOLD);
    CharCompactButton(playerid, 50, 345.0, 405.0, 58.0, 20.0, "Skin >");

    for (new i = 0; i < CHAR_FIELD_COUNT; i++)
    {
        new n = 25+i*3;
        new Float:y = 129.0+float(i)*29.0;
        CharRect(playerid, n, 483.0, y, 131.0, 24.0, UI_ROW, true);
        CharText(playerid, n+1, 489.0, y+2.0, gCharFieldLabels[i], 0.16, 0.80, UI_MUTED);
        CharFieldValue(playerid, i, line, sizeof line);
        if (strlen(line) > 24) { line[21] = '.'; line[22] = '.'; line[23] = '.'; line[24] = EOS; }
        CharText(playerid, n+2, 489.0, y+12.0, line, 0.19, 0.95, UI_LIGHT);
    }
    CharCompactButton(playerid, 52, 475.0, 344.0, 43.0, 22.0, "Geri");
    CharCompactButton(playerid, 54, 524.0, 344.0, 98.0, 22.0, "KARAKTERI KAYDET", true);
    CharStartSelection(playerid);
    return 1;
}
stock CharLoadProfile(playerid, slot)
{
    gCharSlot[playerid] = slot;
    new i = slot-1;
    if (!gSlotId[playerid][i])
    {
        gCharMask[playerid] = 0;
        return 1;
    }
    gCharMask[playerid] = CHAR_COMPLETE_MASK;
    format(gCharName[playerid], 25, "%s", gSlotName[playerid][i]);
    format(gBirth[playerid], 11, "%s", gSlotBirth[playerid][i]);
    format(gNation[playerid], 33, "%s", gSlotNation[playerid][i]);
    format(gBirthplace[playerid], 41, "%s", gSlotPlace[playerid][i]);
    gGender[playerid] = gSlotGender[playerid][i];
    gHeight[playerid] = gSlotHeight[playerid][i];
    gWeight[playerid] = gSlotWeight[playerid][i];
    return 1;
}
stock CharMenu(playerid)
{
    gCharPhase[playerid] = CHAR_MENU;
    return CharMenuLayout(playerid);
}
stock CharStageBegin(playerid)
{
    if (!SessionReady(playerid) || gAccountId[playerid] <= 0) return 1;
    if (gCharStageAnchored[playerid]) return CharMenu(playerid);
    CharWait(playerid, CHAR_STAGE);
    // Cover warm-up; do not reveal until the private scene has settled.
    CharBeginUI(playerid);
    CharRect(playerid, 0, 0.0, 0.0, 640.0, 480.0, 0x121110FF);
    CharCenteredLabel(playerid, 3, 320.0, 211.0, "SAVANA", 0.52, 2.4, UI_GOLD, false, 140.0, TEXT_DRAW_FONT_2);
    CharCenteredLabel(playerid, 4, 320.0, 248.0, "Karakterler hazirlaniyor...", 0.20, 1.0, UI_LIGHT);
    SetPlayerVirtualWorld(playerid, SCENE_WORLD_BASE + playerid);
    SetPlayerInterior(playerid, SCENE_INTERIOR);
    SetSpawnInfo(playerid, NO_TEAM, 0, SCENE_X, SCENE_Y+SCENE_ANCHOR_RADIUS, SCENE_Z, 180.0, WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);
    TogglePlayerControllable(playerid, false);
    // Disabling spectate automatically spawns with the private anchor spawn info.
    TogglePlayerSpectating(playerid, false);
    return 1;
}
stock CharStageSpawn(playerid)
{
    if (!SessionReady(playerid) || gCharPhase[playerid] != CHAR_STAGE) return 0;
    SetPlayerVirtualWorld(playerid, SCENE_WORLD_BASE + playerid);
    SetPlayerInterior(playerid, SCENE_INTERIOR);
    TogglePlayerControllable(playerid, false);
    ResetPlayerWeapons(playerid);
    SetPlayerHealth(playerid, 100.0);
    ScenePrepare(playerid);
    SetPlayerPos(playerid, SCENE_X, SCENE_Y+SCENE_ANCHOR_RADIUS, SCENE_Z);
    // Warm up live NPCs while the client streams the actual private terrace.
    CharScenePair(playerid, false);
    if (gCharStageTimer[playerid]) KillTimer(gCharStageTimer[playerid]);
    gCharStageTimer[playerid] = SetTimerEx("CharStageReady", 2200, false, "ii", playerid, gGeneration[playerid]);
    return 1;
}
public CharStageReady(playerid, generation)
{
    if (!CharMatches(playerid, generation, CHAR_STAGE)) return 1;
    gCharStageTimer[playerid] = 0;
    // Keep healthy actors, objects and camera; refresh only unstreamed actors.
    TogglePlayerControllable(playerid, false);
    new refreshed=SceneRefreshUnstreamed(playerid);
    CharScenePair(playerid, false);
    printf("[SAVANA][SCENE] warmup player=%d refreshed=%d", playerid,refreshed);
    gCharStageTimer[playerid] = SetTimerEx("CharStageReveal", 1200, false, "ii", playerid, generation);
    return 1;
}
public CharStageReveal(playerid, generation)
{
    if (!CharMatches(playerid, generation, CHAR_STAGE)) return 1;
    gCharStageTimer[playerid] = 0;
    CharClearTimer(playerid);
    gCharStageAnchored[playerid] = true;
    // CharMenu retries missing actors and replaces the mask without rebuilding the stage.
    return CharMenu(playerid);
}
stock AuthBackdrop(playerid)
{
    CharBeginUI(playerid);
    CharText(playerid, 3, 20.0, 24.0, "SAVANA", 0.55, 2.6, UI_GOLD);
    CharText(playerid, 4, 22.0, 51.0, "R O L E P L A Y", 0.25, 1.1, UI_LIGHT);
    CharRect(playerid, 5, 200.0, 40.0, 235.0, 1.0, UI_GOLD);
    CharText(playerid, 6, 447.0, 30.0, "HESAP GIRISI", 0.30, 1.55, UI_GOLD);
    return 1;
}
stock CharacterStart(playerid)
{
    if (!SessionReady(playerid) || gAccountId[playerid] <= 0) return 1;
    CharHideUI(playerid);
    CharWait(playerid, CHAR_LOADING);
    new query[384];
    mysql_format(gDB, query, sizeof query, "SELECT id,slot,character_name,birth_date,gender,nationality,birthplace,height_cm,weight_kg,skin,COALESCE((SELECT model FROM character_clothing WHERE character_id=characters.id AND category=0 AND equipped=1),-1) AS outfit FROM characters WHERE account_id=%d ORDER BY slot", gAccountId[playerid]);
    mysql_tquery(gDB, query, "CharLoaded", "ii", playerid, gGeneration[playerid]);
    return 1;
}
public CharLoaded(playerid, generation)
{
    if (!CharMatches(playerid, generation, CHAR_LOADING)) return 1;
    CharClearTimer(playerid);
    for (new i = 0; i < CHAR_SLOTS; i++) gSlotId[playerid][i] = 0;
    for (new i = 0; i < cache_num_rows(); i++)
    {
        new slot;
        cache_get_value_name_int(i, "slot", slot);
        if (slot < 1 || slot > CHAR_SLOTS) continue;
        slot--;
        cache_get_value_name_int(i, "id", gSlotId[playerid][slot]);
        cache_get_value_name(i, "character_name", gSlotName[playerid][slot], 25);
        cache_get_value_name(i, "birth_date", gSlotBirth[playerid][slot], 11);
        cache_get_value_name_int(i, "gender", gSlotGender[playerid][slot]);
        cache_get_value_name(i, "nationality", gSlotNation[playerid][slot], 33);
        cache_get_value_name(i, "birthplace", gSlotPlace[playerid][slot], 41);
        cache_get_value_name_int(i, "height_cm", gSlotHeight[playerid][slot]);
        cache_get_value_name_int(i, "weight_kg", gSlotWeight[playerid][slot]);
        cache_get_value_name_int(i, "skin", gSlotSkin[playerid][slot]);
        new outfit;
        cache_get_value_name_int(i,"outfit",outfit);
        if(SkinAllowed(gSlotGender[playerid][slot],gSlotSkin[playerid][slot],outfit))
            gSlotSkin[playerid][slot]=outfit;
    }
    CharLoadProfile(playerid, gSlotId[playerid][0] || !gSlotId[playerid][1] ? 1 : 2);
    gCharFocused[playerid] = false;
    return CharStageBegin(playerid);
}
stock bool:CharValidName(const value[])
{
    new length = strlen(value), separator = -1;
    if (length < 5 || length > 24) return false;
    for (new i = 0; i < length; i++)
    {
        if (value[i] == '_')
        {
            if (separator != -1) return false;
            separator = i;
        }
        else if (!((value[i] >= 'a' && value[i] <= 'z') || (value[i] >= 'A' && value[i] <= 'Z'))) return false;
    }
    return separator >= 2 && separator <= length - 3 &&
        value[0] >= 'A' && value[0] <= 'Z' && value[separator+1] >= 'A' && value[separator+1] <= 'Z';
}
stock bool:CharDigits(const value[], min, max)
{
    new len = strlen(value);
    if (len == 0 || len > 3) return false;
    for (new i = 0; i < len; i++) if (value[i] < '0' || value[i] > '9') return false;
    new number = strval(value);
    return number >= min && number <= max;
}
stock bool:CharValidBirth(const value[])
{
    if (strlen(value) != 10 || value[4] != '-' || value[7] != '-') return false;
    for (new i = 0; i < 10; i++)
        if (i != 4 && i != 7 && (value[i] < '0' || value[i] > '9')) return false;
    new year = strval(value), month = (value[5]-'0')*10 + value[6]-'0', day = (value[8]-'0')*10 + value[9]-'0';
    if (month < 1 || month > 12 || day < 1) return false;
    new const days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    new maximum = days[month-1];
    if (month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) maximum++;
    if (day > maximum) return false;
    new currentY, currentM, currentD;
    getdate(currentY, currentM, currentD);
    new age = currentY - year;
    if (currentM < month || (currentM == month && currentD < day)) age--;
    return age >= 18 && age <= 80;
}
stock bool:CharSafeText(const value[], min, max)
{
    new len = strlen(value);
    if (len < min || len > max) return false;
    new bool:nonspace = false;
    for (new i = 0; i < len; i++)
    {
        // ASCII for predictable legacy-client encoding; reject control/color markup.
        if (value[i] < 32 || value[i] > 126 || value[i] == '{' || value[i] == '}' || value[i] == '~') return false;
        if (value[i] != ' ') nonspace = true;
    }
    return nonspace;
}
stock CharForm(playerid)
{
    gCharPhase[playerid] = CHAR_FORM;
    CharStopUITimers(playerid);
    CancelSelectTextDraw(playerid);
    // Legacy client sometimes retains its edit box when the dialog ID is reused.
    // Close first, alternate ID bank, use a distinct ID for each field and delay reopening.
    HidePlayerDialog(playerid);
    if (gCharDialogTimer[playerid]) KillTimer(gCharDialogTimer[playerid]);
    gCharDialogBank[playerid] = !gCharDialogBank[playerid];
    gCharDialogId[playerid] = DIALOG_CHAR_FIELD_BASE + _:gCharStep[playerid] + (gCharDialogBank[playerid] ? CHAR_FIELD_COUNT : 0);
    gCharDialogTimer[playerid] = SetTimerEx("CharShowField", 180, false, "iii", playerid, gGeneration[playerid], gCharDialogId[playerid]);
    return 1;
}
public CharShowField(playerid, generation, dialogid)
{
    if (!CharMatches(playerid, generation, CHAR_FORM) || dialogid != gCharDialogId[playerid]) return 1;
    gCharDialogTimer[playerid] = 0;
    new prompt[160], caption[64];
    switch (gCharStep[playerid])
    {
        case STEP_NAME: format(prompt, sizeof prompt, "Ad_Soyad (ornek: Daniel_Morgan, 5-24 harf)");
        case STEP_BIRTH: format(prompt, sizeof prompt, "Dogum tarihi (YYYY-AA-GG), yas 18-80");
        case STEP_GENDER: return ShowPlayerDialog(playerid, dialogid, DIALOG_STYLE_LIST, "Savana | Cinsiyet", "Erkek\nKadin", "Sec", "Iptal");
        case STEP_NATION: format(prompt, sizeof prompt, "Uyruk (2-32 karakter)");
        case STEP_PLACE: format(prompt, sizeof prompt, "Dogum yeri (2-40 karakter)");
        case STEP_HEIGHT: format(prompt, sizeof prompt, "Boy (140-210 cm)");
        case STEP_WEIGHT: format(prompt, sizeof prompt, "Kilo (45-160 kg)");
    }
    format(caption, sizeof caption, "Savana | %s", gCharFieldLabels[_:gCharStep[playerid]]);
    return ShowPlayerDialog(playerid, dialogid, DIALOG_STYLE_INPUT, caption, prompt, "Kaydet", "Iptal");
}
stock CharSkin(playerid)
{
    if (gGender[playerid] == 0) return gMaleSkins[gSkinIndex[playerid]];
    return gFemaleSkins[gSkinIndex[playerid]];
}
stock CharPreview(playerid)
{
    gCharPhase[playerid] = CHAR_PREVIEW;
    return CharLayout(playerid);
}
stock CharSave(playerid)
{
    if (gCharMask[playerid] != CHAR_COMPLETE_MASK)
    {
        for (new i = 0; i < CHAR_FIELD_COUNT; i++)
            if (!(gCharMask[playerid] & (1 << i)))
            {
                gCharStep[playerid] = E_CHAR_STEP:i;
                return CharForm(playerid);
            }
    }
    CharHideUI(playerid);
    CharWait(playerid, CHAR_SAVING);
    new query[2048];
    mysql_format(gDB, query, sizeof query,
        "INSERT IGNORE INTO characters(account_id,slot,character_name,birth_date,gender,nationality,birthplace,height_cm,weight_kg,hair,eyes,background,skin) VALUES(%d,%d,'%e','%e',%d,'%e','%e',%d,%d,'','','',%d)",
        gAccountId[playerid], gCharSlot[playerid], gCharName[playerid], gBirth[playerid], gGender[playerid],
        gNation[playerid], gBirthplace[playerid], gHeight[playerid], gWeight[playerid], CharSkin(playerid));
    mysql_tquery(gDB, query, "CharSaved", "ii", playerid, gGeneration[playerid]);
    return 1;
}
public CharSaved(playerid, generation)
{
    if (!CharMatches(playerid, generation, CHAR_SAVING)) return 1;
    CharClearTimer(playerid);
    if (cache_affected_rows() == 1)
    {
        new charid=cache_insert_id();
        DocumentSeed(charid);
        SendClientMessage(playerid, COLOR_INFO, "Karakter kaydedildi. Oynamak icin slotunu sec.");
    }
    else SendClientMessage(playerid, COLOR_ERROR, "Kayit olmadi. Isim veya slot kullaniliyor olabilir.");
    return CharacterStart(playerid);
}
stock CharChoose(playerid, slot)
{
    if (slot < 1 || slot > CHAR_SLOTS || gCharPhase[playerid] != CHAR_MENU) return 1;
    CharHideUI(playerid);
    gCharSlot[playerid] = slot;
    if (!gSlotId[playerid][slot-1])
    {
        gCharMask[playerid] = 0;
        gCharName[playerid][0] = EOS;
        gBirth[playerid][0] = EOS;
        gNation[playerid][0] = EOS;
        gBirthplace[playerid][0] = EOS;
        gHeight[playerid] = 0;
        gWeight[playerid] = 0;
        gGender[playerid] = 0;
        gSkinIndex[playerid] = 0;
        return CharPreview(playerid);
    }
    CharWait(playerid, CHAR_SELECTING);
    new query[384];
    mysql_format(gDB, query, sizeof query, "SELECT id,character_name,skin,birth_date,gender,nationality,birthplace,height_cm,weight_kg,COALESCE((SELECT condition_code FROM character_medical WHERE character_id=characters.id),0) AS medical_code FROM characters WHERE account_id=%d AND slot=%d LIMIT 1", gAccountId[playerid], slot);
    mysql_tquery(gDB, query, "CharSelected", "ii", playerid, gGeneration[playerid]);
    return 1;
}
public CharSelected(playerid, generation)
{
    if (!CharMatches(playerid, generation, CHAR_SELECTING)) return 1;
    CharClearTimer(playerid);
    if (cache_num_rows() != 1) return CharacterStart(playerid);
    new medicalCode;cache_get_value_name_int(0,"medical_code",medicalCode);
    if(medicalCode==3){SendClientMessage(playerid,COLOR_ERROR,"Savana | Bu karakter yonetim onayli CK nedeniyle kapali.");return CharacterStart(playerid);}
    cache_get_value_name_int(0, "id", gCharId[playerid]);
    cache_get_value_name(0, "character_name", gCharName[playerid], 25);
    cache_get_value_name_int(0, "skin", gActiveSkin[playerid]);
    cache_get_value_name(0,"birth_date",gBirth[playerid],11);
    cache_get_value_name_int(0,"gender",gGender[playerid]);
    cache_get_value_name(0,"nationality",gNation[playerid],33);
    cache_get_value_name(0,"birthplace",gBirthplace[playerid],41);
    cache_get_value_name_int(0,"height_cm",gHeight[playerid]);
    cache_get_value_name_int(0,"weight_kg",gWeight[playerid]);
    if (gCharId[playerid] <= 0 || !CharValidName(gCharName[playerid]) || gActiveSkin[playerid] < 1 || gActiveSkin[playerid] > 311)
        return AuthClose(playerid, "Karakter verisi gecersiz.");
    if (strcmp(gAccountName[playerid], gCharName[playerid], true) != 0 && SetPlayerName(playerid, gCharName[playerid]) != 1)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Bu karakter adi su anda kullaniliyor.");
        return CharacterStart(playerid);
    }
    if(!BincoLoad(playerid))return AuthClose(playerid,"Gardirobu yukleyemedik. Tekrar baglanin.");
    gCharPhase[playerid] = CHAR_ENTERING;
    SetSpawnInfo(playerid, NO_TEAM, gActiveSkin[playerid], SAVANA_SPAWN_X, SAVANA_SPAWN_Y, SAVANA_SPAWN_Z, 0.0, WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);
    SceneEnsureNPC(playerid, gCharSlot[playerid]-1, gActiveSkin[playerid]);
    SceneMove(playerid, gCharSlot[playerid], 20.0, 700, 3.4);
    gCharEnterTimer[playerid] = SetTimerEx("CharEnterSide", 750, false, "ii", playerid, generation);
    return 1;
}
public CharEnterSide(playerid, generation)
{
    if (!CharMatches(playerid, generation, CHAR_ENTERING)) return 1;
    gCharEnterTimer[playerid] = 0;
    SceneMove(playerid, gCharSlot[playerid], 0.0, 900, 2.9);
    gCharEnterTimer[playerid] = SetTimerEx("CharEnterFinish", 950, false, "ii", playerid, generation);
    return 1;
}
public CharEnterFinish(playerid, generation)
{
    if (!CharMatches(playerid, generation, CHAR_ENTERING)) return 1;
    gCharEnterTimer[playerid] = 0;
    SceneReset(playerid);
    gSceneControl[playerid] = false;
    gCharPhase[playerid] = CHAR_ACTIVE;
    SetPlayerInterior(playerid, 0);
    // The private stage used a real frozen spawn; explicitly spawn the selected character.
    gCharStageAnchored[playerid] = false;
    SetSpawnInfo(playerid, NO_TEAM, gActiveSkin[playerid], SAVANA_SPAWN_X, SAVANA_SPAWN_Y, SAVANA_SPAWN_Z, 0.0, WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);
    MedicalHideSpawn(playerid);
    SpawnPlayer(playerid);
    return 1;
}
stock CharInvalid(playerid)
{
    SendClientMessage(playerid, COLOR_ERROR, "Gecersiz deger. Turkce karakter yerine ASCII harf kullanin.");
    return CharForm(playerid);
}
stock CharDialog(playerid, dialogid, response, listitem, const inputtext[])
{
    if (!SessionReady(playerid) || gCharPhase[playerid] != CHAR_FORM) return 0;
    if (dialogid < DIALOG_CHAR_FIELD_BASE || dialogid >= DIALOG_CHAR_FIELD_BASE+2*CHAR_FIELD_COUNT) return 0;
    if (dialogid != gCharDialogId[playerid] || gCharDialogTimer[playerid]) return 1;
    gCharDialogId[playerid] = -1;
    if (!response) return CharPreview(playerid);
    switch (gCharStep[playerid])
    {
        case STEP_NAME:
        {
            if (!CharValidName(inputtext)) return CharInvalid(playerid);
            format(gCharName[playerid], 25, "%s", inputtext);
        }
        case STEP_BIRTH:
        {
            if (!CharValidBirth(inputtext)) return CharInvalid(playerid);
            format(gBirth[playerid], 11, "%s", inputtext);
        }
        case STEP_GENDER:
        {
            if (listitem != 0 && listitem != 1) return CharInvalid(playerid);
            gGender[playerid] = listitem;
        }
        case STEP_NATION:
        {
            if (!CharSafeText(inputtext, 2, 32)) return CharInvalid(playerid);
            format(gNation[playerid], 33, "%s", inputtext);
        }
        case STEP_PLACE:
        {
            if (!CharSafeText(inputtext, 2, 40)) return CharInvalid(playerid);
            format(gBirthplace[playerid], 41, "%s", inputtext);
        }
        case STEP_HEIGHT:
        {
            if (!CharDigits(inputtext, 140, 210)) return CharInvalid(playerid);
            gHeight[playerid] = strval(inputtext);
        }
        case STEP_WEIGHT:
        {
            if (!CharDigits(inputtext, 45, 160)) return CharInvalid(playerid);
            gWeight[playerid] = strval(inputtext);
        }
    }
    gCharMask[playerid] |= (1 << _:gCharStep[playerid]);
    if (gCharStep[playerid] == STEP_GENDER) gSkinIndex[playerid] = 0;
    return CharPreview(playerid);
}
stock CharClick(playerid, PlayerText:clicked)
{
    if (!SessionReady(playerid) || !gCharUIVisible[playerid]) return 1;
    if (gCharPhase[playerid] != CHAR_MENU && gCharPhase[playerid] != CHAR_PREVIEW) return 1;
    if (gCharPhase[playerid] == CHAR_MENU)
    {
        for (new i = 0; i < CHAR_SLOTS; i++)
            if (!gCharFocused[playerid] && ((gSlotId[playerid][i] && clicked == gCharUI[playerid][60+i]) ||
                (!gSlotId[playerid][i] && clicked == gCharUI[playerid][10+i*2])))
            {
                CharLoadProfile(playerid, i+1);
                gCharFocused[playerid] = true;
                return CharMenu(playerid);
            }
        if (clicked == gCharUI[playerid][58])
        {
            gCharFocused[playerid] = false;
            return CharMenu(playerid);
        }
        if (gCharFocused[playerid] && clicked == gCharUI[playerid][54]) return CharChoose(playerid, gCharSlot[playerid]);
    }
    else
    {
        if (clicked == gCharUI[playerid][52]) return CharacterStart(playerid);
        if (clicked == gCharUI[playerid][54]) return CharSave(playerid);
        for (new i = 0; i < CHAR_FIELD_COUNT; i++)
            if (clicked == gCharUI[playerid][25+i*3])
            {
                gCharStep[playerid] = E_CHAR_STEP:i;
                return CharForm(playerid);
            }
        new count = gGender[playerid] == 0 ? sizeof gMaleSkins : sizeof gFemaleSkins;
        if (clicked == gCharUI[playerid][48])
        {
            gSkinIndex[playerid] = (gSkinIndex[playerid] + count - 1) % count;
            return CharPreview(playerid);
        }
        if (clicked == gCharUI[playerid][50])
        {
            gSkinIndex[playerid] = (gSkinIndex[playerid] + 1) % count;
            return CharPreview(playerid);
        }
    }
    if (clicked == gCharUI[playerid][20] || clicked == gCharUI[playerid][22])
    {
        new Float:delta = clicked == gCharUI[playerid][20] ? 25.0 : -25.0;
        return SceneOrbit(playerid, delta);
    }
    return 1;
}
