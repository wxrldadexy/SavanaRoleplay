// v0.7 vehicle system. Runtime IDs are never accepted as purchase authority.
#define VEH_LIMIT (300)
#define VEH_PER_CHAR (5)
#define VEH_CATALOGUE (6)
#define VEH_TEST_WORLD (5000)
#define VEH_BUYBACK_X (545.9221)
#define VEH_BUYBACK_Y (-1292.5021)
#define VEH_BUYBACK_Z (17.2422)
#define VEH_DEALER_X (539.0)
#define VEH_DEALER_Y (-1292.5)
#define VEH_DEALER_Z (17.2)
#define VEH_DELIVERY_X (548.0)
#define VEH_DELIVERY_Y (-1282.0)
#define VEH_DELIVERY_Z (17.2)
#define VEH_ORBIT_INITIAL (125)
#define VEH_FUEL_X (1942.3)
#define VEH_FUEL_Y (-1776.0)
#define VEH_FUEL_Z (13.4)
#define VEH_FUEL_PRICE (2)
#define VEH_REPAIR_PRICE (250)
#define VEH_BREAK_HEALTH (150.0)
#define VEH_NATIVE_FLOOR (300.0)
#define gFuelStations gPublicPos[2]
#define gRepairStations gPublicPos[5]
// The fixed physical garage blockers are independent of public service points.
new const Float:gRepairDoors[][4]={{2071.4800,-1831.4200,14.5625,0.0000},{1024.9800,-1029.3500,33.1953,90.0000},{488.2800,-1734.7000,12.3906,90.0000},{-1904.5300,277.9000,42.9531,90.0000},{-1786.8100,1209.4200,25.8359,0.0000},{-2425.7300,1027.9900,52.2812,90.0000},{1968.7400,2162.4900,12.0938,90.0000},{-1420.5500,2591.1600,57.7422,90.0000},{-100.0000,1111.4100,21.6406,0.0000},{720.0200,-462.5200,16.8594,0.0000},{2644.8600,-2039.2300,14.0391,90.0000},{1041.3500,-1025.9300,32.6719,0.0000},{-2716.3500,217.4800,5.3828,0.0000},{-1935.8600,239.5300,35.3516,90.0000},{2386.6600,1043.6000,11.5938,0.0000},{1843.37,-1856.32,13.875,90.0},{2006.0,2303.73,11.3125,90.0},{2006.0,2317.60,11.3125,90.0}};

// Outward-facing normal for each fixed doorway; marker moves never move the blocker.
new const Float:gRepairNormal[][2]={{1.0,0.0},{0.0,-1.0},{0.0,1.0},{0.0,-1.0},{1.0,0.0},{0.0,1.0},{0.0,1.0},{0.0,1.0},{1.0,0.0},{1.0,0.0},{0.0,1.0},{1.0,0.0},{1.0,0.0},{0.0,-1.0},{1.0,0.0},{0.0,1.0},{0.0,-1.0},{0.0,1.0}};
new gRepairGuardTick[MAX_PLAYERS];
new const gVehModels[VEH_CATALOGUE]={401,405,426,489,560,562};
new const gVehPrices[VEH_CATALOGUE]={900,4500,6500,11000,18500,22000};
new const gVehNames[VEH_CATALOGUE][]={"Bravura","Sentinel","Premier","Rancher","Sultan","Elegy"};
new const gVehColors[]={0,1,3,7,16,44}; // City paint service preset indices
enum E_VEH_DATA {
    V_DB, V_OWNER, V_PLATE, V_ID, V_MODEL, V_C1, V_C2,
    Float:V_X,Float:V_Y,Float:V_Z,Float:V_A,Float:V_FUEL,Float:V_KM,Float:V_HP,
    V_LOCK,V_ENGINE,V_LIGHT,V_BOOT,V_HOOD,V_OPEN_DOORS,V_OPEN_WINDOWS,V_PANELS,V_DOORS,V_LIGHTD,V_TIRES,
    V_CITY_WHEEL,V_CITY_IMPOUND,V_PARKED,V_TAX_SEIZED, bool:V_DIRTY
}
new gVehicles[VEH_LIMIT][E_VEH_DATA];
new gVehOpTimer[MAX_PLAYERS],gVehOpToken[MAX_PLAYERS],gVehOpKind[MAX_PLAYERS],gVehOpId[MAX_PLAYERS];
stock bool:VehicleTimedBusy(playerid){return gVehOpKind[playerid]!=0;}

