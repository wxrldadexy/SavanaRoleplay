// Binco uses stock models. characters.skin is immutable, gActiveSkin is what is worn.
new gBincoEquipped[MAX_PLAYERS][6];
#include <savana_accessories>

#define BINCO_PRICE (250)
#define BINCO_WORLD (3000)
#define BINCO_PREVIEW (7000)
#define BINCO_INTERIOR (15)
#define BINCO_DOOR_X (207.6698)
#define BINCO_DOOR_Y (-110.6303)
#define BINCO_ENTRY_Y (BINCO_DOOR_Y+1.30)
#define BINCO_Z (1005.1328)
#define BINCO_RACK_Y (-100.4053)
#define BINCO_RACK_X (207.6252)
#define BINCO_FIT_X (216.9605)
#define BINCO_FIT_Y (-100.2985)
#define BINCO_FIT_Z (1005.2578)
#define gBincoDoors gPublicPos[1]
new gBincoBase[MAX_PLAYERS],gBincoCharacter[MAX_PLAYERS];
// Bits 0..311 for skins, 312..331 for up to four items per accessory category.
new gBincoOwned[MAX_PLAYERS][11];
new bool:gBincoFitting[MAX_PLAYERS],bool:gBincoHome[MAX_PLAYERS];
new gBincoPending[MAX_PLAYERS],gBincoOpenToken[MAX_PLAYERS];
new Float:gBincoReturn[MAX_PLAYERS][4],gBincoWorld[MAX_PLAYERS],gBincoInterior[MAX_PLAYERS];
new gBincoTab[MAX_PLAYERS],gBincoSelection[MAX_PLAYERS],gBincoRevision[MAX_PLAYERS];
new gBincoAngle[MAX_PLAYERS],gBincoLastOrbit[MAX_PLAYERS],gBincoLastAction[MAX_PLAYERS];

