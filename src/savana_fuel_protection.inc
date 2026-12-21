// Static replacement pump locations. Game-map coordinate catalogue:
// https://dev.prineside.com/gtasa_samp_model_id/model/1676-washgaspump/
// https://dev.prineside.com/gtasa_samp_model_id/model/1686-petrolpumpnew/
// 3465 is the stock non-breakable Vegas pump. Keep registered /benzinal points untouched.
// Headings match the local pump rows; visual alignment is subject to in-game verification.
new const Float:gSafeFuelPumps[][4]={
    {-92.10,-1161.79,2.96,66.0},{-97.07,-1173.75,3.03,66.0},{-85.24,-1165.03,2.63,66.0},{-90.14,-1176.62,2.63,66.0},
    {1941.66,-1778.45,14.14,90.0},{1941.66,-1774.31,14.14,90.0},{1941.66,-1771.34,14.14,90.0},{1941.66,-1767.29,14.14,90.0},
    {624.05,1677.60,6.18,125.0},{603.48,1707.23,6.18,125.0},{606.90,1702.22,6.18,125.0},{610.25,1697.27,6.18,125.0},{613.72,1692.27,6.18,125.0},{617.13,1687.45,6.18,125.0},{620.53,1682.46,6.18,125.0},
    {655.66,-571.21,15.36,90.0},{655.66,-569.60,15.36,90.0},{655.66,-558.93,15.36,90.0},{655.66,-560.55,15.36,90.0},
    {1378.96,461.04,19.33,335.0},{1380.63,460.27,19.33,335.0},{1385.08,458.30,19.33,335.0},{1383.40,459.07,19.33,335.0},
    {-1477.66,1859.73,31.82,90.0},{-1464.94,1860.56,31.82,90.0},{-1477.85,1867.31,31.82,90.0},{-1465.48,1868.27,31.82,90.0},
    {-1329.20,2669.28,49.45,82.0},{-1328.59,2674.71,49.45,82.0},{-1327.80,2680.12,49.45,82.0},{-1327.03,2685.59,49.45,82.0},
    {-1610.62,-2721.00,47.93,53.0},{-1607.30,-2716.60,47.93,53.0},{-1603.99,-2712.20,47.93,53.0},{-1600.67,-2707.80,47.93,53.0},
    {-2246.70,-2559.71,31.06,333.0},{-2241.72,-2562.29,31.06,333.0},
    {-1685.97,409.64,6.38,45.0},{-1679.36,403.06,6.38,45.0},{-1681.83,413.78,6.38,45.0},{-1675.22,407.20,6.38,45.0},
    {-1676.52,419.12,6.38,45.0},{-1669.91,412.53,6.38,45.0},{-1672.13,423.50,6.38,45.0},{-1665.52,416.91,6.38,45.0},
    {-2410.80,970.85,44.48,90.0},{-2410.80,976.19,44.48,90.0},{-2410.80,981.52,44.48,90.0}
};
new gSafeFuelObjects[sizeof gSafeFuelPumps],bool:gSafeFuelReady;
stock FuelProtectionStart()
{
    for(new i;i<sizeof gSafeFuelPumps;i++)
    {
        gSafeFuelObjects[i]=CreateObject(3465,gSafeFuelPumps[i][0],gSafeFuelPumps[i][1],gSafeFuelPumps[i][2]-(i<8?0.28:0.06),0.0,0.0,gSafeFuelPumps[i][3]);
        if(gSafeFuelObjects[i]==INVALID_OBJECT_ID)
        {
            for(new j;j<i;j++)DestroyObject(gSafeFuelObjects[j]);
            return 0;
        }
    }
    gSafeFuelReady=true;return 1;
}
stock FuelProtectionPlayer(playerid)
{
    if(!gSafeFuelReady)return 0;
    RemoveBuildingForPlayer(playerid,1676,0.0,0.0,0.0,6000.0);
    RemoveBuildingForPlayer(playerid,1686,0.0,0.0,0.0,6000.0);
    return 1;
}
