// v0.24: one serial per character, one serial per container; all movements committed atomically.
stock bool:ArmoryLog(serial,actor,target,const action[],kind=0,id=0)
{
    new q[320];mysql_format(gDB,q,sizeof q,"INSERT INTO weapon_history(serial_id,actor_id,target_id,action,storage_kind,storage_id) VALUES(%d,%d,%d,'%e',%d,%d)",serial,gCharId[actor],gCharId[target],action,kind,id);
    return serial>0&&InvSQL(q,1);
}
stock bool:ArmoryStorageRead(kind,id,&serial,&model,&ammo)
{
    serial=0;model=0;ammo=0;
    if(!kind)return true;
    new q[384];mysql_format(gDB,q,sizeof q,"SELECT COALESCE((SELECT id FROM character_weapons WHERE storage_kind=%d AND storage_id=%d),0) AS serial,COALESCE((SELECT model FROM character_weapons WHERE storage_kind=%d AND storage_id=%d),0) AS model,COALESCE((SELECT ammo FROM armory_storage WHERE kind=%d AND storage_id=%d),0) AS ammo",kind,id,kind,id,kind,id);
    new Cache:r=mysql_query(gDB,q);
    new bool:ok=r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1;
    if(ok){cache_get_value_name_int(0,"serial",serial);cache_get_value_name_int(0,"model",model);cache_get_value_name_int(0,"ammo",ammo);}
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    return ok&&ammo>=0&&ammo<=100;
}
stock bool:ArmoryEmpty(kind,id)
{
    new serial,model,ammo;
    return ArmoryStorageRead(kind,id,serial,model,ammo)&&!serial&&!ammo;
}
stock bool:ArmoryCanMove(item)
{
    #pragma unused item
    return false;
}
stock ArmoryRefresh(kind,id,actor)
{
    for(new i,limit=PlayerSlotLimit();i<limit;i++)
        if(i!=actor&&gInvState[i]==INV_OPEN&&gInvStorageKind[i]==kind&&gInvStorageId[i]==id&&IsPlayerConnected(i))SavanaCefSnapshot(i);
    return 1;
}
stock ArmoryGive(playerid,target,item,amount)
{
    if(!ArmoryCanMove(item)||!InvNearPlayer(playerid,target)||gCharId[playerid]==gCharId[target]||gInvState[target]==INV_LOADING||gItemAnimTimer[target]||CallMode(target)||amount<1||amount>100||(item==_:INV_WEAPON&&amount!=1))return InvNotice(playerid,"Gecersiz ekipman devri.");
    WeaponHolster(playerid);WeaponHolster(target);
    if(!InvSQL("START TRANSACTION"))return InvNotice(playerid,"Veritabani mesgul.");
    if(!InvSeedSync(target)||!InvReadRows(playerid,true)||!InvReadRows(target,true)||!gInvQuantity[target][_:INV_LICENSE]||gInvQuantity[playerid][item]<amount||gInvQuantity[target][item]+amount>(item==_:INV_WEAPON?1:100)||InvWeight(target)+amount*gInvGrams[item]>INV_CAPACITY)return InvFinish(playerid,false,"",target);
    if(item==_:INV_WEAPON)
    {
        new serial,model,q[256];
        if(!WeaponInfo(playerid,model,serial))return InvFinish(playerid,false,"",target);
        mysql_format(gDB,q,sizeof q,"UPDATE character_weapons SET character_id=%d WHERE id=%d AND character_id=%d AND storage_kind=0",gCharId[target],serial,gCharId[playerid]);
        if(!InvSQL(q,1)||!ArmoryLog(serial,playerid,target,"transfer"))return InvFinish(playerid,false,"",target);
    }
    return InvFinish(playerid,InvAdjust(playerid,item,-amount)&&InvAdjust(target,item,amount),"Ekipman devredildi.",target);
}
stock ArmoryMove(playerid,kind,id,slot,item,amount,direction)
{
    // InvStorageTransfer checks live authorization and physical proximity before entering.
    if(!ArmoryCanMove(item)||amount<1||amount>100||(item==_:INV_WEAPON&&amount!=1))return InvNotice(playerid,"Gecersiz ekipman miktari.");
    WeaponHolster(playerid);
    if(!InvSQL("START TRANSACTION"))return InvNotice(playerid,"Veritabani mesgul.");
    new serial,model,ammo,q[320],delta=direction==1?amount:-amount;
    if(!InvReadRows(playerid,true)||!ArmoryStorageRead(kind,id,serial,model,ammo)||gInvQuantity[playerid][item]-delta<0||gInvQuantity[playerid][item]-delta>(item==_:INV_WEAPON?1:100)||InvWeight(playerid)-delta*gInvGrams[item]>INV_CAPACITY||(!gInvQuantity[playerid][_:INV_LICENSE]&&direction==2))return InvStorageResult(playerid,false,"Ekipman veya kapasite yetersiz.");
    if(item==_:INV_WEAPON)
    {
        if(direction==1)
        {
            if(serial||!WeaponInfo(playerid,model,serial))return InvStorageResult(playerid,false,"Depoda veya uzerinde gecerli silah yok.");
            mysql_format(gDB,q,sizeof q,"UPDATE character_weapons SET storage_kind=%d,storage_id=%d WHERE id=%d AND character_id=%d AND storage_kind=0",kind,id,serial,gCharId[playerid]);
        }
        else
        {
            if(!serial)return InvStorageResult(playerid,false,"Depoda silah yok.");
            mysql_format(gDB,q,sizeof q,"UPDATE character_weapons SET character_id=%d,storage_kind=0,storage_id=NULL WHERE id=%d AND storage_kind=%d AND storage_id=%d",gCharId[playerid],serial,kind,id);
        }
        if(!InvSQL(q,1)||!ArmoryLog(serial,playerid,playerid,direction==1?"store":"retrieve",kind,id))return InvStorageResult(playerid,false,"Silah kaydi degistirilemedi.");
    }
    else
    {
        if(ammo+delta<0||ammo+delta>100)return InvStorageResult(playerid,false,"Muhimmat kapasitesi yetersiz.");
        mysql_format(gDB,q,sizeof q,"INSERT INTO armory_storage(kind,storage_id,ammo) VALUES(%d,%d,%d) ON DUPLICATE KEY UPDATE ammo=VALUES(ammo)",kind,id,ammo+delta);
        if(!InvSQL(q))return InvStorageResult(playerid,false,"Muhimmat kaydedilemedi.");
    }
    // Existing ordinary trunk slots can occupy up to 50kg; include both new item weights.
    if(kind==2&&direction==1)
    {
        new normal[3],weight=0;
        if(slot<0||!VehicleTrunkRead(slot,normal,true))return InvStorageResult(playerid,false,"Bagaj okunamadi.");
        for(new i;i<3;i++)weight+=normal[i]*gInvGrams[i];
        if(weight+(item==_:INV_WEAPON?1500:(serial?1500:0))+(ammo+(item==_:INV_AMMO?delta:0))*15>50000)return InvStorageResult(playerid,false,"Bagaj kapasitesi dolu.");
    }
    if(!InvAdjust(playerid,item,-delta)||!InvSQL("COMMIT"))return InvStorageResult(playerid,false,"Ekipman islemi basarisiz.");
    ArmoryRefresh(kind,id,playerid);
    return InvStorageResult(playerid,true,"Ekipman kaydedildi.");
}