stock BincoStart()
{
    if(!DatabaseReady())return 0;
    return 1;
}
stock bool:BincoWorld(world,interior)
{
    return interior==BINCO_INTERIOR && world>BINCO_WORLD && world<=BINCO_WORLD+PUBLIC_SLOT_LIMIT && PublicPointActive(1,world-BINCO_WORLD-1);
}
stock bool:BincoPosition(world,interior,Float:x,Float:y,Float:z)
{
    return BincoWorld(world,interior) && floatabs(x-BINCO_DOOR_X)<20.0 && floatabs(y-BINCO_DOOR_Y)<24.0 && floatabs(z-BINCO_Z)<4.0;
}
stock BincoReset(playerid)
{
    if(gBincoPending[playerid])KillTimer(gBincoPending[playerid]);
    gBincoPending[playerid]=0;gBincoOpenToken[playerid]++;
    gBincoFitting[playerid]=false;
    gBincoCharacter[playerid]=0;
    gBincoBase[playerid]=0;
    gBincoLastAction[playerid]=0;
    gBincoLastOrbit[playerid]=0;
    for(new i;i<sizeof gBincoEquipped[];i++)gBincoEquipped[playerid][i]=0;
    for(new i;i<sizeof gBincoOwned[];i++)gBincoOwned[playerid][i]=0;
    AccessoriesClear(playerid);
}
stock BincoItemIndex(playerid,category,model)
{
    if(category==0)
    {
        if(model<0 || model>311 || !SkinAllowed(gGender[playerid],gBincoBase[playerid],model))return -1;
        return model;
    }
    if(category<1 || category>5 || model<=0 || AccessoryCategory(model)!=category)return -1;
    for(new i;i<4;i++)
        if(AccessoryModelAt(category,i)==model)return 312+(category-1)*4+i;
    return -1;
}
stock BincoMarkOwned(playerid,idx)
{
    gBincoOwned[playerid][idx/32] |= 1 << (idx%32);
}
stock bool:BincoOwns(playerid,idx)
{
    return idx>=0 && idx<332 && (gBincoOwned[playerid][idx/32] & (1 << (idx%32)))!=0;
}
stock BincoReadOffsets(row,Float:offsets[])
{
    cache_get_value_name_float(row,"off_x",offsets[0]);
    cache_get_value_name_float(row,"off_y",offsets[1]);
    cache_get_value_name_float(row,"off_z",offsets[2]);
    cache_get_value_name_float(row,"rot_x",offsets[3]);
    cache_get_value_name_float(row,"rot_y",offsets[4]);
    cache_get_value_name_float(row,"rot_z",offsets[5]);
    cache_get_value_name_float(row,"scale_x",offsets[6]);
    cache_get_value_name_float(row,"scale_y",offsets[7]);
    cache_get_value_name_float(row,"scale_z",offsets[8]);
    if(!AccessoryValuesValid(offsets))for(new j;j<9;j++)offsets[j]=0.0;
}
// Executed once after the selected character's complete profile has been read.
stock bool:BincoLoad(playerid)
{
    BincoReset(playerid);
    gBincoBase[playerid]=gActiveSkin[playerid];
    gBincoEquipped[playerid][0]=gActiveSkin[playerid];
    new starter=BincoItemIndex(playerid,0,gBincoBase[playerid]);
    if(starter>=0)BincoMarkOwned(playerid,starter);
    new query[220];
    mysql_format(gDB,query,sizeof query,"SELECT category,model,COALESCE(equipped,0) AS worn,off_x,off_y,off_z,rot_x,rot_y,rot_z,scale_x,scale_y,scale_z FROM character_clothing WHERE character_id=%d",gCharId[playerid]);
    new Cache:rows=mysql_query(gDB,query);
    if(rows==MYSQL_INVALID_CACHE || mysql_errno(gDB)!=0)
    {
        if(rows!=MYSQL_INVALID_CACHE)cache_delete(rows);
        return false;
    }
    for(new i,count=cache_num_rows();i<count;i++)
    {
        new category,model,worn;
        cache_get_value_name_int(i,"category",category);
        cache_get_value_name_int(i,"model",model);
        cache_get_value_name_int(i,"worn",worn);
        new idx=BincoItemIndex(playerid,category,model);
        if(idx<0)continue;
        BincoMarkOwned(playerid,idx);
        if(worn!=1)continue;
        gBincoEquipped[playerid][category]=model;
        if(category)BincoReadOffsets(i,gAccessoryTransform[playerid][category-1]);
    }
    cache_delete(rows);
    gActiveSkin[playerid]=gBincoEquipped[playerid][0];
    gBincoCharacter[playerid]=gCharId[playerid];
    return true;
}
stock bool:BincoSaveTransform(playerid,category,model,const Float:values[],bool:defaults=false)
{
    if(!CharacterReady(playerid) || MedicalBlocked(playerid) || gBincoCharacter[playerid]!=gCharId[playerid])return false;
    if(category<1 || category>5 || gBincoEquipped[playerid][category]!=model || !BincoOwns(playerid,BincoItemIndex(playerid,category,model)))return false;
    if(!defaults && !AccessoryValuesValid(values))return false;
    new query[512];
    mysql_format(gDB,query,sizeof query,"UPDATE character_clothing SET off_x=%f,off_y=%f,off_z=%f,rot_x=%f,rot_y=%f,rot_z=%f,scale_x=%f,scale_y=%f,scale_z=%f WHERE character_id=%d AND category=%d AND model=%d AND equipped=1",
        values[0],values[1],values[2],values[3],values[4],values[5],values[6],values[7],values[8],gCharId[playerid],category,model);
    if(!InvSQL(query))return false;
    for(new j;j<9;j++)gAccessoryTransform[playerid][category-1][j]=values[j];
    return true;
}

