// Character creation is server-authoritative; the account ID never comes from input.
#define CHAR_SLOTS (2)
#define CHAR_UI (5)
#define DIALOG_CHAR_SLOTS (1100)
#define DIALOG_CHAR_STEP (1101)
#define DIALOG_CHAR_GENDER (1102)
#define DIALOG_CHAR_SKIN (1103)
enum E_CHAR_PHASE { CHAR_NONE, CHAR_LOADING, CHAR_MENU, CHAR_FORM, CHAR_PREVIEW, CHAR_SAVING, CHAR_SELECTING, CHAR_ACTIVE }
enum E_CHAR_STEP { STEP_NAME, STEP_BIRTH, STEP_GENDER, STEP_NATION, STEP_PLACE, STEP_HEIGHT, STEP_WEIGHT, STEP_HAIR, STEP_EYES, STEP_STORY }
new E_CHAR_PHASE:gCharPhase[MAX_PLAYERS];
new E_CHAR_STEP:gCharStep[MAX_PLAYERS];
new gCharTimer[MAX_PLAYERS], gCharSlot[MAX_PLAYERS], gCharId[MAX_PLAYERS];
new gSlotId[MAX_PLAYERS][CHAR_SLOTS], gSlotName[MAX_PLAYERS][CHAR_SLOTS][25];
new gCharName[MAX_PLAYERS][25], gBirth[MAX_PLAYERS][11], gGender[MAX_PLAYERS];
new gNation[MAX_PLAYERS][33], gBirthplace[MAX_PLAYERS][41], gHeight[MAX_PLAYERS], gWeight[MAX_PLAYERS];
new gHair[MAX_PLAYERS][25], gEyes[MAX_PLAYERS][25], gStory[MAX_PLAYERS][241];
new gSkinIndex[MAX_PLAYERS], gActiveSkin[MAX_PLAYERS];
new const gMaleSkins[] = {7, 15, 20, 21, 23, 24, 25, 28, 29, 46, 47, 48, 59, 60, 72, 78, 79, 101, 121, 147, 170, 188, 217, 250, 258, 259, 290};
new const gFemaleSkins[] = {9, 10, 12, 13, 31, 40, 41, 54, 55, 56, 63, 64, 69, 76, 85, 90, 91, 93, 129, 131, 150, 169, 172, 193, 211, 216, 233};
new PlayerText:gCharUI[MAX_PLAYERS][CHAR_UI];
new bool:gCharUIVisible[MAX_PLAYERS];
forward CharLoaded(playerid, generation);
forward CharSaved(playerid, generation);
forward CharSelected(playerid, generation);
forward CharTimeout(playerid, generation);