new gVehRuntimeSlot[MAX_VEHICLES+1]; // slot + 1, zero means unmanaged
new gVehTimer,gVehTicks,gVehSafetyTimer;
new gVehFlashTimer[VEH_LIMIT],gVehFlashToken[VEH_LIMIT],gVehFlashSteps[VEH_LIMIT];
new bool:gVehOtherKnown[MAX_VEHICLES+1],Float:gVehOtherHP[MAX_VEHICLES+1],gVehOtherModel[MAX_VEHICLES+1];
new gVehSampleTick[MAX_VEHICLES+1];
forward VehicleSafetyTick();
forward VehicleFlashStep(slot,vid,token);
new bool:gVehReady;
new gVehSelected[MAX_PLAYERS],gVehColor[MAX_PLAYERS],gVehRevision[MAX_PLAYERS],gVehManaged[MAX_PLAYERS];
new gVehOrbit[MAX_PLAYERS],gVehOrbitTick[MAX_PLAYERS];
new bool:gVehReturnReady[MAX_PLAYERS];
new Float:gVehReturnXYZ[MAX_PLAYERS][4],gVehReturnWorld[MAX_PLAYERS],gVehReturnInterior[MAX_PLAYERS];
new gVehFuelDialogGen[MAX_PLAYERS],gVehFuelDialogId[MAX_PLAYERS];
#define VEH_FUEL_DIALOG (4934)
#define VEH_SELL_DIALOG (4936)
new gVehSellId[MAX_PLAYERS],gVehSellGen[MAX_PLAYERS];
new gVehTest[MAX_PLAYERS],gVehTestTimer[MAX_PLAYERS],gVehTestToken[MAX_PLAYERS];
new gVehDriverSlot[MAX_PLAYERS]={-1,...};
forward VehicleTick();
stock bool:VehicleTesting(playerid) { return gVehTest[playerid]!=0; }
forward VehicleTestTimeout(playerid,generation,token);
stock VehicleNotice(playerid,const message[])
{
    new custom[180];SavanaText(message,message,custom,sizeof custom);
    SendClientMessage(playerid,COLOR_INFO,"Savana | %s",custom);
    SavanaCefNotice(playerid,custom);
    return 1;
}
stock VehicleCatalogue(model)
{
    for (new i; i<VEH_CATALOGUE; i++) if (gVehModels[i]==model) return i;
    return -1;
}
stock VehicleSlot(vehicleid)
{
    if (vehicleid<=0 || vehicleid>MAX_VEHICLES) return -1;
    new slot=gVehRuntimeSlot[vehicleid]-1;
    if(slot>=0&&slot<VEH_LIMIT&&gVehicles[slot][V_DB]&&gVehicles[slot][V_ID]==vehicleid)return slot;
    return -1;
}
stock VehicleFreeSlot()
{
    for (new i; i<VEH_LIMIT; i++) if (!gVehicles[i][V_DB]) return i;
    return -1;
}
stock bool:VehiclePositionValid(Float:x,Float:y,Float:z,Float:a)
{
    return x>=-3000.0 && x<=3000.0 && y>=-3000.0 && y<=3000.0 && z>=-50.0 && z<=1000.0 && a>=0.0 && a<=360.0;
}
stock VehicleApply(slot)
{
    new vid=gVehicles[slot][V_ID];
    if (!IsValidVehicle(vid)) return 0;
    if(gVehicles[slot][V_HP]<VEH_BREAK_HEALTH)gVehicles[slot][V_ENGINE]=0;
    new light=gVehicles[slot][V_LIGHT];
    if(gVehFlashSteps[slot]>0&&gVehFlashSteps[slot]%2==0)light=!light;
    SetVehicleParamsEx(vid,gVehicles[slot][V_ENGINE],light,0,gVehicles[slot][V_LOCK],gVehicles[slot][V_HOOD],gVehicles[slot][V_BOOT],0);
    return 1;
}
// Flash the existing light state without changing the driver's saved selection.
stock VehicleFlashCancel(slot)
{
    if(gVehFlashTimer[slot])KillTimer(gVehFlashTimer[slot]);
    gVehFlashTimer[slot]=0;gVehFlashSteps[slot]=0;gVehFlashToken[slot]++;
    return 1;
}
stock VehicleFlashLock(slot)
{
    VehicleFlashCancel(slot);
    gVehFlashSteps[slot]=gVehicles[slot][V_LOCK]?4:2;
    VehicleApply(slot);
    gVehFlashTimer[slot]=SetTimerEx("VehicleFlashStep",300,true,"iii",slot,gVehicles[slot][V_ID],gVehFlashToken[slot]);
    if(!gVehFlashTimer[slot]){VehicleFlashCancel(slot);VehicleApply(slot);}
    return 1;
}
public VehicleFlashStep(slot,vid,token)
{
    if(slot<0||slot>=VEH_LIMIT||gVehFlashToken[slot]!=token)return 1;
    if(VehicleSlot(vid)!=slot){VehicleFlashCancel(slot);return 1;}
    if(--gVehFlashSteps[slot]<=0)VehicleFlashCancel(slot);
    return VehicleApply(slot);
}
stock Float:VehicleNativeHealth(Float:hp)
{
    return hp<VEH_NATIVE_FLOOR?VEH_NATIVE_FLOOR:hp;
}
stock VehicleBreakMessage(playerid)
{
    new message[144]="Aracın bozuldu, çok fazla hasar almış durumda tamir kiti kullan veya çekici çağır.";
    RPChatTurkish(message);
    return VehicleNotice(playerid,message);
}
stock VehicleBreakNotify(vehicleid)
{
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(IsPlayerConnected(i)&&CharacterReady(i)&&GetPlayerState(i)==PLAYER_STATE_DRIVER&&GetPlayerVehicleID(i)==vehicleid)VehicleBreakMessage(i);
    return 1;
}
// GTA engine fire starts below 250. Maintain a native reserve, while
// storing genuine RP damage independently in V_HP and the database.
stock VehicleSampleHealth(slot)
{
    new vid=gVehicles[slot][V_ID],Float:nativeHp;
    if(!IsValidVehicle(vid)||!GetVehicleHealth(vid,nativeHp))return 0;
    new Float:old=gVehicles[slot][V_HP],Float:expected=VehicleNativeHealth(old);
    if(nativeHp<expected-0.05)
    {
        gVehicles[slot][V_HP]=old-(expected-nativeHp);
        if(gVehicles[slot][V_HP]<0.0)gVehicles[slot][V_HP]=0.0;
        gVehicles[slot][V_DIRTY]=true;
        // Preserve body, wheel, door and light damage: only native engine HP is adjusted.
        if(nativeHp<VEH_NATIVE_FLOOR)SetVehicleHealth(vid,VEH_NATIVE_FLOOR);
    }
    if(gVehicles[slot][V_HP]<VEH_BREAK_HEALTH)
    {
        new bool:crossed=old>=VEH_BREAK_HEALTH;
        if(crossed||gVehicles[slot][V_ENGINE])
        {
            gVehicles[slot][V_ENGINE]=0;VehicleApply(slot);SetVehicleVelocity(vid,0.0,0.0,0.0);
        }
        if(crossed){VehicleBreakNotify(vid);VehicleSave(slot);}
    }
    return 1;
}
stock VehicleSafetyReset(vid)
{
    if(vid>0&&vid<=MAX_VEHICLES){gVehOtherKnown[vid]=false;gVehOtherHP[vid]=1000.0;gVehOtherModel[vid]=0;gVehSampleTick[vid]=0;}
    return 1;
}
stock VehicleSafetyCheck(vid)
{
    if(vid<=0||vid>MAX_VEHICLES||!IsValidVehicle(vid))return 0;
    new now=GetTickCount();if(gVehSampleTick[vid]&&now-gVehSampleTick[vid]<150)return 1;
    gVehSampleTick[vid]=now;
    new slot=VehicleSlot(vid);if(slot>=0)return VehicleSampleHealth(slot);
    new Float:hp;if(!GetVehicleHealth(vid,hp))return 0;
    new model=GetVehicleModel(vid);
    new bool:initial=!gVehOtherKnown[vid]||gVehOtherModel[vid]!=model;
    if(initial||hp>=999.9)
    {
        gVehOtherKnown[vid]=true;gVehOtherModel[vid]=model;gVehOtherHP[vid]=hp>1000.0?1000.0:hp;
        if(gVehOtherHP[vid]<0.0)gVehOtherHP[vid]=0.0;
        if(hp<VEH_NATIVE_FLOOR)SetVehicleHealth(vid,VEH_NATIVE_FLOOR);
    }
    new Float:old=initial?1000.0:gVehOtherHP[vid];
    new Float:expected=VehicleNativeHealth(old);
    if(!initial&&hp<expected-0.05)
    {
        gVehOtherHP[vid]=old-(expected-hp);if(gVehOtherHP[vid]<0.0)gVehOtherHP[vid]=0.0;
        if(hp<VEH_NATIVE_FLOOR)SetVehicleHealth(vid,VEH_NATIVE_FLOOR);
    }
    if(gVehOtherHP[vid]<VEH_BREAK_HEALTH)
    {
        new engine,lights,alarm,doors,bonnet,boot,objective;
        GetVehicleParamsEx(vid,engine,lights,alarm,doors,bonnet,boot,objective);
        if(engine!=0||old>=VEH_BREAK_HEALTH){SetVehicleParamsEx(vid,0,lights,alarm,doors,bonnet,boot,objective);SetVehicleVelocity(vid,0.0,0.0,0.0);}
        if(old>=VEH_BREAK_HEALTH)VehicleBreakNotify(vid);
    }
    return 1;
}
public VehicleSafetyTick()
{
    for(new vid=1;vid<=MAX_VEHICLES;vid++)
    {
        if(IsValidVehicle(vid))VehicleSafetyCheck(vid);
        else if(gVehOtherKnown[vid]||gVehSampleTick[vid])VehicleSafetyReset(vid);
    }
    return 1;
}
// Keep only open trunks, sorted so overlapping vehicles use the same priority as before.
// This is a candidate list, never an access grant. Each read and transfer rechecks the slot.
new gOpenTrunks[VEH_LIMIT],gOpenTrunkCount;
stock VehicleSetTrunk(slot,bool:opened)
{
    if(gVehicles[slot][V_BOOT]==_:opened)return;
    new at;
    while(at<gOpenTrunkCount && gOpenTrunks[at]<slot)at++;
    if(opened)
    {
        for(new j=gOpenTrunkCount;j>at;j--)gOpenTrunks[j]=gOpenTrunks[j-1];
        gOpenTrunks[at]=slot;
        gOpenTrunkCount++;
    }
    else
    {
        gOpenTrunkCount--;
        for(new j=at;j<gOpenTrunkCount;j++)gOpenTrunks[j]=gOpenTrunks[j+1];
    }
    gVehicles[slot][V_BOOT]=_:opened;
}
stock VehicleRestore(slot)
{
    new vid=gVehicles[slot][V_ID],plate[16];
    if (!IsValidVehicle(vid)) return 0;
    SetVehicleVirtualWorld(vid,0);
    SetVehiclePos(vid,gVehicles[slot][V_X],gVehicles[slot][V_Y],gVehicles[slot][V_Z]);
    SetVehicleZAngle(vid,gVehicles[slot][V_A]);
    ChangeVehicleColours(vid,gVehicles[slot][V_C1],gVehicles[slot][V_C2]);
    VehicleFlashCancel(slot);VehicleSafetyReset(vid);
    SetVehicleHealth(vid,VehicleNativeHealth(gVehicles[slot][V_HP]));
    UpdateVehicleDamageStatus(vid,VEHICLE_PANEL_STATUS:gVehicles[slot][V_PANELS],VEHICLE_DOOR_STATUS:gVehicles[slot][V_DOORS],VEHICLE_LIGHT_STATUS:gVehicles[slot][V_LIGHTD],VEHICLE_TIRE_STATUS:gVehicles[slot][V_TIRES]);
    format(plate,sizeof plate,"SVN%05d",gVehicles[slot][V_PLATE]);
    SetVehicleNumberPlate(vid,plate);
    gVehicles[slot][V_ENGINE]=0;gVehicles[slot][V_LIGHT]=0;VehicleSetTrunk(slot,false);gVehicles[slot][V_HOOD]=0;gVehicles[slot][V_OPEN_DOORS]=0;gVehicles[slot][V_OPEN_WINDOWS]=0;
    SetVehicleParamsCarDoors(vid,0,0,0,0);SetVehicleParamsCarWindows(vid,1,1,1,1);
    CityVehicleFit(slot);return VehicleApply(slot);
}
stock bool:VehicleCreateSlot(slot)
{
    if (VehicleCatalogue(gVehicles[slot][V_MODEL])<0 || gVehicles[slot][V_TAX_SEIZED]) return false;
    new vid=CreateVehicle(gVehicles[slot][V_MODEL],gVehicles[slot][V_X],gVehicles[slot][V_Y],gVehicles[slot][V_Z],gVehicles[slot][V_A],gVehicles[slot][V_C1],gVehicles[slot][V_C2],-1);
    if (vid<=0 || vid>MAX_VEHICLES) return false;
    gVehicles[slot][V_ID]=vid;gVehRuntimeSlot[vid]=slot+1;
    VehicleRestore(slot);
    return true;
}
stock bool:VehicleWrite(slot)
{
    new query[768];
    mysql_format(gDB,query,sizeof query,"UPDATE character_vehicles SET x=%f,y=%f,z=%f,angle=%f,fuel=%f,mileage=%f,health=%f,roleplay_health=%f,locked=%d,panels=%d,doors=%d,lights=%d,tires=%d WHERE id=%d",
        gVehicles[slot][V_X],gVehicles[slot][V_Y],gVehicles[slot][V_Z],gVehicles[slot][V_A],gVehicles[slot][V_FUEL],gVehicles[slot][V_KM],VehicleNativeHealth(gVehicles[slot][V_HP]),gVehicles[slot][V_HP],gVehicles[slot][V_LOCK],gVehicles[slot][V_PANELS],gVehicles[slot][V_DOORS],gVehicles[slot][V_LIGHTD],gVehicles[slot][V_TIRES],gVehicles[slot][V_DB]);
    return InvSQL(query);
}
stock VehicleSave(slot)
{
    if (!gVehicles[slot][V_DB] || !gVehicles[slot][V_DIRTY] || !DatabaseReady()) return 1;
    if (VehicleWrite(slot)) gVehicles[slot][V_DIRTY]=false;
    return 1;
}
stock VehicleCapture(slot,bool:moving)
{
    new vid=gVehicles[slot][V_ID],Float:x,Float:y,Float:z,Float:a,Float:hp;
    if (gVehicles[slot][V_CITY_IMPOUND] || !IsValidVehicle(vid)) return 1;
    GetVehiclePos(vid,x,y,z);GetVehicleZAngle(vid,a);VehicleSafetyCheck(vid);hp=gVehicles[slot][V_HP];
    if (!VehiclePositionValid(x,y,z,a)) return 1;
    new Float:dx=x-gVehicles[slot][V_X],Float:dy=y-gVehicles[slot][V_Y],Float:dz=z-gVehicles[slot][V_Z];
    new Float:distanceSquared=dx*dx+dy*dy+dz*dz;
    if (moving && distanceSquared<=22500.0 && gVehicles[slot][V_ENGINE])
    {
        new Float:distance=floatsqroot(distanceSquared);
        gVehicles[slot][V_KM]+=distance/1000.0;
        gVehicles[slot][V_FUEL]-=distance/1000.0*1.25+0.003;
        if (gVehicles[slot][V_FUEL]<=0.0)
        {
            gVehicles[slot][V_FUEL]=0.0;gVehicles[slot][V_ENGINE]=0;VehicleApply(slot);
        }
        gVehicles[slot][V_DIRTY]=true;
    }
    new VEHICLE_PANEL_STATUS:panels,VEHICLE_DOOR_STATUS:doors,VEHICLE_LIGHT_STATUS:lights,VEHICLE_TIRE_STATUS:tires;
    GetVehicleDamageStatus(vid,panels,doors,lights,tires);
    if (distanceSquared>0.0001 || floatabs(a-gVehicles[slot][V_A])>0.1 || floatabs(hp-gVehicles[slot][V_HP])>0.1 || _:panels!=gVehicles[slot][V_PANELS] || _:doors!=gVehicles[slot][V_DOORS] || _:lights!=gVehicles[slot][V_LIGHTD] || _:tires!=gVehicles[slot][V_TIRES]) gVehicles[slot][V_DIRTY]=true;
    gVehicles[slot][V_X]=x;gVehicles[slot][V_Y]=y;gVehicles[slot][V_Z]=z;gVehicles[slot][V_A]=a;
    gVehicles[slot][V_HP]=hp>1000.0 ? 1000.0 : hp;
    gVehicles[slot][V_PANELS]=_:panels;gVehicles[slot][V_DOORS]=_:doors;gVehicles[slot][V_LIGHTD]=_:lights;gVehicles[slot][V_TIRES]=_:tires;
    return 1;
}
// Database UNIQUE constraint is the authority. Retry bounded random candidates.
stock VehicleAllocatePlate(id)
{
    new query[160],number;
    for(new attempt;attempt<32;attempt++)
    {
        number=random(90000)+10000;
        mysql_format(gDB,query,sizeof query,"INSERT IGNORE INTO vehicle_plates(vehicle_id,plate_number) VALUES(%d,%d)",id,number);
        if(InvSQL(query,1))return number;
    }
    return 0;
}
// Actual stock door model IDs, in the same order as the map coordinates above.
new const gRepairOriginalModels[]={5422,5856,6400,11319,10182,9625,7891,3294,3294,13028,5340,5779,10575,11313,9093,5043,7709,7707};
// Physical opening sizes (width, height, floor offset) from model collision AABBs.
// Replacement models have independent IDs; no removed native door is recreated.
// Position offsets compensate for each model's different local origin. Oversized
// panels sit behind the facade and align their lower edge with the opening.
new const Float:gRepairDoorBounds[][3]={
    {4.2031,4.0391,-2.0156}, // 5422
    {4.2031,4.0391,-2.0078}, // 5856
    {4.5234,4.6484,-2.3203}, // 6400
    {7.2375,5.8195,-2.9060}, // 11319
    {6.5078,3.4219,-1.7109}, // 10182
    {7.4688,5.7891,-2.8906}, // 9625
    {7.2375,4.5547,-2.2715}, // 7891
    {7.2375,5.8195,-2.9046}, // 3294
    {7.2375,5.8195,-2.9046}, // 3294
    {4.5320,3.8237,-1.9172}, // 13028
    {7.0234,3.1094,-1.5469}, // 5340
    {5.2420,3.1463,-1.5697}, // 5779
    {6.9278,3.9555,-1.9763}, // 10575
    {6.9278,3.9555,-1.9687}, // 11313
    {7.3750,3.5547,-1.7734}, // 9093
    {4.0,3.0,-1.50},{5.0,3.0,-1.50},{5.0,3.0,-1.50}
};
new const gRepairStaticModels[]={10150,10150,10154,8957,10246,2885,8957,8957,8957,11416,5061,1508,3055,3055,8948,1508,1508,1508};
new const Float:gRepairStaticPlacement[][4]={
    {0.0117,-0.0039,0.0156,0.0}, // 5422 -> 10150
    {0.0117,0.0156,0.0234,90.0}, // 5856 -> 10150
    {0.0000,-0.0639,0.4688,90.0}, // 6400 -> 10154
    {0.0108,0.0050,-0.0002,90.0}, // 11319 -> 8957
    {-0.0248,0.0039,0.0234,0.0}, // 10182 -> 10246
    {0.0131,-0.3295,3.8202,180.0}, // 9625 -> 2885
    {0.0247,-0.2630,0.6191,90.0}, // 7891 -> 8957
    {0.0010,-0.0033,0.0012,90.0}, // 3294 -> 8957
    {-0.0033,-0.0010,0.0012,0.0}, // 3294 -> 8957
    {-0.1148,0.0031,0.1825,0.0}, // 13028 -> 11416
    {-0.0078,-0.0078,0.0703,90.0}, // 5340 -> 5061
    {0.0,0.0,0.115,0.0}, // 5779 -> independent solid shutter
    {-0.1678,-0.0287,0.2218,90.0}, // 10575 -> 3055
    {0.0327,0.0772,0.2294,180.0}, // 11313 -> 3055
    {0.0078,-0.0039,0.0000,0.0}, // 9093 -> 8948
    {0.0,0.0,0.185,90.0},{0.0,0.0,0.185,90.0},{0.0,0.0,0.185,90.0}
};
new gGarageObjects[sizeof gRepairDoors],gGarageRevision[sizeof gRepairDoors];
new Float:gGaragePose[sizeof gRepairDoors][6];
stock bool:GaragePoseValid(i,Float:x,Float:y,Float:z,Float:rx,Float:ry,Float:rz)
{
    return i>=0&&i<sizeof gRepairDoors&&PositionValid(x,y,z,rz,0,0)&&rx>=-360.0&&rx<=360.0&&ry>=-360.0&&ry<=360.0&&floatabs(x-gRepairDoors[i][0])<=5.0&&floatabs(y-gRepairDoors[i][1])<=5.0&&floatabs(z-gRepairDoors[i][2])<=5.0;
}
stock VehicleRemoveVanillaGarageDoors(playerid)
{
    for(new i;i<sizeof gRepairDoors;i++)
        RemoveBuildingForPlayer(playerid,gRepairOriginalModels[i],gRepairDoors[i][0],gRepairDoors[i][1],gRepairDoors[i][2],5.0);
    return 1;
}
stock bool:VehicleGarageBlockers()
{
    for(new i;i<sizeof gRepairDoors;i++)
    {
        for(new j;j<3;j++)gGaragePose[i][j]=gRepairDoors[i][j]+gRepairStaticPlacement[i][j];
        gGaragePose[i][3]=0.0;gGaragePose[i][4]=0.0;gGaragePose[i][5]=gRepairStaticPlacement[i][3];
    }
    new Cache:r=mysql_query(gDB,"SELECT door_id,x,y,z,rx,ry,rz FROM garage_door_overrides");
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return false;}
    for(new row,rows=cache_num_rows();row<rows;row++)
    {
        new id,Float:v[6];cache_get_value_name_int(row,"door_id",id);id--;
        cache_get_value_name_float(row,"x",v[0]);cache_get_value_name_float(row,"y",v[1]);cache_get_value_name_float(row,"z",v[2]);
        cache_get_value_name_float(row,"rx",v[3]);cache_get_value_name_float(row,"ry",v[4]);cache_get_value_name_float(row,"rz",v[5]);
        if(!GaragePoseValid(id,v[0],v[1],v[2],v[3],v[4],v[5])){cache_delete(r);return false;}
        for(new j;j<6;j++)gGaragePose[id][j]=v[j];
    }
    cache_delete(r);
    for(new i;i<sizeof gRepairDoors;i++)
    {
        gGarageObjects[i]=CreateObject(gRepairStaticModels[i],gGaragePose[i][0],gGaragePose[i][1],gGaragePose[i][2],gGaragePose[i][3],gGaragePose[i][4],gGaragePose[i][5],80.0);
        if(gGarageObjects[i]==INVALID_OBJECT_ID)return false;
    }
    return true;
}
stock VehicleStart()
{
    gVehReady=false;
    if (!DatabaseReady()) return 0;
    ManualVehicleEngineAndLights();
    new Cache:result=mysql_query(gDB,"SELECT v.*, COALESCE(p.plate_number,0) AS plate_number,COALESCE(v.roleplay_health,v.health) AS rp_health FROM character_vehicles v LEFT JOIN vehicle_plates p ON p.vehicle_id=v.id WHERE v.retired=0 ORDER BY v.id LIMIT 301");
    if (result==MYSQL_INVALID_CACHE || mysql_errno(gDB)!=0){if(result!=MYSQL_INVALID_CACHE)cache_delete(result);return 0;}
    new rows=cache_num_rows(),bool:ok=rows<=VEH_LIMIT;
    if (ok) for (new i; i<rows; i++)
    {
        cache_get_value_name_int(i,"id",gVehicles[i][V_DB]);cache_get_value_name_int(i,"owner_character_id",gVehicles[i][V_OWNER]);cache_get_value_name_int(i,"plate_number",gVehicles[i][V_PLATE]);
        cache_get_value_name_int(i,"model",gVehicles[i][V_MODEL]);cache_get_value_name_int(i,"color1",gVehicles[i][V_C1]);cache_get_value_name_int(i,"color2",gVehicles[i][V_C2]);
        cache_get_value_name_float(i,"x",gVehicles[i][V_X]);cache_get_value_name_float(i,"y",gVehicles[i][V_Y]);cache_get_value_name_float(i,"z",gVehicles[i][V_Z]);cache_get_value_name_float(i,"angle",gVehicles[i][V_A]);
        cache_get_value_name_float(i,"fuel",gVehicles[i][V_FUEL]);cache_get_value_name_float(i,"mileage",gVehicles[i][V_KM]);cache_get_value_name_float(i,"rp_health",gVehicles[i][V_HP]);cache_get_value_name_int(i,"locked",gVehicles[i][V_LOCK]);
        cache_get_value_name_int(i,"parked",gVehicles[i][V_PARKED]);cache_get_value_name_int(i,"tax_seized",gVehicles[i][V_TAX_SEIZED]);
        cache_get_value_name_int(i,"city_wheel",gVehicles[i][V_CITY_WHEEL]);cache_get_value_name_int(i,"city_impound",gVehicles[i][V_CITY_IMPOUND]);
        cache_get_value_name_int(i,"panels",gVehicles[i][V_PANELS]);cache_get_value_name_int(i,"doors",gVehicles[i][V_DOORS]);cache_get_value_name_int(i,"lights",gVehicles[i][V_LIGHTD]);cache_get_value_name_int(i,"tires",gVehicles[i][V_TIRES]);
        if (!VehiclePositionValid(gVehicles[i][V_X],gVehicles[i][V_Y],gVehicles[i][V_Z],gVehicles[i][V_A])  ) {ok=false;break;}
    }
    cache_delete(result);
    if(!ok)return 0;
    for(new i;i<rows;i++)
    {
        if(!gVehicles[i][V_PLATE])gVehicles[i][V_PLATE]=VehicleAllocatePlate(gVehicles[i][V_DB]);
        if(!gVehicles[i][V_PLATE]||(!gVehicles[i][V_PARKED]&&!gVehicles[i][V_TAX_SEIZED]&&!VehicleCreateSlot(i)))return 0;
    }
    CreatePickup(1239,1,VEH_BUYBACK_X,VEH_BUYBACK_Y,VEH_BUYBACK_Z,0);
    new buybackCaption[80],buybackLabel[160];SavanaText("marker.buyback","Sisteme arac sat",buybackCaption,sizeof buybackCaption);
    format(buybackLabel,sizeof buybackLabel,"Savana Motors | %s (%%50)\nY - Arac sat",buybackCaption);
    Create3DTextLabel(buybackLabel,0xD2B578FF,VEH_BUYBACK_X,VEH_BUYBACK_Y,VEH_BUYBACK_Z+0.6,12.0,0);
    CreatePickup(1239,1,VEH_DEALER_X,VEH_DEALER_Y,VEH_DEALER_Z,0);
    Create3DTextLabel("Savana Motors | Y - Galeri",0xD2B578FF,VEH_DEALER_X,VEH_DEALER_Y,VEH_DEALER_Z+0.5,25.0,0);
    if(!VehicleGarageBlockers())return 0;
    gVehTimer=SetTimer("VehicleTick",1000,true);
    gVehSafetyTimer=SetTimer("VehicleSafetyTick",250,true);
    gVehReady=gVehTimer!=0&&gVehSafetyTimer!=0;
    return gVehReady;
}
stock VehicleStop()
{
    if (gVehTimer) KillTimer(gVehTimer);
    if(gVehSafetyTimer)KillTimer(gVehSafetyTimer);gVehSafetyTimer=0;
    for(new i;i<VEH_LIMIT;i++)VehicleFlashCancel(i);
    gVehTimer=0;gVehReady=false;
    for (new i; i<VEH_LIMIT; i++) if (gVehicles[i][V_DB]) {VehicleCapture(i,false);VehicleSave(i);}
}
stock bool:VehicleHasKey(playerid,slot)
{
    if (!CharacterReady(playerid) || slot<0 || slot>=VEH_LIMIT || !gVehicles[slot][V_DB]) return false;
    if (gVehicles[slot][V_OWNER]==gCharId[playerid]) return true;
    new query[150];
    mysql_format(gDB,query,sizeof query,"SELECT 1 FROM vehicle_key_items WHERE vehicle_id=%d AND character_id=%d LIMIT 1",gVehicles[slot][V_DB],gCharId[playerid]);
    new Cache:result=mysql_query(gDB,query);
    new bool:ok=result!=MYSQL_INVALID_CACHE && mysql_errno(gDB)==0 && cache_num_rows()==1;
    if (result!=MYSQL_INVALID_CACHE) cache_delete(result);
    return ok;
}
stock bool:VehicleNearSlot(playerid,slot)
{
    if (slot<0 || slot>=VEH_LIMIT || !gVehicles[slot][V_DB] || gVehicles[slot][V_CITY_IMPOUND] || GetPlayerVirtualWorld(playerid)!=0 || GetPlayerInterior(playerid)!=0 || !IsValidVehicle(gVehicles[slot][V_ID])) return false;
    if ((GetPlayerState(playerid)==PLAYER_STATE_DRIVER||GetPlayerState(playerid)==PLAYER_STATE_PASSENGER) && GetPlayerVehicleID(playerid)==gVehicles[slot][V_ID]) return true;
    if (GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT) return false;
    new Float:x,Float:y,Float:z;GetVehiclePos(gVehicles[slot][V_ID],x,y,z);
    return IsPlayerInRangeOfPoint(playerid,5.0,x,y,z);
}
stock bool:VehicleStationary(slot)
{
    if(slot<0||slot>=VEH_LIMIT||!gVehicles[slot][V_DB]||!IsValidVehicle(gVehicles[slot][V_ID]))return false;
    new Float:x,Float:y,Float:z;GetVehicleVelocity(gVehicles[slot][V_ID],x,y,z);
    return floatabs(x)+floatabs(y)+floatabs(z)<=0.01;
}
stock bool:VehicleRepairZoneGuard(playerid)
{
    if(!CharacterReady(playerid)||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return false;
    new PLAYER_STATE:playerState=GetPlayerState(playerid);
    if(playerState!=PLAYER_STATE_ONFOOT&&playerState!=PLAYER_STATE_DRIVER)return false;
    new now=GetTickCount();
    if(now-gRepairGuardTick[playerid]<60)return false;
    gRepairGuardTick[playerid]=now;
    new Float:x,Float:y,Float:z;
    GetPlayerPos(playerid,x,y,z);
    for(new i;i<sizeof gRepairDoors;i++)
    {
        if(floatabs(x-gRepairDoors[i][0])>16.0||floatabs(y-gRepairDoors[i][1])>16.0)continue;
        new Float:floorZ=gRepairDoors[i][2]+gRepairDoorBounds[i][2];
        if(z<floorZ-12.0||z>floorZ+gRepairDoorBounds[i][1]+0.6)continue;
        new Float:dx=x-gRepairDoors[i][0],Float:dy=y-gRepairDoors[i][1],Float:nx=gRepairNormal[i][0],Float:ny=gRepairNormal[i][1];
        new Float:depth=dx*nx+dy*ny,Float:across=dx*ny-dy*nx;
        new Float:front=0.15;
        if(playerState==PLAYER_STATE_DRIVER)
        {
            new vid=GetPlayerVehicleID(playerid);new Float:vX,Float:vY,Float:vZ;
            if(!IsValidVehicle(vid))continue;
            GetVehicleVelocity(vid,vX,vY,vZ);
            if(vX*nx+vY*ny < -0.005)front=3.0;
        }
        if(depth>front||depth< -9.0||floatabs(across)>gRepairDoorBounds[i][0]*0.5+0.55)continue;
        new Float:outX=gRepairDoors[i][0]+nx*5.5,Float:outY=gRepairDoors[i][1]+ny*5.5,Float:outZ=floorZ+1.1;
        if(playerState==PLAYER_STATE_DRIVER)
        {
            new vid=GetPlayerVehicleID(playerid);
            if(!IsValidVehicle(vid))return false;
            SetVehicleVelocity(vid,0.0,0.0,0.0);SetVehiclePos(vid,outX,outY,outZ);SetCameraBehindPlayer(playerid);
        }
        else SetPlayerPos(playerid,outX,outY,outZ);
        VehicleNotice(playerid,"Tamirhane kapali. Disarida /aractamir kullanin.");
        return true;
    }
    return false;
}
stock bool:VehicleFuelNear(playerid,slot)
{
    if(!VehicleNearSlot(playerid,slot)||!VehicleStationary(slot)||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return false;
    new Float:x,Float:y,Float:z;GetVehiclePos(gVehicles[slot][V_ID],x,y,z);
    // Each /benzinekle defines an actual pump point, independent of the minimap.
    for(new i;i<PUBLIC_SLOT_LIMIT;i++)if(PublicPointActive(2,i)&&IsPlayerInRangeOfPoint(playerid,5.0,gFuelStations[i][0],gFuelStations[i][1],gFuelStations[i][2])&&
        floatsqroot(floatpower(x-gFuelStations[i][0],2.0)+floatpower(y-gFuelStations[i][1],2.0)+floatpower(z-gFuelStations[i][2],2.0))<=5.0)return true;
    return false;
}
stock VehicleRepairPoint(playerid,slot,Float:radius=10.0)
{
    if(!VehicleNearSlot(playerid,slot)||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return -1;
    new Float:x,Float:y,Float:z;GetVehiclePos(gVehicles[slot][V_ID],x,y,z);
    new nearest=-1,Float:best=radius*radius;
    for(new i;i<PUBLIC_SLOT_LIMIT;i++)if(PublicPointActive(5,i)&&floatabs(z-gRepairStations[i][2])<=6.0)
    {
        new Float:dx=x-gRepairStations[i][0],Float:dy=y-gRepairStations[i][1],Float:dist=dx*dx+dy*dy;
        if(dist<=best){best=dist;nearest=i;}
    }
    return nearest;
}
stock bool:VehicleRepairStopped(slot)
{
    if(slot<0||!IsValidVehicle(gVehicles[slot][V_ID]))return false;
    new Float:x,Float:y,Float:z;GetVehicleVelocity(gVehicles[slot][V_ID],x,y,z);
    return x*x+y*y+z*z<=0.0009;
}
stock bool:VehicleServiceNear(playerid,slot)
{
    return VehicleRepairPoint(playerid,slot)>=0&&VehicleRepairStopped(slot);
}
stock bool:VehicleTrunkNear(playerid,slot)
{
    if(!InvCanOpen(playerid)||!VehicleNearSlot(playerid,slot)||!VehicleStationary(slot)||!gVehicles[slot][V_BOOT]||gVehicles[slot][V_ENGINE])return false;
    new vid=gVehicles[slot][V_ID],Float:x,Float:y,Float:z,Float:a,Float:px,Float:py,Float:pz;
    GetVehiclePos(vid,x,y,z);GetVehicleZAngle(vid,a);GetPlayerPos(playerid,px,py,pz);
    new Float:dx=floatsin(a,degrees),Float:dy=-floatcos(a,degrees);
    return (px-x)*dx+(py-y)*dy>1.0 && IsPlayerInRangeOfPoint(playerid,1.65,x+dx*2.6,y+dy*2.6,z);
}
stock VehicleNearest(playerid)
{
    new PLAYER_STATE:playerState=GetPlayerState(playerid);
    if (playerState==PLAYER_STATE_DRIVER||playerState==PLAYER_STATE_PASSENGER) return VehicleSlot(GetPlayerVehicleID(playerid));
    if (playerState!=PLAYER_STATE_ONFOOT || GetPlayerVirtualWorld(playerid)!=0 || GetPlayerInterior(playerid)!=0) return -1;
    new best=-1,Float:bestSquared=5.0*5.0,Float:px,Float:py,Float:pz;
    GetPlayerPos(playerid,px,py,pz);
    for (new i; i<VEH_LIMIT; i++)
    {
        if (!gVehicles[i][V_DB] || !IsValidVehicle(gVehicles[i][V_ID])) continue;
        new Float:x,Float:y,Float:z;GetVehiclePos(gVehicles[i][V_ID],x,y,z);
        new Float:dSquared=(x-px)*(x-px)+(y-py)*(y-py)+(z-pz)*(z-pz);
        if (dSquared<bestSquared) {best=i;bestSquared=dSquared;}
    }
    return best;
}
stock bool:VehicleModalFree(playerid)
{
    return gVehReady && CharacterReady(playerid) && !SavanaCefMenuBusy(playerid) && !gVehicleMode[playerid] && !gMarketBiz[playerid] && gInvState[playerid]==INV_CLOSED && gBankPhase[playerid]==BANK_CLOSED && !gItemAnimTimer[playerid] && !gVehTest[playerid];
}
stock bool:VehicleDealerNear(playerid)
{
    return InvCanOpen(playerid) && GetPlayerVirtualWorld(playerid)==0 && GetPlayerInterior(playerid)==0 && IsPlayerInRangeOfPoint(playerid,5.0,VEH_DEALER_X,VEH_DEALER_Y,VEH_DEALER_Z);
}
stock bool:VehicleRememberReturn(playerid)
{
    gVehReturnReady[playerid]=false;
    GetPlayerPos(playerid,gVehReturnXYZ[playerid][0],gVehReturnXYZ[playerid][1],gVehReturnXYZ[playerid][2]);
    GetPlayerFacingAngle(playerid,gVehReturnXYZ[playerid][3]);
    gVehReturnWorld[playerid]=GetPlayerVirtualWorld(playerid);
    gVehReturnInterior[playerid]=GetPlayerInterior(playerid);
    if(!PositionRemember(playerid,gVehReturnXYZ[playerid][0],gVehReturnXYZ[playerid][1],gVehReturnXYZ[playerid][2],gVehReturnXYZ[playerid][3],gVehReturnWorld[playerid],gVehReturnInterior[playerid]) || !PositionSave(playerid))return false;
    gVehReturnReady[playerid]=true;
    return true;
}
stock VehicleReturn(playerid)
{
    if(gVehReturnReady[playerid])
    {
        SetPlayerVirtualWorld(playerid,gVehReturnWorld[playerid]);SetPlayerInterior(playerid,gVehReturnInterior[playerid]);
        SetPlayerPos(playerid,gVehReturnXYZ[playerid][0],gVehReturnXYZ[playerid][1],gVehReturnXYZ[playerid][2]);
        SetPlayerFacingAngle(playerid,gVehReturnXYZ[playerid][3]);
        PositionRemember(playerid,gVehReturnXYZ[playerid][0],gVehReturnXYZ[playerid][1],gVehReturnXYZ[playerid][2],gVehReturnXYZ[playerid][3],gVehReturnWorld[playerid],gVehReturnInterior[playerid]);
        gVehReturnReady[playerid]=false;
    }
    SetCameraBehindPlayer(playerid);TogglePlayerControllable(playerid,true);
    return 1;
}
new gVehNativePreview[MAX_PLAYERS],gVehPreviewPanels[MAX_PLAYERS][17];
stock VehiclePreviewPanelsRelease(playerid)
{
    for(new i;i<17;i++)if(gVehPreviewPanels[playerid][i]){DestroyPlayerObject(playerid,gVehPreviewPanels[playerid][i]-1);gVehPreviewPanels[playerid][i]=0;}
    return 1;
}
stock VehiclePreviewPanel(playerid,index,Float:x,Float:y,Float:z,Float:ry,Float:rz,colour)
{
    new objectid=CreatePlayerObject(playerid,19377,x,y,z,0.0,ry,rz,60.0);
    if(objectid==INVALID_OBJECT_ID)return 0;
    gVehPreviewPanels[playerid][index]=objectid+1;
    SetPlayerObjectMaterial(playerid,objectid,0,-1,"none","none",colour);return 1;
}
stock VehiclePreviewPanels(playerid)
{
    if(gVehPreviewPanels[playerid][0])return 1;
    new index;
    for(new x=-1;x<=1;x++)for(new y=-1;y<=1;y++)
        VehiclePreviewPanel(playerid,index++,VEH_DELIVERY_X+float(x)*9.5,VEH_DELIVERY_Y+float(y)*9.5,VEH_DELIVERY_Z-0.92,90.0,0.0,0xFF343A3B);
    for(new i=-1;i<=0;i++)
    {
        new Float:o=float(i)*10.0+5.0;
        VehiclePreviewPanel(playerid,index++,VEH_DELIVERY_X+o,VEH_DELIVERY_Y-10.0,VEH_DELIVERY_Z+3.8,0.0,90.0,0xFF3E4546);
        VehiclePreviewPanel(playerid,index++,VEH_DELIVERY_X+o,VEH_DELIVERY_Y+10.0,VEH_DELIVERY_Z+3.8,0.0,90.0,0xFF3E4546);
        VehiclePreviewPanel(playerid,index++,VEH_DELIVERY_X-10.0,VEH_DELIVERY_Y+o,VEH_DELIVERY_Z+3.8,0.0,0.0,0xFF3E4546);
        VehiclePreviewPanel(playerid,index++,VEH_DELIVERY_X+10.0,VEH_DELIVERY_Y+o,VEH_DELIVERY_Z+3.8,0.0,0.0,0xFF3E4546);
    }
    return 1;
}
stock VehiclePreviewRelease(playerid)
{
    new vid=gVehNativePreview[playerid];
    VehiclePreviewPanelsRelease(playerid);gVehNativePreview[playerid]=0;
    if(vid&&IsValidVehicle(vid))DestroyVehicle(vid);
    if(vid&&IsPlayerConnected(playerid)&&GetPlayerVirtualWorld(playerid)==VEH_TEST_WORLD+playerid)
    {
        SetPlayerVirtualWorld(playerid,0);SetCameraBehindPlayer(playerid);
        if(!MedicalBlocked(playerid)&&!LawRestricted(playerid)&&!TransitionActive(playerid)&&GetPlayerState(playerid)==PLAYER_STATE_ONFOOT)TogglePlayerControllable(playerid,true);
    }
    return 1;
}
stock VehiclePreviewPose(playerid)
{
    new heading=gVehOrbit[playerid];
    SetPlayerCameraPos(playerid,VEH_DELIVERY_X+floatsin(float(heading),degrees)*7.0,VEH_DELIVERY_Y+floatcos(float(heading),degrees)*7.0,VEH_DELIVERY_Z+2.6);
    SetPlayerCameraLookAt(playerid,VEH_DELIVERY_X,VEH_DELIVERY_Y,VEH_DELIVERY_Z+0.35);
    return 1;
}
stock bool:VehiclePreviewCreate(playerid,cat,color)
{
    new vid=CreateVehicle(gVehModels[cat],VEH_DELIVERY_X,VEH_DELIVERY_Y,VEH_DELIVERY_Z,0.0,color,color,-1);
    if(vid<=0||vid==INVALID_VEHICLE_ID)return false;
    SetVehicleVirtualWorld(vid,VEH_TEST_WORLD+playerid);
    SetVehicleParamsEx(vid,0,0,0,1,0,0,0);
    new old=gVehNativePreview[playerid];gVehNativePreview[playerid]=vid;
    if(old&&IsValidVehicle(old))DestroyVehicle(old);
    SetPlayerVirtualWorld(playerid,VEH_TEST_WORLD+playerid);TogglePlayerControllable(playerid,false);VehiclePreviewPanels(playerid);
    VehiclePreviewPose(playerid);return true;
}
stock VehicleClose(playerid,bool:returnPlayer=true)
{
    new mode=gVehicleMode[playerid];
    if(mode==4)VehiclePreviewRelease(playerid);
    gVehicleMode[playerid]=0;gVehRevision[playerid]++;
    SavanaCefVehicleClose(playerid);
    if(mode==4&&returnPlayer)gVehReturnReady[playerid]=false;
    return 1;
}
stock VehicleTestEnd(playerid,bool:returnPlayer)
{
    new vid=gVehTest[playerid];
    gVehTest[playerid]=0;gVehTestToken[playerid]++;
    if (gVehTestTimer[playerid]) KillTimer(gVehTestTimer[playerid]);
    gVehTestTimer[playerid]=0;
    if (vid && IsValidVehicle(vid))
    {
        if (returnPlayer && IsPlayerConnected(playerid) && IsPlayerInAnyVehicle(playerid) && GetPlayerVehicleID(playerid)==vid) RemovePlayerFromVehicle(playerid);
        DestroyVehicle(vid);
    }
    if (vid && returnPlayer && IsPlayerConnected(playerid) && CharacterReady(playerid) && GetPlayerState(playerid)!=PLAYER_STATE_WASTED)
    {
        VehicleReturn(playerid);VehicleNotice(playerid,"Test surusu tamamlandi.");
    }
    return 1;
}
stock VehicleReset(playerid)
{
    VehicleTestEnd(playerid,false);
    VehicleClose(playerid,false);
    gVehReturnReady[playerid]=false;gVehFuelDialogId[playerid]=0;gVehSellId[playerid]=0;gRepairGuardTick[playerid]=0;
    gVehDriverSlot[playerid]=-1;gVehManaged[playerid]=-1;gVehSelected[playerid]=0;gVehColor[playerid]=0;
}
stock bool:VehicleBuybackNear(playerid)
{
    return GetPlayerState(playerid)==PLAYER_STATE_DRIVER&&GetPlayerVirtualWorld(playerid)==0&&GetPlayerInterior(playerid)==0&&IsPlayerInRangeOfPoint(playerid,7.0,VEH_BUYBACK_X,VEH_BUYBACK_Y,VEH_BUYBACK_Z);
}
stock bool:VehicleModalValid(playerid,mode)
{
    if (!CharacterReady(playerid) || gVehicleMode[playerid]!=mode || !gVehReady || gMarketBiz[playerid] || gInvState[playerid]!=INV_CLOSED || gBankPhase[playerid]!=BANK_CLOSED) return false;
    if(mode==4)return gVehNativePreview[playerid]&&IsValidVehicle(gVehNativePreview[playerid])&&InvCanOpen(playerid)&&GetPlayerInterior(playerid)==0&&GetPlayerVirtualWorld(playerid)==VEH_TEST_WORLD+playerid&&IsPlayerInRangeOfPoint(playerid,5.0,VEH_DEALER_X,VEH_DEALER_Y,VEH_DEALER_Z);
    if(mode==BUYBACK_MODE){
        new slot=gVehManaged[playerid];
        return VehicleBuybackNear(playerid)&&VehicleStationary(slot)&&VehicleNearSlot(playerid,slot)&&gVehicles[slot][V_OWNER]==gCharId[playerid];
    }
    return mode==5 && VehicleStationary(gVehManaged[playerid]) && VehicleNearSlot(playerid,gVehManaged[playerid]) && (VehicleHasKey(playerid,gVehManaged[playerid])||GetPlayerState(playerid)==PLAYER_STATE_PASSENGER);
}
stock VehicleGallery(playerid)
{
    if (!VehicleModalFree(playerid) || !VehicleDealerNear(playerid) || !gBankReady[playerid]) return VehicleNotice(playerid,"Galeri markerina yaklasin, cuzdani ve diger menuleri kontrol edin.");
    gVehicleMode[playerid]=4;gVehSelected[playerid]=0;gVehColor[playerid]=0;
    gVehOrbit[playerid]=VEH_ORBIT_INITIAL;gVehOrbitTick[playerid]=0;
    if(!VehiclePreviewCreate(playerid,0,0)){gVehicleMode[playerid]=0;return VehicleNotice(playerid,"Arac on izlemesi olusturulamadi.");}
    return SavanaCefVehicleShow(playerid,4);
}
// Absolute camera heading, 0..359, never vehicle position/ownership or database state.
stock VehicleOrbit(playerid,heading,revision)
{
    if (!VehicleModalValid(playerid,4) || revision!=gVehRevision[playerid] || heading<0 || heading>359) return 1;
    new now=GetTickCount();
    if (gVehOrbitTick[playerid] && now-gVehOrbitTick[playerid]<40) return 1;
    gVehOrbitTick[playerid]=now;
    gVehOrbit[playerid]=heading;
    return VehiclePreviewPose(playerid);
}
stock bool:VehicleTrunkRead(slot,qty[],bool:lockRows)
{
    new query[192];
    mysql_format(gDB,query,sizeof query,"SELECT item_id,quantity FROM vehicle_trunk WHERE vehicle_id=%d ORDER BY item_id%s",gVehicles[slot][V_DB],lockRows ? " FOR UPDATE" : "");
    new Cache:result=mysql_query(gDB,query);
    new bool:ok=result!=MYSQL_INVALID_CACHE && mysql_errno(gDB)==0 && cache_num_rows()==3;
    if (ok) for (new i; i<3; i++)
    {
        new item;cache_get_value_name_int(i,"item_id",item);cache_get_value_name_int(i,"quantity",qty[i]);
        if (item!=i+1 || qty[i]<0 || qty[i]>100) ok=false;
    }
    if (result!=MYSQL_INVALID_CACHE) cache_delete(result);
    return ok;
}
stock VehicleSnapshot(playerid)
{
    new mode=gVehicleMode[playerid],data[768];
    if (!VehicleModalValid(playerid,mode)) return VehicleClose(playerid);
    gVehRevision[playerid]++;
    if (mode==4)
    {
        format(data,sizeof data,"{\"mode\":4,\"selected\":%d,\"color\":%d,\"bank\":%d,\"cash\":%d,\"heading\":%d,\"revision\":%d}",gVehSelected[playerid],gVehColor[playerid],gBankBalance[playerid],gBankCash[playerid],gVehOrbit[playerid],gVehRevision[playerid]);
    }
    else if(mode==BUYBACK_MODE)
    {
        new slot=gVehManaged[playerid],cat=VehicleCatalogue(gVehicles[slot][V_MODEL]);
        if(cat<0)return VehicleClose(playerid);
        format(data,sizeof data,"{\"mode\":19,\"model\":\"%s\",\"plate\":%d,\"price\":%d,\"revision\":%d}",gVehNames[cat],gVehicles[slot][V_PLATE],gVehPrices[cat]/2,gVehRevision[playerid]);
    }
    else
    {
        new slot=gVehManaged[playerid],cat=VehicleCatalogue(gVehicles[slot][V_MODEL]);
        if (cat<0) return VehicleClose(playerid);
        VehicleCapture(slot,false);
        format(data,sizeof data,"{\"mode\":5,\"outside\":%d,\"seat\":%d,\"owner\":%d,\"name\":\"%s\",\"id\":%d,\"plate\":%d,\"engine\":%d,\"lock\":%d,\"lights\":%d,\"boot\":%d,\"hood\":%d,\"doors\":%d,\"windows\":%d,\"rear\":%d,\"fuel\":%d,\"km\":%f,\"health\":%d,\"service\":%d,\"fuelPrice\":%d,\"repairPrice\":%d,\"missing\":%d,\"damaged\":%d,\"revision\":%d}",
            _:(GetPlayerState(playerid)==PLAYER_STATE_ONFOOT),GetPlayerVehicleSeat(playerid),_:(gVehicles[slot][V_OWNER]==gCharId[playerid]),gVehNames[cat],gVehicles[slot][V_DB],gVehicles[slot][V_PLATE],gVehicles[slot][V_ENGINE],gVehicles[slot][V_LOCK],gVehicles[slot][V_LIGHT],gVehicles[slot][V_BOOT],gVehicles[slot][V_HOOD],gVehicles[slot][V_OPEN_DOORS],gVehicles[slot][V_OPEN_WINDOWS],VehicleRearDoors(slot),floatround(gVehicles[slot][V_FUEL]),gVehicles[slot][V_KM],floatround(gVehicles[slot][V_HP]/10.0,floatround_floor),_:VehicleServiceNear(playerid,slot),VEH_FUEL_PRICE,VEH_REPAIR_PRICE,floatround(100.0-gVehicles[slot][V_FUEL],floatround_ceil),_:VehicleNeedsRepair(slot),gVehRevision[playerid]);
    }
    return SavanaCefVehicleSend(playerid,data);
}
stock VehicleManage(playerid,bool:contextKey=false)
{
    if (!VehicleModalFree(playerid)) return contextKey ? 0 : 1;
    if (contextKey && VehicleDealerNear(playerid)) {VehicleGallery(playerid);return 1;}
    new slot=VehicleNearest(playerid);
    if (slot<0 || (!VehicleHasKey(playerid,slot)&&GetPlayerState(playerid)!=PLAYER_STATE_PASSENGER))
    {
        // Y may still be handled by a nearby market; /arac reports the error.
        if (contextKey) return 0;
        return VehicleNotice(playerid,"Anahtarina sahip oldugunuz araca yaklasin.");
    }
    if(!VehicleStationary(slot))return VehicleNotice(playerid,"Arac tamamen durdugunda menu acilir.");
    gVehManaged[playerid]=slot;gVehicleMode[playerid]=5;
    return SavanaCefVehicleShow(playerid,5);
}
stock VehicleBuybackOpen(playerid)
{
    if(!VehicleModalFree(playerid)||!VehicleBuybackNear(playerid)||!gBankReady[playerid])return 1;
    new slot=VehicleNearest(playerid);
    if(slot<0||!VehicleStationary(slot)||gVehicles[slot][V_OWNER]!=gCharId[playerid])return VehicleNotice(playerid,"Sahibi oldugun araci satis noktasinda durdur.");
    gVehManaged[playerid]=slot;gVehicleMode[playerid]=BUYBACK_MODE;
    return SavanaCefVehicleShow(playerid,BUYBACK_MODE);
}
stock VehicleInteract(playerid)
{
    if(VehicleBuybackNear(playerid))return VehicleBuybackOpen(playerid);
    return VehicleManage(playerid,true);
}
stock VehicleAbort(playerid,const message[])
{
    InvSQL("ROLLBACK");
    if(gVehicleMode[playerid])VehicleSnapshot(playerid);
    return VehicleNotice(playerid,message);
}
stock bool:VehicleDelivery(&Float:x,&Float:y,&Float:z)
{
    for (new p; p<8; p++)
    {
        x=VEH_DELIVERY_X+float(p%4)*3.4;y=VEH_DELIVERY_Y+float(p/4)*6.0;z=VEH_DELIVERY_Z;
        new bool:free=true;
        for (new i; i<VEH_LIMIT; i++)
        {
            if (!gVehicles[i][V_DB] || gVehicles[i][V_CITY_IMPOUND] || !IsValidVehicle(gVehicles[i][V_ID])) continue;
            new Float:vx,Float:vy,Float:vz;GetVehiclePos(gVehicles[i][V_ID],vx,vy,vz);
            if ((vx-x)*(vx-x)+(vy-y)*(vy-y)+(vz-z)*(vz-z)<16.0) {free=false;break;}
        }
        if (free) return true;
    }
    return false;
}
stock VehicleBuy(playerid,payment,revision)
{
    if (!VehicleModalValid(playerid,4) || revision!=gVehRevision[playerid]) return 1;
    gVehRevision[playerid]++;
    if (payment<0 || payment>1) {VehicleSnapshot(playerid);return VehicleNotice(playerid,"Gecersiz odeme.");}
    new slot=VehicleFreeSlot(),count,cat=gVehSelected[playerid],color=gVehColor[playerid],cash,bank,price=gVehPrices[cat];
    for (new i; i<VEH_LIMIT; i++) if (gVehicles[i][V_DB] && gVehicles[i][V_OWNER]==gCharId[playerid]) count++;
    new Float:x,Float:y,Float:z;
    if (slot<0 || count>=VEH_PER_CHAR || !VehicleDelivery(x,y,z)) {VehicleSnapshot(playerid);return VehicleNotice(playerid,"Arac veya teslimat kapasitesi dolu.");}
    if (!InvSQL("START TRANSACTION")) {VehicleSnapshot(playerid);return VehicleNotice(playerid,"Veritabani mesgul.");}
    if (!MarketWallet(playerid,cash,bank) || (payment==0 ? cash : bank)<price) return VehicleAbort(playerid,"Yetersiz bakiye.");
    if (payment==0) cash-=price;else bank-=price;
    new query[512];
    if (!MarketWriteWallet(playerid,cash,bank)) return VehicleAbort(playerid,"Odeme basarisiz.");
    mysql_format(gDB,query,sizeof query,"INSERT INTO character_vehicles(owner_character_id,model,color1,color2,x,y,z,angle) VALUES(%d,%d,%d,%d,%f,%f,%f,0)",gCharId[playerid],gVehModels[cat],color,color,x,y,z);
    new Cache:result=mysql_query(gDB,query);
    new id;
    if (result!=MYSQL_INVALID_CACHE && mysql_errno(gDB)==0 && cache_affected_rows()==1) id=cache_insert_id();
    if (result!=MYSQL_INVALID_CACHE) cache_delete(result);
    if (id<=0) return VehicleAbort(playerid,"Arac kaydi basarisiz.");
    new plate=VehicleAllocatePlate(id);
    if(!plate)return VehicleAbort(playerid,"Plaka ayrilamadi.");
    mysql_format(gDB,query,sizeof query,"INSERT INTO vehicle_trunk(vehicle_id,item_id,quantity) VALUES(%d,1,0),(%d,2,0),(%d,3,0)",id,id,id);
    if (!InvSQL(query,3)) return VehicleAbort(playerid,"Bagaj kaydi basarisiz.");
    // Reserve a runtime vehicle before commit; roll back if the world is full.
    gVehicles[slot][V_DB]=id;gVehicles[slot][V_PLATE]=plate;gVehicles[slot][V_OWNER]=gCharId[playerid];gVehicles[slot][V_MODEL]=gVehModels[cat];gVehicles[slot][V_C1]=color;gVehicles[slot][V_C2]=color;gVehicles[slot][V_CITY_WHEEL]=0;gVehicles[slot][V_CITY_IMPOUND]=0;gVehicles[slot][V_PARKED]=0;gVehicles[slot][V_TAX_SEIZED]=0;
    gVehicles[slot][V_X]=x;gVehicles[slot][V_Y]=y;gVehicles[slot][V_Z]=z;gVehicles[slot][V_A]=0.0;gVehicles[slot][V_FUEL]=100.0;gVehicles[slot][V_KM]=0.0;gVehicles[slot][V_HP]=1000.0;gVehicles[slot][V_LOCK]=1;
    if (!GovernmentPost(playerid,price,"vehicle_sale",id) || !VehicleCreateSlot(slot) || !InvSQL("COMMIT"))
    {
        new vid=gVehicles[slot][V_ID];
        if(vid>0&&vid<=MAX_VEHICLES&&gVehRuntimeSlot[vid]==slot+1)gVehRuntimeSlot[vid]=0;
        gVehicles[slot][V_DB]=0;gVehicles[slot][V_ID]=0;
        if(IsValidVehicle(vid))DestroyVehicle(vid);
        return VehicleAbort(playerid,"Arac teslim edilemedi.");
    }
    MarketWalletHUD(playerid,cash,bank);
    VehicleClose(playerid);
    SendClientMessage(playerid,COLOR_INFO,"Savana | Araciniz teslimat alaninda. Plaka SVN%05d. /arac veya Y.",plate);
    RPChatSend(playerid,RP_ME,"aracinin anahtarini teslim alir.",true);
    return 1;
}
stock VehicleTestStart(playerid,revision)
{
    if (!VehicleModalValid(playerid,4) || revision!=gVehRevision[playerid]) return 1;
    new cat=gVehSelected[playerid],color=gVehColor[playerid];
    VehicleClose(playerid,false);
    PositionCapture(playerid,true);
    if(!VehicleRememberReturn(playerid))return VehicleNotice(playerid,"Konum kaydedilemedi. Test surusu acilmadi.");
    new vid=CreateVehicle(gVehModels[cat],VEH_DELIVERY_X,VEH_DELIVERY_Y,VEH_DELIVERY_Z,0.0,color,color,-1);
    if (vid==INVALID_VEHICLE_ID || vid<=0) {VehicleReturn(playerid);return VehicleNotice(playerid,"Test araci olusturulamadi.");}
    gVehTest[playerid]=vid;gVehTestToken[playerid]++;
    SetPlayerVirtualWorld(playerid,VEH_TEST_WORLD+playerid);SetVehicleVirtualWorld(vid,VEH_TEST_WORLD+playerid);
    SetPlayerPos(playerid,VEH_DELIVERY_X,VEH_DELIVERY_Y,VEH_DELIVERY_Z+1.0);
    if (!PutPlayerInVehicle(playerid,vid,0)) return VehicleTestEnd(playerid,true);
    SetCameraBehindPlayer(playerid);TogglePlayerControllable(playerid,true);
    SetVehicleParamsEx(vid,1,0,0,0,0,0,0);
    gVehTestTimer[playerid]=SetTimerEx("VehicleTestTimeout",60000,false,"iii",playerid,gGeneration[playerid],gVehTestToken[playerid]);
    if (!gVehTestTimer[playerid]) return VehicleTestEnd(playerid,true);
    return VehicleNotice(playerid,"Test surusu 60 saniye. Aractan inerek bitirebilirsiniz.");
}
public VehicleTestTimeout(playerid,generation,token)
{
    if (SessionMatches(playerid,generation,AUTH_READY) && token==gVehTestToken[playerid] && gVehTest[playerid]) VehicleTestEnd(playerid,true);
    return 1;
}
stock VehicleSelect(playerid,cat,color,revision)
{
    if (!VehicleModalValid(playerid,4) || revision!=gVehRevision[playerid] || cat<0 || cat>=VEH_CATALOGUE || color<0 || color>255) return 1;
    if (cat!=gVehSelected[playerid] || color!=gVehColor[playerid])
    {
        if(cat!=gVehSelected[playerid]){
            if(!VehiclePreviewCreate(playerid,cat,color)){VehicleSnapshot(playerid);return VehicleNotice(playerid,"Arac on izlemesi olusturulamadi.");}
        }else ChangeVehicleColours(gVehNativePreview[playerid],color,color);
        gVehSelected[playerid]=cat;gVehColor[playerid]=color;
    }
    return VehicleSnapshot(playerid);
}
stock bool:VehicleNeedsRepair(slot)
{
    new Float:hp;GetVehicleHealth(gVehicles[slot][V_ID],hp);
    return hp<999.0||gVehicles[slot][V_HP]<999.0||gVehicles[slot][V_PANELS]||gVehicles[slot][V_DOORS]||gVehicles[slot][V_LIGHTD]||gVehicles[slot][V_TIRES];
}
stock VehicleRefuel(playerid,slot,units)
{
    if (!gBankReady[playerid] || gVehicles[slot][V_ENGINE] || !VehicleFuelNear(playerid,slot)) {if(gVehicleMode[playerid]==5)VehicleSnapshot(playerid);return VehicleNotice(playerid,"Benzin istasyonunda motoru kapatin.");}
    VehicleCapture(slot,false);
    if(units!=0&&units!=10&&units!=25){if(gVehicleMode[playerid]==5)VehicleSnapshot(playerid);return VehicleNotice(playerid,"Gecersiz yakit miktari.");}
    new missing=floatround(100.0-gVehicles[slot][V_FUEL],floatround_ceil),added=units&&units<missing?units:missing;
    new price=added*VEH_FUEL_PRICE,cash,bank;
    if (price<=0) {if(gVehicleMode[playerid]==5)VehicleSnapshot(playerid);return VehicleNotice(playerid,"Depo zaten dolu.");}
    if (!InvSQL("START TRANSACTION")) {if(gVehicleMode[playerid]==5)VehicleSnapshot(playerid);return VehicleNotice(playerid,"Veritabani mesgul.");}
    if (!MarketWallet(playerid,cash,bank) || cash<price || !MarketWriteWallet(playerid,cash-price,bank)) {InvSQL("ROLLBACK");return VehicleNotice(playerid,"Nakit yetersiz.");}
    new Float:old=gVehicles[slot][V_FUEL];
    gVehicles[slot][V_FUEL]+=float(added);
    if(gVehicles[slot][V_FUEL]>100.0)gVehicles[slot][V_FUEL]=100.0;
    if (!VehicleWrite(slot) || !GovernmentPost(playerid,price,"fuel",gVehicles[slot][V_DB]) || !InvSQL("COMMIT")) {gVehicles[slot][V_FUEL]=old;InvSQL("ROLLBACK");return VehicleNotice(playerid,"Yakit islemi basarisiz.");}
    gVehicles[slot][V_DIRTY]=false;MarketWalletHUD(playerid,cash-price,bank);
    if(gVehicleMode[playerid]==5)VehicleSnapshot(playerid);
    return VehicleNotice(playerid,"Yakit satin alindi.");
}
stock Float:VehicleRepairHeading(station)
{
    new best=-1,Float:distance=625.0;
    for(new i;i<sizeof gRepairDoors;i++)
    {
        new Float:dx=gRepairStations[station][0]-gRepairDoors[i][0],Float:dy=gRepairStations[station][1]-gRepairDoors[i][1],Float:d=dx*dx+dy*dy;
        if(d<distance&&floatabs(gRepairStations[station][2]-gRepairDoors[i][2])<8.0){distance=d;best=i;}
    }
    if(best<0)return gRepairHeading[station];
    if(gRepairNormal[best][0]>0.5)return 270.0;
    if(gRepairNormal[best][0]<-0.5)return 90.0;
    return gRepairNormal[best][1]>0.5?0.0:180.0;
}
stock VehicleRepair(playerid,slot)
{
    if (!gBankReady[playerid] || VehicleRepairPoint(playerid,slot,11.25)<0 || !VehicleRepairStopped(slot))
    {if(gVehicleMode[playerid]==5)VehicleSnapshot(playerid);return VehicleNotice(playerid,"Tamir noktasinda durun.");}
    VehicleCapture(slot,false);
    if(!VehicleNeedsRepair(slot)){if(gVehicleMode[playerid]==5)VehicleSnapshot(playerid);return VehicleNotice(playerid,"Arac zaten saglam.");}
    new cash,bank,vid=gVehicles[slot][V_ID];
    if (!InvSQL("START TRANSACTION")) {if(gVehicleMode[playerid]==5)VehicleSnapshot(playerid);return VehicleNotice(playerid,"Veritabani mesgul.");}
    if (!MarketWallet(playerid,cash,bank) || cash<VEH_REPAIR_PRICE || !MarketWriteWallet(playerid,cash-VEH_REPAIR_PRICE,bank)) return VehicleAbort(playerid,"Onarim icin $250 nakit gerekiyor.");
    new query[192];
    mysql_format(gDB,query,sizeof query,"UPDATE character_vehicles SET health=1000,roleplay_health=1000,panels=0,doors=0,lights=0,tires=0 WHERE id=%d",gVehicles[slot][V_DB]);
    if (!InvSQL(query) || !GovernmentPost(playerid,VEH_REPAIR_PRICE,"repair",gVehicles[slot][V_DB]) || !InvSQL("COMMIT")) return VehicleAbort(playerid,"Onarim islemi basarisiz.");
    gVehicles[slot][V_HP]=1000.0;gVehicles[slot][V_PANELS]=0;gVehicles[slot][V_DOORS]=0;gVehicles[slot][V_LIGHTD]=0;gVehicles[slot][V_TIRES]=0;
    RepairVehicle(vid);SetVehicleHealth(vid,1000.0);SetVehicleVelocity(vid,0.0,0.0,0.0);
    VehicleCapture(slot,false);
    if(gVehicles[slot][V_FUEL]>0.0&&!BillingRestricted(2,gVehicles[slot][V_DB],gVehicles[slot][V_OWNER]))gVehicles[slot][V_ENGINE]=1;
    VehicleApply(slot);MarketWalletHUD(playerid,cash-VEH_REPAIR_PRICE,bank);
    if(gVehicleMode[playerid]==5)VehicleSnapshot(playerid);
    return VehicleNotice(playerid,"Arac onarildi.");
}
stock VehicleTrunkMove(playerid,slot,item,amount,direction)
{
    if (item<0 || item>=3 || amount<1 || amount>100 || (direction!=1 && direction!=2) || !VehicleTrunkNear(playerid,slot) || !VehicleHasKey(playerid,slot))
    return InvStorageResult(playerid,false,"Acik bagajin arkasinda olun.");
    if (!InvSQL("START TRANSACTION")) return InvNotice(playerid,"Veritabani mesgul.");
    new qty[3],weight;
    if (!InvSeedSync(playerid) || !InvReadRows(playerid,true) || !VehicleTrunkRead(slot,qty,true)) return InvStorageResult(playerid,false,"Bagaj verisi okunamadi.");
    for (new i; i<3; i++) weight+=qty[i]*gInvGrams[i];
    new serial,model,ammo;
    if(!ArmoryStorageRead(2,gVehicles[slot][V_DB],serial,model,ammo))return InvStorageResult(playerid,false,"Bagaj ekipmani okunamadi.");
    weight+=(serial?1500:0)+ammo*15;
    new delta=direction==1 ? amount : -amount;
    if (qty[item]+delta<0 || qty[item]+delta>100 || gInvQuantity[playerid][item]-delta<0 || gInvQuantity[playerid][item]-delta>100 || weight+delta*gInvGrams[item]>50000 || InvWeight(playerid)-delta*gInvGrams[item]>INV_CAPACITY)
        return InvStorageResult(playerid,false,"Esya veya kapasite yetersiz.");
    new query[256];
    mysql_format(gDB,query,sizeof query,"UPDATE vehicle_trunk SET quantity=%d WHERE vehicle_id=%d AND item_id=%d AND quantity=%d",qty[item]+delta,gVehicles[slot][V_DB],item+1,qty[item]);
    if (!InvSQL(query,1) || !InvAdjust(playerid,item,-delta) || !InvSQL("COMMIT")) return InvStorageResult(playerid,false,"Bagaj islemi basarisiz.");
    ArmoryRefresh(2,gVehicles[slot][V_DB],playerid);
    return InvStorageResult(playerid,true,"Bagaj islemi tamamlandi.");
}
stock VehicleRearDoors(slot)
{
    new model=gVehicles[slot][V_MODEL];
    return (model==405 || model==426 || model==560) ? 1 : 0;
}
stock VehicleSystemSell(playerid,slot)
{
    new id=gVehicles[slot][V_DB],vid=gVehicles[slot][V_ID],cat=VehicleCatalogue(gVehicles[slot][V_MODEL]);
    if(!VehicleStationary(slot)||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0||cat<0||gVehicles[slot][V_OWNER]!=gCharId[playerid]||GetPlayerState(playerid)!=PLAYER_STATE_DRIVER||GetPlayerVehicleID(playerid)!=vid||!IsPlayerInRangeOfPoint(playerid,7.0,VEH_BUYBACK_X,VEH_BUYBACK_Y,VEH_BUYBACK_Z)||gVehicles[slot][V_CITY_IMPOUND]||gVehicles[slot][V_TAX_SEIZED]||VehicleTimedBusy(playerid))return VehicleNotice(playerid,"Sahibi oldugun aracla sistem satis noktasinda dur.");
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(i!=playerid&&IsPlayerConnected(i)&&IsPlayerInAnyVehicle(i)&&GetPlayerVehicleID(i)==vid)return VehicleNotice(playerid,"Once yolcular inmeli.");
    new cash,bank,qty[3],q[400],price=gVehPrices[cat]/2;
    if(!InvSQL("START TRANSACTION"))return VehicleNotice(playerid,"Veritabani mesgul.");
    if(!VehicleTrunkRead(slot,qty,true)||qty[0]||qty[1]||qty[2]||!ArmoryEmpty(2,id)||!MarketWallet(playerid,cash,bank)||bank>BANK_MAX-price)return VehicleAbort(playerid,"Bagaj bos olmali; banka kapasitesini kontrol et.");
    mysql_format(gDB,q,sizeof q,"UPDATE character_vehicles SET retired=1,parked=1,locked=1 WHERE id=%d AND owner_character_id=%d AND retired=0 AND city_impound=0 AND tax_seized=0 AND NOT EXISTS(SELECT 1 FROM character_bills WHERE kind=2 AND asset_id=%d AND paid_at=0)",id,gCharId[playerid],id);
    if(!InvSQL(q,1))return VehicleAbort(playerid,"Arac satilamadi veya vergi borcu var.");
    mysql_format(gDB,q,sizeof q,"DELETE FROM vehicle_key_items WHERE vehicle_id=%d",id);if(!InvSQL(q))return VehicleAbort(playerid,"Anahtar iptal edilemedi.");
    mysql_format(gDB,q,sizeof q,"DELETE FROM vehicle_keys WHERE vehicle_id=%d",id);if(!InvSQL(q))return VehicleAbort(playerid,"Anahtar iptal edilemedi.");
    new Cache:budget=mysql_query(gDB,"SELECT LEAST(balance,2000000000) AS balance FROM city_budget WHERE id=1 FOR UPDATE");
    new bool:budgetOK=budget!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0&&cache_num_rows()==1,available;
    if(budgetOK)cache_get_value_name_int(0,"balance",available);
    if(budget!=MYSQL_INVALID_CACHE)cache_delete(budget);
    if(!budgetOK)return VehicleAbort(playerid,"Devlet kasasi okunamadi; teknik hata.");
    if(available<price)return VehicleAbort(playerid,"Devlet kasasinda arac alim bedeli icin yeterli para yok.");
    mysql_format(gDB,q,sizeof q,"DELETE FROM vehicle_sale_listings WHERE vehicle_id=%d",id);if(!InvSQL(q)||!GovernmentPost(playerid,-price,"vehicle_buyback",id)||!MarketWriteWallet(playerid,cash,bank+price)||!InvSQL("COMMIT"))return VehicleAbort(playerid,"Satis kaydedilemedi; teknik hata.");
    MarketWalletHUD(playerid,cash,bank+price);VehicleClose(playerid);VehicleFlashCancel(slot);
    RemovePlayerFromVehicle(playerid);gVehRuntimeSlot[vid]=0;DestroyVehicle(vid);
    for(new i;i<sizeof gVehicles[];i++)gVehicles[slot][E_VEH_DATA:i]=0;
    SaleTick();
    SendClientMessage(playerid,COLOR_INFO,"Savana | Aracin sisteme satildi. Bankana $%d yatirildi.",price);
    return 1;
}
stock VehicleControl(playerid,action,item,amount,revision)
{
    if (!VehicleModalValid(playerid,5)) return VehicleClose(playerid);
    if (revision!=gVehRevision[playerid]) return 1;
    gVehRevision[playerid]++;
    new slot=gVehManaged[playerid],vid=gVehicles[slot][V_ID];
    if(GetPlayerState(playerid)==PLAYER_STATE_PASSENGER&&(action!=12||item!=GetPlayerVehicleSeat(playerid))){VehicleSnapshot(playerid);return VehicleNotice(playerid,"Yolcu sadece kendi camini kontrol edebilir.");}
    if(GetPlayerState(playerid)==PLAYER_STATE_ONFOOT)
    {
        if(action!=2&&action!=4&&action!=10){VehicleSnapshot(playerid);return VehicleNotice(playerid,"Bu islem icin surucu koltugunda olmalisiniz.");}
    }
    else if(action==4||action==10){VehicleSnapshot(playerid);return VehicleNotice(playerid,"Once aractan inin.");}
    if(action==15)
    {
        if(gVehicles[slot][V_OWNER]!=gCharId[playerid])return VehicleNotice(playerid,"Arac sahibi gerekli.");
        new q[200];if(!InvSQL("START TRANSACTION"))return VehicleNotice(playerid,"Veritabani mesgul.");
        mysql_format(gDB,q,sizeof q,"DELETE FROM vehicle_key_items WHERE vehicle_id=%d",gVehicles[slot][V_DB]);
        if(!InvSQL(q))return VehicleAbort(playerid,"Anahtarlar sifirlanamadi.");
        mysql_format(gDB,q,sizeof q,"DELETE FROM vehicle_keys WHERE vehicle_id=%d",gVehicles[slot][V_DB]);
        if(!InvSQL(q)||!InvSQL("COMMIT"))return VehicleAbort(playerid,"Anahtarlar sifirlanamadi.");
        for(new p,limit=PlayerSlotLimit();p<limit;p++)if(IsPlayerConnected(p)&&gInvState[p]==INV_OPEN)SavanaCefSnapshot(p);
        VehicleSnapshot(playerid);return VehicleNotice(playerid,"Kopya arac anahtarlari iptal edildi.");
    }
    if(action==16){VehicleSnapshot(playerid);return VehicleNotice(playerid,"Satis noktasinda Y tusuna basin.");}
    if(action==14){SalePost(playerid,gVehicles[slot][V_DB],amount);return VehicleSnapshot(playerid);}
    if (action==1)
    {
        VehicleSampleHealth(slot);
        if(gVehicles[slot][V_HP]<VEH_BREAK_HEALTH){VehicleSnapshot(playerid);return VehicleBreakMessage(playerid);}
        if (GetPlayerState(playerid)!=PLAYER_STATE_DRIVER || GetPlayerVehicleID(playerid)!=vid || gVehicles[slot][V_FUEL]<=0.0)
        {VehicleSnapshot(playerid);return VehicleNotice(playerid,"Motor icin surucu koltugunda olmalisiniz.");}
        if(!gVehicles[slot][V_ENGINE])return VehicleStartDelayed(playerid,slot);
        gVehicles[slot][V_ENGINE]=0;
        RPChatSend(playerid,RP_ME,"Kontağı kapatarak aracın motorunu durdurur.",true);
        RPChatSend(playerid,RP_DO,"Aracın motor sesi kesilir.",true);
    }
    else if (action==2)
    {
        VehicleCapture(slot,false);
        new old=gVehicles[slot][V_LOCK];gVehicles[slot][V_LOCK]=!old;
        if (!VehicleWrite(slot)) {gVehicles[slot][V_LOCK]=old;VehicleSnapshot(playerid);return VehicleNotice(playerid,"Kilit kaydedilemedi.");}
        gVehicles[slot][V_DIRTY]=false;
        VehicleFlashLock(slot);RPChatSend(playerid,RP_ME,gVehicles[slot][V_LOCK]?"Aracın merkezi kilit sistemini devreye sokar.":"Aracın merkezi kilit sistemini devre dışı bırakır.",true);VehicleNotice(playerid,gVehicles[slot][V_LOCK] ? "Arac kilitlendi." : "Arac kilidi acildi.");
        return VehicleClose(playerid);
    }
    else if (action==3) gVehicles[slot][V_LIGHT]=!gVehicles[slot][V_LIGHT];
    else if (action==4)
    {
        if (GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT || gVehicles[slot][V_ENGINE]) {VehicleSnapshot(playerid);return VehicleNotice(playerid,"Bagaj icin motoru kapatin ve aractan inin.");}
        VehicleSetTrunk(slot,!gVehicles[slot][V_BOOT]);
        RPChatSend(playerid,RP_ME,gVehicles[slot][V_BOOT]?"Aracın bagaj kapağını tutarak yukarı doğru kaldırır.":"Bagaj kapağını aşağı indirerek kapatır.",true);
    }
    else if (action==5)
    {
        new Float:vx,Float:vy,Float:vz;GetVehicleVelocity(vid,vx,vy,vz);
        if (floatabs(vx)+floatabs(vy)+floatabs(vz)>0.03) {VehicleSnapshot(playerid);return VehicleNotice(playerid,"Once araci durdurun.");}
        return VehicleParkPersistent(playerid,slot);
    }
    else if (action==6) {VehicleSnapshot(playerid);return VehicleNotice(playerid,"Benzinlikte /benzinal kullanin.");}
    else if (action==7 || action==8) {VehicleSnapshot(playerid);return VehicleNotice(playerid,"Bagajin arkasinda envanteri acin.");}
    else if (action==9) return VehicleNotice(playerid,"Tamirhanede /aractamir kullanin.");
    else if (action==13) return VehicleDuplicateKey(playerid,slot);
    else if (action==10)
    {
        if (GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT || gVehicles[slot][V_ENGINE]) {VehicleSnapshot(playerid);return VehicleNotice(playerid,"Kaput icin aractan inin ve motoru kapatin.");}
        gVehicles[slot][V_HOOD]=!gVehicles[slot][V_HOOD];
        RPChatSend(playerid,RP_ME,gVehicles[slot][V_HOOD]?"Aracın kaput mandalını açarak kaputu yukarı kaldırır.":"Aracın kaputunu dikkatlice indirerek kapatır.",true);
    }
    else if (action==11 || action==12)
    {
        if (item<0 || item>4 || (item>=2 && item<4 && !VehicleRearDoors(slot))) {VehicleSnapshot(playerid);return VehicleNotice(playerid,"Bu kapi veya cam mevcut degil.");}
        new Float:vx,Float:vy,Float:vz;GetVehicleVelocity(vid,vx,vy,vz);
        if (action==11 && floatabs(vx)+floatabs(vy)+floatabs(vz)>0.03) {VehicleSnapshot(playerid);return VehicleNotice(playerid,"Once araci durdurun.");}
        new mask=action==11 ? gVehicles[slot][V_OPEN_DOORS] : gVehicles[slot][V_OPEN_WINDOWS],available=VehicleRearDoors(slot) ? 15 : 3;
        if (item==4) mask=(mask&available)==available ? 0 : available;else mask^=(1<<item);
        if (action==11)
        {
            if (!SetVehicleParamsCarDoors(vid,mask&1,(mask>>1)&1,(mask>>2)&1,(mask>>3)&1)) {VehicleSnapshot(playerid);return VehicleNotice(playerid,"Kapi islemi basarisiz.");}
            gVehicles[slot][V_OPEN_DOORS]=mask;
        }
        else
        {
            if (!SetVehicleParamsCarWindows(vid,1-(mask&1),1-((mask>>1)&1),1-((mask>>2)&1),1-((mask>>3)&1))) {VehicleSnapshot(playerid);return VehicleNotice(playerid,"Cam islemi basarisiz.");}
            gVehicles[slot][V_OPEN_WINDOWS]=mask;
            VehicleWindowEmote(playerid,item,mask);
        }
        return VehicleClose(playerid);
    }
    else return VehicleSnapshot(playerid);
    VehicleApply(slot);
    if (action==1 || action==3 || action==4 || action==10) return VehicleClose(playerid);
    return VehicleSnapshot(playerid);
}
stock VehicleKeys(playerid,target,bool:grant)
{
    new slot=VehicleNearest(playerid);
    if (slot<0 || gVehicles[slot][V_OWNER]!=gCharId[playerid] || target<0 || target>=MAX_PLAYERS || target==playerid || !InvNearPlayer(playerid,target)) return VehicleNotice(playerid,"Arac sahibi ve hedef oyuncu yakin olmalidir.");
    new query[256];
    if(grant)return VehicleNotice(playerid,"Arac islemlerinden anahtar cogaltip envanterden verin.");
    mysql_format(gDB,query,sizeof query,"DELETE FROM vehicle_key_items WHERE vehicle_id=%d AND character_id=%d",gVehicles[slot][V_DB],gCharId[target]);
    if (!InvSQL(query)) return VehicleNotice(playerid,"Anahtar islemi basarisiz.");
    VehicleNotice(target,grant ? "Arac anahtari verildi." : "Arac anahtari geri alindi.");
    return VehicleNotice(playerid,"Anahtar islemi tamamlandi.");
}
stock VehicleFuelDialog(playerid,dialogid,response,listitem)
{
    if(dialogid!=VEH_FUEL_DIALOG)return 0;
    new id=gVehFuelDialogId[playerid],gen=gVehFuelDialogGen[playerid];gVehFuelDialogId[playerid]=0;
    if(!response||id<=0||gen!=gGeneration[playerid]||listitem<0||listitem>2||!VehicleModalFree(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_DRIVER)return 1;
    new slot=VehicleNearest(playerid);
    if(slot<0||gVehicles[slot][V_DB]!=id||!VehicleHasKey(playerid,slot)||!VehicleFuelNear(playerid,slot)||gVehicles[slot][V_ENGINE])return VehicleNotice(playerid,"Arac veya benzinlik konumu degisti.");
    return VehicleRefuel(playerid,slot,listitem==0?10:listitem==1?25:0);
}
stock VehicleSellDialog(playerid,dialogid,response)
{
    if(dialogid!=VEH_SELL_DIALOG)return 0;
    new id=gVehSellId[playerid],gen=gVehSellGen[playerid];gVehSellId[playerid]=0;
    if(!response||id<=0||gen!=gGeneration[playerid]||!VehicleModalFree(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_DRIVER)return 1;
    new slot=VehicleNearest(playerid);
    if(slot<0||gVehicles[slot][V_DB]!=id)return VehicleNotice(playerid,"Arac degisti. Yeniden /sistemesat.");
    return VehicleSystemSell(playerid,slot);
}
stock VehicleCommand(playerid,const cmdtext[])
{
    if (!CharacterReady(playerid)) return 0;
    if (!strcmp(cmdtext,"/sistemesat",true))return VehicleBuybackNear(playerid)?VehicleBuybackOpen(playerid):VehicleNotice(playerid,"Satis noktasinda Y tusuna bas.");
    if (!strcmp(cmdtext,"/benzinal",true))
    {
        if(!VehicleModalFree(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_DRIVER)return VehicleNotice(playerid,"Surucu koltugunda ve menuler kapali olmali.");
        new slot=VehicleNearest(playerid);
        if(slot<0||!VehicleHasKey(playerid,slot)||!VehicleFuelNear(playerid,slot)||gVehicles[slot][V_ENGINE])return VehicleNotice(playerid,"Benzinlige yaklasin, araci durdurun ve motoru kapatin.");
        gVehFuelDialogId[playerid]=gVehicles[slot][V_DB];gVehFuelDialogGen[playerid]=gGeneration[playerid];
        return ShowPlayerDialog(playerid,VEH_FUEL_DIALOG,DIALOG_STYLE_LIST,"Savana | Benzin","%10 yakit - en fazla $20\n%25 yakit - en fazla $50\nDepoyu doldur - $2 / yuzde","Satin al","Iptal");
    }
    if(!strcmp(cmdtext,"/aractamir",true))
    {
        if(!VehicleModalFree(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_DRIVER)return VehicleNotice(playerid,"Surucu koltugunda ve menuler kapali olmali.");
        new slot=VehicleNearest(playerid);
        if(slot<0||!VehicleHasKey(playerid,slot))return VehicleNotice(playerid,"Kayitli arac ve anahtar gerekli.");
        if(VehicleRepairPoint(playerid,slot)<0)return VehicleNotice(playerid,"Tamirhane markerina yaklasin (10 metre).");
        if(!VehicleRepairStopped(slot))return VehicleNotice(playerid,"Once arac tamamen durmali.");
        return VehicleRepairDelayed(playerid,slot);
    }
    if (!strcmp(cmdtext,"/galeri",true)) return VehicleGallery(playerid);
    if (!strcmp(cmdtext,"/arac",true)) return VehicleManage(playerid);
    if (!strcmp(cmdtext,"/araclarim",true))
    {
        new count;
        for (new i; i<VEH_LIMIT; i++) if (gVehicles[i][V_DB] && gVehicles[i][V_OWNER]==gCharId[playerid])
        {
            SendClientMessage(playerid,COLOR_INFO,"Savana | SVN%05d | %s | %.0f, %.0f | Yakit %d",gVehicles[i][V_PLATE],gVehNames[VehicleCatalogue(gVehicles[i][V_MODEL])],gVehicles[i][V_X],gVehicles[i][V_Y],floatround(gVehicles[i][V_FUEL]));
            count++;
        }
        if (!count) VehicleNotice(playerid,"Kayitli araciniz yok.");
        return 1;
    }
    new bool:grant=false;
    if(!strcmp(cmdtext,"/anahtarver",true,11))return VehicleNotice(playerid,"Arac islemlerinden anahtar cogaltip envanterden verin.");
    if (grant || !strcmp(cmdtext,"/anahtaral ",true,11))
    {
        new start=grant ? 12 : 11;
        if (!cmdtext[start] || strlen(cmdtext[start])>3) return VehicleNotice(playerid,"Oyuncu ID girin.");
        for (new i=start; cmdtext[i]; i++) if (cmdtext[i]<'0' || cmdtext[i]>'9') return VehicleNotice(playerid,"Gecersiz ID.");
        return VehicleKeys(playerid,strval(cmdtext[start]),grant);
    }
    return 0;
}
stock VehiclePlayerState(playerid,PLAYER_STATE:nextState,PLAYER_STATE:oldState)
{
    if (gVehicleMode[playerid]) VehicleClose(playerid,nextState!=PLAYER_STATE_WASTED);
    if (gVehTest[playerid] && oldState==PLAYER_STATE_DRIVER && nextState!=PLAYER_STATE_DRIVER) return VehicleTestEnd(playerid,nextState!=PLAYER_STATE_WASTED);
    if (gVehDriverSlot[playerid]>=0 && oldState==PLAYER_STATE_DRIVER && nextState!=PLAYER_STATE_DRIVER)
    {
        new slot=gVehDriverSlot[playerid];gVehDriverSlot[playerid]=-1;
        VehicleCapture(slot,false);VehicleSave(slot);
    }
    if (nextState==PLAYER_STATE_DRIVER)
    {
        if (gVehTest[playerid] && GetPlayerVehicleID(playerid)==gVehTest[playerid]) return 1;
        new slot=VehicleSlot(GetPlayerVehicleID(playerid));
        if (slot>=0)
        {
            if (gVehicles[slot][V_TAX_SEIZED] || BillingRestricted(2,gVehicles[slot][V_DB],gVehicles[slot][V_OWNER]) || gVehicles[slot][V_CITY_IMPOUND] || !VehicleHasKey(playerid,slot)) {RemovePlayerFromVehicle(playerid);return VehicleNotice(playerid,"Bu aracin anahtarina sahip degilsiniz.");}
            gVehDriverSlot[playerid]=slot;
            new bool:alreadyBroken=gVehicles[slot][V_HP]<VEH_BREAK_HEALTH;
            VehicleSampleHealth(slot);if(alreadyBroken)VehicleBreakMessage(playerid);
        }
    }
    return 1;
}
stock VehiclePlayerLeave(playerid)
{
    if (gVehDriverSlot[playerid]>=0)
    {
        new slot=gVehDriverSlot[playerid];VehicleCapture(slot,false);VehicleSave(slot);
    }
    VehicleReset(playerid);
}
stock VehicleDeath(vehicleid)
{
    new slot=VehicleSlot(vehicleid);
    if (slot<0) return 1;
    // Rare native destruction is a fail-safe, never a free repair.
    VehicleFlashCancel(slot);gVehicles[slot][V_HP]=0.0;gVehicles[slot][V_ENGINE]=0;gVehicles[slot][V_DIRTY]=true;
    VehicleSave(slot);
    SetVehicleToRespawn(vehicleid);
    return 1;
}
stock VehicleSpawn(vehicleid)
{
    VehicleSafetyReset(vehicleid);
    new slot=VehicleSlot(vehicleid);
    if (slot>=0) VehicleRestore(slot);
    return 1;
}
public VehicleTick()
{
    if (!gVehReady) return 1;
    new bool:captured[VEH_LIMIT];
    new bool:pollParked=(gVehTicks%5==0);
    for (new i,limit=PlayerSlotLimit(); i<limit; i++)
    {
        if(ExamActive(i))ExamTick(i);
        if(SavanaCefIsMode(i,SERVICE_MODE)&&!ServiceValid(i))SavanaCefClose(i);
        if (gVehDriverSlot[i]<0 && !gVehicleMode[i] && gInvState[i]!=INV_OPEN) continue;
        if (!IsPlayerConnected(i) || IsPlayerNPC(i)) continue;
        if(gVehicleMode[i]==4&&!VehicleModalValid(i,4))VehicleClose(i);
        if(gVehicleMode[i]==BUYBACK_MODE&&!VehicleModalValid(i,BUYBACK_MODE))VehicleClose(i);
        if(gVehicleMode[i]==5 && !VehicleStationary(gVehManaged[i]))VehicleClose(i);
        if (gInvState[i]==INV_OPEN) InvStorageTick(i);
        new slot=gVehDriverSlot[i];
        if (slot>=0 && slot<VEH_LIMIT && !captured[slot] && gVehicles[slot][V_DB] && GetPlayerState(i)==PLAYER_STATE_DRIVER && GetPlayerVehicleID(i)==gVehicles[slot][V_ID])
        {
            VehicleCapture(slot,true);
            captured[slot]=true;
        }
    }
    // Driven vehicles were captured above. Only poll the rest every five seconds.
    if (pollParked)
        for (new i; i<VEH_LIMIT; i++)
            if (!captured[i] && gVehicles[i][V_DB]) VehicleCapture(i,false);
    if (++gVehTicks>=60)
    {
        gVehTicks=0;
        for (new i; i<VEH_LIMIT; i++) if (gVehicles[i][V_DB]) VehicleSave(i);
    }
    return 1;
}

stock VehicleAdminFuel(playerid,target,value)
{
    if(value<0||value>100||GetPlayerState(target)!=PLAYER_STATE_DRIVER)return AdminNotice(playerid,"Hedef kendi aracinda surucu olmali; deger 0-100.");
    new slot=VehicleSlot(GetPlayerVehicleID(target));
    if(slot<0||!VehicleHasKey(target,slot)||!VehicleStationary(slot))return AdminNotice(playerid,"Arac tamamen durmus olmali.");
    VehicleCapture(slot,false);
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"Veritabani mesgul.");
    new Float:old=gVehicles[slot][V_FUEL];
    gVehicles[slot][V_FUEL]=float(value);
    if(!VehicleWrite(slot)||!AdminAudit(playerid,target,"yakitayarla",value)||!InvSQL("COMMIT"))
    {gVehicles[slot][V_FUEL]=old;return AdminRollback(playerid,"Yakit kaydedilemedi.");}
    if(!value)gVehicles[slot][V_ENGINE]=0;
    gVehicles[slot][V_DIRTY]=false;VehicleApply(slot);
    return AdminNotice(playerid,"Yakit ayarlandi.");
}