stock bool:BincoValid(playerid)
{
    return gBincoFitting[playerid] && gBincoCharacter[playerid]==gCharId[playerid] && gCharId[playerid]>0
        && InvCanOpen(playerid) && gBankReady[playerid] && gBankPhase[playerid]==BANK_CLOSED
        && gInvState[playerid]==INV_CLOSED && !gVehicleMode[playerid] && !gMarketBiz[playerid]
        && (gBincoHome[playerid]?(GetPlayerVirtualWorld(playerid)==gBincoWorld[playerid]&&GetPlayerInterior(playerid)==gBincoInterior[playerid]&&HouseRestore(playerid,gBincoWorld[playerid])):(GetPlayerVirtualWorld(playerid)==BINCO_PREVIEW+playerid&&GetPlayerInterior(playerid)==BINCO_INTERIOR));
}
stock BincoSnapshot(playerid)
{
    if(!BincoValid(playerid))return SavanaCefClose(playerid);
    new data[1280],entry[48],category=gBincoTab[playerid],count;
    format(data,sizeof data,"{\"rev\":%d,\"home\":%d,\"cash\":%d,\"bank\":%d,\"category\":%d,\"selected\":%d,\"items\":[",
        ++gBincoRevision[playerid],_:gBincoHome[playerid],gBankCash[playerid],gBankBalance[playerid],category,gBincoSelection[playerid]);
    new limit=category ? 4 : sizeof gBincoSkins;
    for(new i;i<limit;i++)
    {
        new model=category ? AccessoryModelAt(category,i) : gBincoSkins[i];
        if(category && !model)break;
        new idx=BincoItemIndex(playerid,category,model);
        if(idx<0)continue;
        new bool:owned=BincoOwns(playerid,idx);
        if(gBincoHome[playerid] && !owned)continue;
        // Keep large catalogues in a single small event. For clothing send
        // [model,owned] and send the common price and worn ID only once.
        if(!category)format(entry,sizeof entry,"%s[%d,%d]",count ? "," : "",model,_:owned);
        else format(entry,sizeof entry,"%s[%d,%d,%d,%d]",count ? "," : "",model,AccessoryPrice(model),_:owned,gBincoEquipped[playerid][category]==model);
        strcat(data,entry,sizeof data);
        count++;
    }
    if(!category)
    {
        format(entry,sizeof entry,"],\"price\":%d,\"worn\":%d}",BINCO_PRICE,gBincoEquipped[playerid][0]);
        strcat(data,entry,sizeof data);
    }
    else strcat(data,"]}",sizeof data);
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:binco",CEF_STR(data));
    return 1;
}
stock BincoNotice(playerid,const message[])
{
    BincoSnapshot(playerid);
    return SavanaCefNotice(playerid,message);
}
stock BincoFace(playerid)
{
    SetPlayerFacingAngle(playerid,float((180+gBincoAngle[playerid])%360));
    return 1;
}
stock BincoPreview(playerid,category,model)
{
    if(category)return AccessoryPreview(playerid,category,model);
    if(GetPlayerSkin(playerid)!=model)
    {
        SetPlayerSkin(playerid,model);
        AccessoriesRefresh(playerid);
    }
    if(gBincoHome[playerid])return 1;
    return BincoFace(playerid);
}
stock BincoOrbit(playerid,heading,revision)
{
    if(gBincoHome[playerid]||heading<0 || heading>359 || revision!=gBincoRevision[playerid])return 1;
    new now=GetTickCount();
    if(now-gBincoLastOrbit[playerid]<35 && gBincoLastOrbit[playerid])return 1;
    gBincoLastOrbit[playerid]=now;
    if(heading==gBincoAngle[playerid])return 1;
    gBincoAngle[playerid]=heading;
    return BincoFace(playerid);
}
stock bool:BincoLoadFit(playerid,category,model,Float:values[])
{
    new query[224];
    mysql_format(gDB,query,sizeof query,"SELECT off_x,off_y,off_z,rot_x,rot_y,rot_z,scale_x,scale_y,scale_z FROM character_clothing WHERE character_id=%d AND category=%d AND model=%d AND equipped=1",gCharId[playerid],category,model);
    new Cache:result=mysql_query(gDB,query);
    new bool:ok=result!=MYSQL_INVALID_CACHE && mysql_errno(gDB)==0 && cache_num_rows()==1;
    if(ok)BincoReadOffsets(0,values);
    if(result!=MYSQL_INVALID_CACHE)cache_delete(result);
    return ok;
}
// Check eligibility, ownership and payment again on the server. A duplicate
// insert must fail and roll back the wallet debit, never silently succeed.
stock BincoWear(playerid,category,model,action)
{
    new idx=BincoItemIndex(playerid,category,model);
    if(idx<0 || action<3 || action>6)return BincoSnapshot(playerid);
    new bool:buy=action==3 || action==4;
    if(buy ? (gBincoHome[playerid] || BincoOwns(playerid,idx)) : !BincoOwns(playerid,idx))return BincoSnapshot(playerid);
    if(action==6 && (!category || model!=gBincoEquipped[playerid][category]))return BincoSnapshot(playerid);
    new query[224],cash,bank,Float:values[9];
    if(!InvSQL("START TRANSACTION"))return BincoNotice(playerid,"Islem baslatilamadi.");
    new bool:ok=true;
    if(buy)
    {
        new price=category ? AccessoryPrice(model) : BINCO_PRICE;
        ok=price>0 && MarketWallet(playerid,cash,bank);
        if(ok)
        {
            if(action==3)cash-=price;
            else bank-=price;
            if(cash<0 || bank<0)
            {
                InvSQL("ROLLBACK");
                return BincoNotice(playerid,"Bakiye yetersiz.");
            }
            ok=MarketWriteWallet(playerid,cash,bank)&&GovernmentPost(playerid,price,"binco",gBincoWorld[playerid]-BINCO_WORLD);
        }
    }
    if(ok)
    {
        mysql_format(gDB,query,sizeof query,"UPDATE character_clothing SET equipped=NULL WHERE character_id=%d AND category=%d AND equipped=1",gCharId[playerid],category);
        ok=InvSQL(query,action==6 ? 1 : -1);
    }
    if(ok && buy)
    {
        mysql_format(gDB,query,sizeof query,"INSERT INTO character_clothing(character_id,category,model,equipped) VALUES(%d,%d,%d,1)",gCharId[playerid],category,model);
        ok=InvSQL(query,1);
    }
    else if(ok && action==5 && (category || model!=gBincoBase[playerid]))
    {
        mysql_format(gDB,query,sizeof query,"UPDATE character_clothing SET equipped=1 WHERE character_id=%d AND category=%d AND model=%d",gCharId[playerid],category,model);
        ok=InvSQL(query,1);
        if(ok && category)ok=BincoLoadFit(playerid,category,model,values);
    }
    if(!ok || !InvSQL("COMMIT"))
    {
        InvSQL("ROLLBACK");
        return BincoNotice(playerid,"Kayit tamamlanamadi.");
    }
    if(buy)
    {
        BincoMarkOwned(playerid,idx);
        MarketWalletHUD(playerid,cash,bank);
    }
    new worn=action==6 ? 0 : model;
    gBincoEquipped[playerid][category]=worn;
    gBincoSelection[playerid]=worn;
    if(category)
    {
        for(new i;i<9;i++)gAccessoryTransform[playerid][category-1][i]=values[i];
    }
    else
    {
        gActiveSkin[playerid]=worn;
        gSlotSkin[playerid][gCharSlot[playerid]-1]=worn;
    }
    BincoPreview(playerid,category,worn);
    return BincoSnapshot(playerid);
}
stock BincoAction(playerid,action,category,model,revision)
{
    if(revision!=gBincoRevision[playerid] || category<0 || category>5)return BincoSnapshot(playerid);
    new now=GetTickCount();
    if(gBincoLastAction[playerid] && now-gBincoLastAction[playerid]<65)return BincoSnapshot(playerid);
    gBincoLastAction[playerid]=now;
    if(gBincoHome[playerid] && !HouseRestore(playerid,gBincoWorld[playerid]))return SavanaCefClose(playerid);
    if(action==1)
    {
        new old=gBincoTab[playerid];
        if(!gBincoHome[playerid])BincoPreview(playerid,old,gBincoEquipped[playerid][old]);
        gBincoTab[playerid]=category;
        gBincoSelection[playerid]=gBincoEquipped[playerid][category];
        return BincoSnapshot(playerid);
    }
    if(category!=gBincoTab[playerid])return BincoSnapshot(playerid);
    new idx=BincoItemIndex(playerid,category,model);
    if(idx<0 || (gBincoHome[playerid] && !BincoOwns(playerid,idx)))return BincoSnapshot(playerid);
    if(action==2)
    {
        if(!gBincoHome[playerid]&&!BincoPreview(playerid,category,model))return BincoNotice(playerid,"Onizleme acilamadi.");
        gBincoSelection[playerid]=model;
        return BincoSnapshot(playerid);
    }
    if(model!=gBincoSelection[playerid])return BincoSnapshot(playerid);
    if(action>=3 && action<=6)return BincoWear(playerid,category,model,action);
    if(!category || model!=gBincoEquipped[playerid][category] || !BincoOwns(playerid,idx))return BincoSnapshot(playerid);
    if(action==7)
    {
        SavanaCefClose(playerid);
        if(!AccessoryEdit(playerid,category))SendClientMessage(playerid,COLOR_ERROR,"Binco | Duzenleme baslatilamadi.");
        return 1;
    }
    if(action==8)
    {
        new Float:defaults[9];
        if(!BincoSaveTransform(playerid,category,model,defaults,true))return BincoNotice(playerid,"Kayit tamamlanamadi.");
        AccessoryPreview(playerid,category,model);
    }
    return BincoSnapshot(playerid);
}

