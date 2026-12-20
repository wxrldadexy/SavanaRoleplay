// Binco owns attachment slots 0..4. Keep slots 8 (phone) and 9 (consumables) free.
// Model references: samp-th.net/wiki/home/wiki/Objects_0.html and GTA SA para_pack (3026).
// Bones: open.mp/docs/scripting/resources/boneid. Initial fits can be adjusted per item.
enum E_BINCO_ACCESSORY
{
    BA_MODEL, BA_CATEGORY, BA_PRICE, BA_BONE,
    Float:BA_X, Float:BA_Y, Float:BA_Z, Float:BA_RX, Float:BA_RY, Float:BA_RZ, Float:BA_SCALE
}
new const gBincoAccessories[][E_BINCO_ACCESSORY] =
{
    // model, category, price, bone,       position,             rotation,         scale
    {18939, 1,  65,  2,  0.148,  0.011, -0.005,   0.0,  0.0,   0.0, 1.00}, // CapBack1
    {18965, 1,  75,  2,  0.115,  0.021,  0.000,  92.0, 92.0,  -2.0, 1.18}, // SkullyCap2
    {19006, 2,  85,  2,  0.099,  0.035,  0.000,  89.0, 81.0,   0.0, 1.00}, // GlassesType1
    {19007, 2, 100,  2,  0.099,  0.035,  0.000,  89.0, 81.0,   0.0, 1.00}, // GlassesType2
    {18911, 3,  50,  2,  0.078,  0.042, -0.002, -91.0,  1.5, -91.0, 1.00}, // Mask1
    {19036, 3, 125,  2,  0.105,  0.041,  0.000,  87.0, 86.0,   3.0, 1.00}, // HockeyMask1
    {19039, 4, 275, 13,  0.245,  0.000,  0.000,   0.0, 90.0,   0.0, 1.00}, // WatchType1
    {19040, 4, 150, 13,  0.245,  0.000,  0.000,   0.0, 90.0,   0.0, 1.00}, // WatchType2
    { 3026, 5, 180,  1, -0.190, -0.100, -0.010,   4.0,  0.0,   0.0, 1.10}, // para_pack
    {18940, 1,  75,  2,  0.148,  0.011, -0.005,   0.0,  0.0, 0.0, 1.00},
    {18941, 1,  85,  2,  0.148,  0.011, -0.005,   0.0,  0.0, 0.0, 1.00},
    {19008, 2, 110,  2,  0.099,  0.035,  0.000,  89.0, 81.0, 0.0, 1.00},
    {19009, 2, 115,  2,  0.099,  0.035,  0.000,  89.0, 81.0, 0.0, 1.00},
    {18912, 3,  60,  2,  0.078,  0.042, -0.002, -91.0, 1.5,-91.0, 1.00},
    {18913, 3,  65,  2,  0.078,  0.042, -0.002, -91.0, 1.5,-91.0, 1.00},
    {19041, 4, 175, 13,  0.245,  0.000,  0.000,   0.0, 90.0, 0.0, 1.00},
    {19042, 4, 185, 13,  0.245,  0.000,  0.000,   0.0, 90.0, 0.0, 1.00}
};

// Transform order: offsets, rotations, scales. Zero scale means use catalog defaults.
new Float:gAccessoryTransform[MAX_PLAYERS][5][9];
enum E_ACCESSORY_EDIT
{
    AE_CATEGORY, AE_MODEL, AE_CHAR, AE_GENERATION, AE_WORLD, AE_INTERIOR,
    Float:AE_X, Float:AE_Y, Float:AE_Z
}
new gAccessoryEdit[MAX_PLAYERS][E_ACCESSORY_EDIT];