stock bool:CharacterReady(playerid)
{
    return SessionReady(playerid) && gCharPhase[playerid] == CHAR_ACTIVE && gCharId[playerid] > 0;
}
stock CharClearTimer(playerid)
{
    if (gCharTimer[playerid]) KillTimer(gCharTimer[playerid]);
    gCharTimer[playerid] = 0;
}
stock CharHideUI(playerid)
{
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
    CharHideUI(playerid);
    gCharPhase[playerid] = CHAR_NONE;
    gCharId[playerid] = 0;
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
    if (gCharPhase[playerid] == CHAR_LOADING || gCharPhase[playerid] == CHAR_SAVING || gCharPhase[playerid] == CHAR_SELECTING)
        AuthClose(playerid, "Karakter veritabani yanit vermedi. Tekrar baglanin.");
    return 1;
}
stock CharacterCamera(playerid)
{
    SetPlayerVirtualWorld(playerid, 1000 + playerid);
    SetPlayerCameraPos(playerid, 1471.0, -1705.0, 55.0);
    SetPlayerCameraLookAt(playerid, 1481.0, -1771.0, 20.0);
    return 1;
}
stock CharText(playerid, n, Float:x, Float:y, const label[], bool:clickable)
{
    gCharUI[playerid][n] = CreatePlayerTextDraw(playerid, x, y, label);
    PlayerTextDrawLetterSize(playerid, gCharUI[playerid][n], 0.28, 1.35);
    PlayerTextDrawColour(playerid, gCharUI[playerid][n], 0xEAD7A6FF);
    PlayerTextDrawSetOutline(playerid, gCharUI[playerid][n], 1);
    if (clickable)
    {
        PlayerTextDrawUseBox(playerid, gCharUI[playerid][n], true);
        PlayerTextDrawBoxColour(playerid, gCharUI[playerid][n], 0x181C22EE);
        PlayerTextDrawTextSize(playerid, gCharUI[playerid][n], x + 175.0, 20.0);
        PlayerTextDrawSetSelectable(playerid, gCharUI[playerid][n], true);
    }
    PlayerTextDrawShow(playerid, gCharUI[playerid][n]);
}
stock CharBeginUI(playerid)
{
    CharHideUI(playerid);
    for (new i = 0; i < CHAR_UI; i++) gCharUI[playerid][i] = PlayerText:INVALID_TEXT_DRAW;
    gCharUIVisible[playerid] = true;
}
stock CharMenu(playerid)
{
    gCharPhase[playerid] = CHAR_MENU;
    CharBeginUI(playerid);
    CharText(playerid, 0, 50.0, 115.0, "SAVANA ROLEPLAY", false);
    CharText(playerid, 1, 50.0, 137.0, "Karakterini sec", false);
    new line[64];
    for (new i = 0; i < CHAR_SLOTS; i++)
    {
        if (gSlotId[playerid][i]) format(line, sizeof line, "%d | %s", i + 1, gSlotName[playerid][i]);
        else format(line, sizeof line, "%d | Karakter olustur", i + 1);
        CharText(playerid, i + 2, 50.0, 165.0 + float(i) * 35.0, line, true);
    }
    CharText(playerid, 4, 50.0, 250.0, "/karakter - Menu", false);
    SelectTextDraw(playerid, 0xFFFFFFFF);
    return 1;
}
stock CharacterStart(playerid)
{
    if (!SessionReady(playerid) || gAccountId[playerid] <= 0) return 1;
    CharHideUI(playerid);
    CharWait(playerid, CHAR_LOADING);
    new query[180];
    mysql_format(gDB, query, sizeof query, "SELECT id,slot,character_name FROM characters WHERE account_id=%d ORDER BY slot", gAccountId[playerid]);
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
    }
    return CharMenu(playerid);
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
    new prompt[160];
    switch (gCharStep[playerid])
    {
        case STEP_NAME: format(prompt, sizeof prompt, "1/10 | Ad_Soyad (ornek: Daniel_Morgan, 5-24 harf)");
        case STEP_BIRTH: format(prompt, sizeof prompt, "2/10 | Dogum tarihi (YYYY-AA-GG), yas 18-80");
        case STEP_GENDER: return ShowPlayerDialog(playerid, DIALOG_CHAR_GENDER, DIALOG_STYLE_LIST, "Savana | 3/10 Cinsiyet", "Erkek\nKadin", "Sec", "Iptal");
        case STEP_NATION: format(prompt, sizeof prompt, "4/10 | Uyruk (2-32 karakter)");
        case STEP_PLACE: format(prompt, sizeof prompt, "5/10 | Dogum yeri (2-40 karakter)");
        case STEP_HEIGHT: format(prompt, sizeof prompt, "6/10 | Boy (140-210 cm)");
        case STEP_WEIGHT: format(prompt, sizeof prompt, "7/10 | Kilo (45-160 kg)");
        case STEP_HAIR: format(prompt, sizeof prompt, "8/10 | Sac rengi (2-24 karakter)");
        case STEP_EYES: format(prompt, sizeof prompt, "9/10 | Goz rengi (2-24 karakter)");
        case STEP_STORY: format(prompt, sizeof prompt, "10/10 | Karakter gecmisi (30-240 karakter)");
    }
    return ShowPlayerDialog(playerid, DIALOG_CHAR_STEP, DIALOG_STYLE_INPUT, "Savana | Karakter olustur", prompt, "Ileri", "Iptal");
}
stock CharSkin(playerid)
{
    if (gGender[playerid] == 0) return gMaleSkins[gSkinIndex[playerid]];
    return gFemaleSkins[gSkinIndex[playerid]];
}
stock CharPreview(playerid)
{
    gCharPhase[playerid] = CHAR_PREVIEW;
    CharBeginUI(playerid);
    CharText(playerid, 0, 50.0, 100.0, gCharName[playerid], false);
    gCharUI[playerid][1] = CreatePlayerTextDraw(playerid, 85.0, 125.0, "_");
    PlayerTextDrawFont(playerid, gCharUI[playerid][1], TEXT_DRAW_FONT_MODEL_PREVIEW);
    PlayerTextDrawTextSize(playerid, gCharUI[playerid][1], 125.0, 150.0);
    PlayerTextDrawBackgroundColour(playerid, gCharUI[playerid][1], 0x181C22DD);
    PlayerTextDrawSetPreviewModel(playerid, gCharUI[playerid][1], CharSkin(playerid));
    PlayerTextDrawSetPreviewRot(playerid, gCharUI[playerid][1], 0.0, 0.0, -15.0, 1.0);
    PlayerTextDrawShow(playerid, gCharUI[playerid][1]);
    CharText(playerid, 2, 50.0, 285.0, "Onceki", true);
    CharText(playerid, 3, 50.0, 310.0, "Sonraki", true);
    CharText(playerid, 4, 50.0, 335.0, "Karakteri kaydet", true);
    SelectTextDraw(playerid, 0xFFFFFFFF);
    return 1;
}
stock CharSave(playerid)
{
    CharHideUI(playerid);
    CharWait(playerid, CHAR_SAVING);
    new query[2048];
    mysql_format(gDB, query, sizeof query,
        "INSERT IGNORE INTO characters(account_id,slot,character_name,birth_date,gender,nationality,birthplace,height_cm,weight_kg,hair,eyes,background,skin) VALUES(%d,%d,'%e','%e',%d,'%e','%e',%d,%d,'%e','%e','%e',%d)",
        gAccountId[playerid], gCharSlot[playerid], gCharName[playerid], gBirth[playerid], gGender[playerid],
        gNation[playerid], gBirthplace[playerid], gHeight[playerid], gWeight[playerid], gHair[playerid], gEyes[playerid], gStory[playerid], CharSkin(playerid));
    mysql_tquery(gDB, query, "CharSaved", "ii", playerid, gGeneration[playerid]);
    return 1;
}
public CharSaved(playerid, generation)
{
    if (!CharMatches(playerid, generation, CHAR_SAVING)) return 1;
    CharClearTimer(playerid);
    if (cache_affected_rows() == 1) SendClientMessage(playerid, COLOR_INFO, "Karakter kaydedildi. Oynamak icin slotunu sec.");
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
        gCharStep[playerid] = STEP_NAME;
        return CharForm(playerid);
    }
    CharWait(playerid, CHAR_SELECTING);
    new query[200];
    mysql_format(gDB, query, sizeof query, "SELECT id,character_name,skin FROM characters WHERE account_id=%d AND slot=%d LIMIT 1", gAccountId[playerid], slot);
    mysql_tquery(gDB, query, "CharSelected", "ii", playerid, gGeneration[playerid]);
    return 1;
}
public CharSelected(playerid, generation)
{
    if (!CharMatches(playerid, generation, CHAR_SELECTING)) return 1;
    CharClearTimer(playerid);
    if (cache_num_rows() != 1) return CharacterStart(playerid);
    cache_get_value_name_int(0, "id", gCharId[playerid]);
    cache_get_value_name(0, "character_name", gCharName[playerid], 25);
    cache_get_value_name_int(0, "skin", gActiveSkin[playerid]);
    if (gCharId[playerid] <= 0 || !CharValidName(gCharName[playerid]) || gActiveSkin[playerid] < 1 || gActiveSkin[playerid] > 311)
        return AuthClose(playerid, "Karakter verisi gecersiz.");
    if (strcmp(gAccountName[playerid], gCharName[playerid], true) != 0 && SetPlayerName(playerid, gCharName[playerid]) != 1)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Bu karakter adi su anda kullaniliyor.");
        return CharacterStart(playerid);
    }
    gCharPhase[playerid] = CHAR_ACTIVE;
    SetSpawnInfo(playerid, NO_TEAM, gActiveSkin[playerid], 1481.0, -1771.0, 18.8, 0.0, WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);
    TogglePlayerSpectating(playerid, false);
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
    if (dialogid != DIALOG_CHAR_STEP && dialogid != DIALOG_CHAR_GENDER) return 0;
    if ((gCharStep[playerid] == STEP_GENDER) != (dialogid == DIALOG_CHAR_GENDER)) return 1;
    if (!response) return CharacterStart(playerid);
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
        case STEP_HAIR:
        {
            if (!CharSafeText(inputtext, 2, 24)) return CharInvalid(playerid);
            format(gHair[playerid], 25, "%s", inputtext);
        }
        case STEP_EYES:
        {
            if (!CharSafeText(inputtext, 2, 24)) return CharInvalid(playerid);
            format(gEyes[playerid], 25, "%s", inputtext);
        }
        case STEP_STORY:
        {
            if (!CharSafeText(inputtext, 30, 240)) return CharInvalid(playerid);
            format(gStory[playerid], 241, "%s", inputtext);
        }
    }
    if (gCharStep[playerid] == STEP_STORY)
    {
        gSkinIndex[playerid] = 0;
        return CharPreview(playerid);
    }
    gCharStep[playerid] = E_CHAR_STEP:(_:gCharStep[playerid] + 1);
    return CharForm(playerid);
}
stock CharClick(playerid, PlayerText:clicked)
{
    if (!SessionReady(playerid) || !gCharUIVisible[playerid]) return 1;
    if (gCharPhase[playerid] == CHAR_MENU)
    {
        if (clicked == gCharUI[playerid][2]) return CharChoose(playerid, 1);
        if (clicked == gCharUI[playerid][3]) return CharChoose(playerid, 2);
    }
    if (gCharPhase[playerid] == CHAR_PREVIEW)
    {
        if (clicked == gCharUI[playerid][4]) return CharSave(playerid);
        new count = gGender[playerid] == 0 ? sizeof gMaleSkins : sizeof gFemaleSkins;
        if (clicked == gCharUI[playerid][2]) gSkinIndex[playerid] = (gSkinIndex[playerid] + count - 1) % count;
        else if (clicked == gCharUI[playerid][3]) gSkinIndex[playerid] = (gSkinIndex[playerid] + 1) % count;
        else return 1;
        PlayerTextDrawSetPreviewModel(playerid, gCharUI[playerid][1], CharSkin(playerid));
        PlayerTextDrawShow(playerid, gCharUI[playerid][1]);
    }
    return 1;
}