stock BincoMove(playerid,world,interior,Float:x,Float:y,Float:z,Float:angle)
{
    SetPlayerVirtualWorld(playerid,world);
    SetPlayerInterior(playerid,interior);
    SetPlayerPos(playerid,x,y,z);
    SetPlayerFacingAngle(playerid,angle);
    PositionRemember(playerid,x,y,z,angle,world,interior);
    SetCameraBehindPlayer(playerid);
    return 1;
}
stock BincoRelease(playerid)
{
    if(gBincoPending[playerid])KillTimer(gBincoPending[playerid]);
    gBincoPending[playerid]=0;gBincoOpenToken[playerid]++;
    if(!gBincoFitting[playerid])return 1;
    gBincoFitting[playerid]=false;
    if(!IsPlayerConnected(playerid) || !CharacterReady(playerid) || GetPlayerState(playerid)==PLAYER_STATE_WASTED)return 1;
    if(GetPlayerVirtualWorld(playerid)==BINCO_PREVIEW+playerid)
    {
        if(gBincoHome[playerid] && !HouseRestore(playerid,gBincoWorld[playerid]))
            BincoMove(playerid,0,0,SAVANA_SPAWN_X,SAVANA_SPAWN_Y,SAVANA_SPAWN_Z,0.0);
        else BincoMove(playerid,gBincoWorld[playerid],gBincoInterior[playerid],
            gBincoReturn[playerid][0],gBincoReturn[playerid][1],gBincoReturn[playerid][2],gBincoReturn[playerid][3]);
    }
    if(GetPlayerSkin(playerid)!=gActiveSkin[playerid])SetPlayerSkin(playerid,gActiveSkin[playerid]);
    AccessoriesRefresh(playerid);
    if(!gBincoHome[playerid]){SetCameraBehindPlayer(playerid);if(!MedicalBlocked(playerid))TogglePlayerControllable(playerid,true);}
    return 1;
}
stock BincoOpen(playerid,bool:home)
{
    if(!InvCanOpen(playerid) || gBincoCharacter[playerid]!=gCharId[playerid] || !gBankReady[playerid] ||
        gBankPhase[playerid]!=BANK_CLOSED || gInvState[playerid]!=INV_CLOSED || gItemAnimTimer[playerid] ||
        gVehicleMode[playerid] || gVehTest[playerid] || gMarketBiz[playerid] || AccessoryEditing(playerid) || CallMode(playerid))
    {
        if(home)return HouseNotice(playerid,"Once diger islemi tamamla.");
        return MarketNotice(playerid,"Once diger islemi tamamla.");
    }
    gBincoWorld[playerid]=GetPlayerVirtualWorld(playerid);
    gBincoInterior[playerid]=GetPlayerInterior(playerid);
    if(home)
    {
        if(!HouseRestore(playerid,gBincoWorld[playerid]))return HouseNotice(playerid,"Gardiroba erisim yok.");
    }
    else if(!BincoWorld(gBincoWorld[playerid],gBincoInterior[playerid]) ||
        !IsPlayerInRangeOfPoint(playerid,2.0,BINCO_RACK_X,BINCO_RACK_Y,BINCO_FIT_Z))return 1;
    if(home)SavanaCefClose(playerid);
    GetPlayerPos(playerid,gBincoReturn[playerid][0],gBincoReturn[playerid][1],gBincoReturn[playerid][2]);
    GetPlayerFacingAngle(playerid,gBincoReturn[playerid][3]);
    PositionCapture(playerid,true);
    gBincoHome[playerid]=home;
    gBincoFitting[playerid]=true;
    gBincoAngle[playerid]=0;
    gBincoTab[playerid]=0;
    gBincoSelection[playerid]=gBincoEquipped[playerid][0];
    if(home)return SavanaCefOpenMode(playerid,BINCO_MODE);
    TogglePlayerControllable(playerid,false);
    SetPlayerVirtualWorld(playerid,BINCO_PREVIEW+playerid);
    SetPlayerInterior(playerid,BINCO_INTERIOR);
    SetPlayerPos(playerid,BINCO_FIT_X,BINCO_FIT_Y,BINCO_FIT_Z);
    BincoPreview(playerid,0,gBincoEquipped[playerid][0]);
    SetPlayerCameraPos(playerid,BINCO_FIT_X-3.25,BINCO_FIT_Y,BINCO_FIT_Z+0.28);
    SetPlayerCameraLookAt(playerid,BINCO_FIT_X,BINCO_FIT_Y,BINCO_FIT_Z-0.05);
    gBincoPending[playerid]=SetTimerEx("BincoPreviewReady",600,false,"iiii",playerid,gGeneration[playerid],++gBincoOpenToken[playerid],0);
    if(!gBincoPending[playerid])return BincoRelease(playerid);
    return 1;
}
forward BincoPreviewReady(playerid,generation,token,attempt);
public BincoPreviewReady(playerid,generation,token,attempt)
{
    if(!IsPlayerConnected(playerid)||gGeneration[playerid]!=generation||gBincoOpenToken[playerid]!=token)return 1;
    gBincoPending[playerid]=0;
    if(!gBincoFitting[playerid])return 1;
    if(gCefOpen[playerid]||MedicalBlocked(playerid)||LawRestricted(playerid)||(gBincoHome[playerid]&&!HouseRestore(playerid,gBincoWorld[playerid])))
        return BincoRelease(playerid);
    if(BincoValid(playerid))
    {
        printf("[SAVANA][WARDROBE] player=%d home=%d preview ready",playerid,_:gBincoHome[playerid]);
        return SavanaCefOpenMode(playerid,BINCO_MODE);
    }
    if(attempt<4)
    {
        gBincoPending[playerid]=SetTimerEx("BincoPreviewReady",400,false,"iiii",playerid,generation,token,attempt+1);
        if(gBincoPending[playerid])return 1;
    }
    printf("[SAVANA][WARDROBE] player=%d state=%d world=%d interior=%d preview failed",playerid,_:GetPlayerState(playerid),GetPlayerVirtualWorld(playerid),GetPlayerInterior(playerid));
    SendClientMessage(playerid,COLOR_INFO,"Savana | Gardirob onizleme acilamadi. Tekrar deneyin.");
    return BincoRelease(playerid);
}
stock BincoHouse(playerid,s)
{
    if(s<0 || GetPlayerVirtualWorld(playerid)!=HOUSE_WORLD+gHouse[s][H_ID] || !HouseAccess(playerid,s))
        return HouseNotice(playerid,"Gardirobu yalnizca yetkili oldugun evin icinde acabilirsin.");
    new world=GetPlayerVirtualWorld(playerid);
    SavanaCefClose(playerid);
    if(!SetTimerEx("BincoHouseOpenLater",350,false,"iii",playerid,gGeneration[playerid],world))return SendClientMessage(playerid,COLOR_INFO,"Savana | Gardirob acilamadi.");
    return 1;
}
forward BincoHouseOpenLater(playerid,generation,world);
public BincoHouseOpenLater(playerid,generation,world)
{
    if(!IsPlayerConnected(playerid)||gGeneration[playerid]!=generation||!CharacterReady(playerid)||gCefOpen[playerid]||GetPlayerVirtualWorld(playerid)!=world||!HouseRestore(playerid,world))return 1;
    if(gBincoCharacter[playerid]!=gCharId[playerid]&&!BincoLoad(playerid))return SendClientMessage(playerid,COLOR_INFO,"Savana | Gardirob yuklenemedi.");
    return BincoOpen(playerid,true);
}
stock BincoInteract(playerid)
{
    if(!InvCanOpen(playerid) || !AdminIdle(playerid))return 0;
    new world=GetPlayerVirtualWorld(playerid),interior=GetPlayerInterior(playerid);
    if(BincoWorld(world,interior))
    {
        new i=world-BINCO_WORLD-1;
        if(IsPlayerInRangeOfPoint(playerid,2.0,gShopExit[1][0],gShopExit[1][1],gShopExit[1][2]))
            {BincoMove(playerid,0,0,gBincoDoors[i][0],gBincoDoors[i][1],gBincoDoors[i][2],180.0);return TransitionBegin(playerid);}
        if(IsPlayerInRangeOfPoint(playerid,2.0,BINCO_RACK_X,BINCO_RACK_Y,BINCO_FIT_Z))return BincoOpen(playerid,false);
        return 1;
    }
    if(world!=0 || interior!=0)return 0;
    for(new i;i<PUBLIC_SLOT_LIMIT;i++)
        if(PublicPointActive(1,i)&&IsPlayerInRangeOfPoint(playerid,2.2,gBincoDoors[i][0],gBincoDoors[i][1],gBincoDoors[i][2]))
            {new Float:x,Float:y,Float:z,Float:a;ShopEntryPose(1,x,y,z,a);BincoMove(playerid,BINCO_WORLD+1+i,BINCO_INTERIOR,x,y,z,a);return TransitionBegin(playerid);}
    return 0;
}