stock AccessoryRow(model)
{
    for(new row;row<sizeof gBincoAccessories;row++)
        if(gBincoAccessories[row][BA_MODEL]==model)return row;
    return -1;
}
stock AccessoryCategory(model)
{
    new row=AccessoryRow(model);
    return row<0 ? 0 : gBincoAccessories[row][BA_CATEGORY];
}
stock AccessoryModelAt(category,index)
{
    if(index<0)return 0;
    for(new row;row<sizeof gBincoAccessories;row++)
    {
        if(gBincoAccessories[row][BA_CATEGORY]!=category)continue;
        if(!index)return gBincoAccessories[row][BA_MODEL];
        index--;
    }
    return 0;
}
stock AccessoryPrice(model)
{
    new row=AccessoryRow(model);
    return row<0 ? 0 : gBincoAccessories[row][BA_PRICE];
}
stock bool:AccessoryValuesValid(const Float:values[])
{
    for(new i;i<9;i++)
    {
        // Explicitly reject non-finite network values before any float comparisons.
        if((_:values[i] & 0x7F800000)==0x7F800000)return false;
        if(i<3 && floatabs(values[i])>0.6)return false;
        if(i>=3 && i<6 && floatabs(values[i])>360.0)return false;
        if(i>=6 && (values[i]<0.5 || values[i]>1.5))return false;
    }
    return true;
}
stock AccessoryPreview(playerid,category,model)
{
    if(category<1 || category>5)return 0;
    new slot=category-1;
    if(!model)
    {
        if(IsPlayerAttachedObjectSlotUsed(playerid,slot))RemovePlayerAttachedObject(playerid,slot);
        return 1;
    }
    new row=AccessoryRow(model);
    if(row<0 || gBincoAccessories[row][BA_CATEGORY]!=category)return 0;
    // A different model in the same slot must never inherit the worn item's transform.
    if(gBincoEquipped[playerid][category]==model && AccessoryValuesValid(gAccessoryTransform[playerid][slot]))
    {
        return SetPlayerAttachedObject(playerid,slot,model,gBincoAccessories[row][BA_BONE],
            gAccessoryTransform[playerid][slot][0],gAccessoryTransform[playerid][slot][1],gAccessoryTransform[playerid][slot][2],
            gAccessoryTransform[playerid][slot][3],gAccessoryTransform[playerid][slot][4],gAccessoryTransform[playerid][slot][5],
            gAccessoryTransform[playerid][slot][6],gAccessoryTransform[playerid][slot][7],gAccessoryTransform[playerid][slot][8]) ? 1 : 0;
    }
    new Float:scale=gBincoAccessories[row][BA_SCALE];
    return SetPlayerAttachedObject(playerid,slot,model,gBincoAccessories[row][BA_BONE],
        gBincoAccessories[row][BA_X],gBincoAccessories[row][BA_Y],gBincoAccessories[row][BA_Z],
        gBincoAccessories[row][BA_RX],gBincoAccessories[row][BA_RY],gBincoAccessories[row][BA_RZ],scale,scale,scale) ? 1 : 0;
}
stock AccessoriesRefresh(playerid)
{
    for(new category=1;category<=5;category++)
        if(!AccessoryPreview(playerid,category,gBincoEquipped[playerid][category]))AccessoryPreview(playerid,category,0);
    return 1;
}
stock bool:AccessoryEditing(playerid)
{
    return gAccessoryEdit[playerid][AE_CATEGORY]!=0 || PhoneFitEditing(playerid);
}
stock AccessoryCancelEdit(playerid)
{
    PhoneFitCancel(playerid);
    new category=gAccessoryEdit[playerid][AE_CATEGORY];
    if(!category)return 1;
    gAccessoryEdit[playerid][AE_CATEGORY]=0;
    if(IsPlayerConnected(playerid))
    {
        CancelEdit(playerid);
        AccessoryPreview(playerid,category,gBincoEquipped[playerid][category]);
    }
    return 1;
}
stock AccessoriesClear(playerid)
{
    AccessoryCancelEdit(playerid);
    new bool:connected=IsPlayerConnected(playerid);
    for(new slot;slot<5;slot++)
    {
        if(connected && IsPlayerAttachedObjectSlotUsed(playerid,slot))RemovePlayerAttachedObject(playerid,slot);
        for(new i;i<9;i++)gAccessoryTransform[playerid][slot][i]=0.0;
    }
    return 1;
}
stock bool:AccessoryEditContext(playerid)
{
    return CharacterReady(playerid) && !MedicalBlocked(playerid) && !gCefOpen[playerid]
        && GetPlayerState(playerid)==PLAYER_STATE_ONFOOT;
}
stock AccessoryEdit(playerid,category)
{
    if(category<1 || category>5 || AccessoryEditing(playerid) || !AccessoryEditContext(playerid))return 0;
    new model=gBincoEquipped[playerid][category];
    if(!model || !AccessoryPreview(playerid,category,model))return 0;
    gAccessoryEdit[playerid][AE_CHAR]=gCharId[playerid];
    gAccessoryEdit[playerid][AE_GENERATION]=gGeneration[playerid];
    gAccessoryEdit[playerid][AE_MODEL]=model;
    gAccessoryEdit[playerid][AE_WORLD]=GetPlayerVirtualWorld(playerid);
    gAccessoryEdit[playerid][AE_INTERIOR]=GetPlayerInterior(playerid);
    GetPlayerPos(playerid,gAccessoryEdit[playerid][AE_X],gAccessoryEdit[playerid][AE_Y],gAccessoryEdit[playerid][AE_Z]);
    gAccessoryEdit[playerid][AE_CATEGORY]=category;
    if(EditAttachedObject(playerid,category-1))return 1;
    gAccessoryEdit[playerid][AE_CATEGORY]=0;
    return 0;
}
stock AccessoryEdited(playerid,EDIT_RESPONSE:response,index,modelid,boneid,
    Float:fOffsetX,Float:fOffsetY,Float:fOffsetZ,Float:fRotX,Float:fRotY,Float:fRotZ,Float:fScaleX,Float:fScaleY,Float:fScaleZ)
{
    new category=gAccessoryEdit[playerid][AE_CATEGORY];
    if(!category || response==EDIT_RESPONSE_UPDATE)return 1;
    gAccessoryEdit[playerid][AE_CATEGORY]=0;
    if(!SessionMatches(playerid,gAccessoryEdit[playerid][AE_GENERATION],AUTH_READY)
        || gCharId[playerid]!=gAccessoryEdit[playerid][AE_CHAR])return 1;
    if(response==EDIT_RESPONSE_FINAL)
    {
        new row=AccessoryRow(modelid);
        new Float:values[9];
        values[0]=fOffsetX;values[1]=fOffsetY;values[2]=fOffsetZ;
        values[3]=fRotX;values[4]=fRotY;values[5]=fRotZ;
        values[6]=fScaleX;values[7]=fScaleY;values[8]=fScaleZ;
        new bool:ok=AccessoryEditContext(playerid) && index==category-1 && modelid==gAccessoryEdit[playerid][AE_MODEL]
            && modelid==gBincoEquipped[playerid][category] && row>=0 && gBincoAccessories[row][BA_CATEGORY]==category
            && boneid==gBincoAccessories[row][BA_BONE] && IsPlayerAttachedObjectSlotUsed(playerid,index)
            && gAccessoryEdit[playerid][AE_WORLD]==GetPlayerVirtualWorld(playerid)
            && gAccessoryEdit[playerid][AE_INTERIOR]==GetPlayerInterior(playerid)
            && IsPlayerInRangeOfPoint(playerid,5.0,gAccessoryEdit[playerid][AE_X],gAccessoryEdit[playerid][AE_Y],gAccessoryEdit[playerid][AE_Z])
            && AccessoryValuesValid(values) && BincoSaveTransform(playerid,category,modelid,values);
        if(ok)SendClientMessage(playerid,COLOR_INFO,"Binco | Aksesuar ayari kaydedildi.");
        else SendClientMessage(playerid,COLOR_ERROR,"Binco | Ayar kaydedilemedi. Onceki ayar korundu.");
    }
    // ESC and failed saves both restore the authoritative transform.
    return AccessoryPreview(playerid,category,gBincoEquipped[playerid][category]);
}