stock ShopExitCommand(playerid,const cmdtext[])
{
    new kind=-1;
    if(!strcmp(cmdtext,"/mcikis",true))kind=0;
    else if(!strcmp(cmdtext,"/bcikis",true))kind=1;
    else return 0;
    if(AdminLevel(playerid)<ADMIN_MOD||!CharacterReady(playerid)||!AdminIdle(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||TransitionActive(playerid)||!DatabaseReady())return AdminNotice(playerid,"Yetkili ve ilgili magaza icinde yaya olmalisin.");
    if((kind==0&&(!gMarketInside[playerid]||MarketNear(playerid)!=gMarketInside[playerid]))||(kind==1&&!BincoWorld(GetPlayerVirtualWorld(playerid),GetPlayerInterior(playerid))))return AdminNotice(playerid,"Ilgili magaza icinde olmalisin.");
    new Float:x,Float:y,Float:z,Float:a;GetPlayerPos(playerid,x,y,z);GetPlayerFacingAngle(playerid,a);
    if(!ShopExitValid(kind,x,y,z,a))return AdminNotice(playerid,"Cikis noktasi magaza siniri disinda.");
    new q[360],detail[128];mysql_format(gDB,q,sizeof q,"INSERT INTO public_shop_exits(kind,x,y,z,angle) VALUES(%d,%f,%f,%f,%f) ON DUPLICATE KEY UPDATE x=VALUES(x),y=VALUES(y),z=VALUES(z),angle=VALUES(angle)",kind,x,y,z,a);
    format(detail,sizeof detail,"%f %f %f %f",x,y,z,a);
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"Veritabani mesgul.");
    if(!InvSQL(q)||!AdminAudit(playerid,playerid,kind?"bcikis":"mcikis",kind,0,detail)||!InvSQL("COMMIT"))return AdminRollback(playerid,"Cikis kaydedilemedi.");
    gShopExit[kind][0]=x;gShopExit[kind][1]=y;gShopExit[kind][2]=z;gShopExit[kind][3]=a;
    return AdminNotice(playerid,"Cikis ve giris yonu kalici kaydedildi; ayri sanal dunyalar korunur.");
}
