// Treasury updates are part of the caller's transaction; a DB trigger records
// each balance movement. One canonical state budget, no duplicate local tills.
new gGovernmentFaction;
stock bool:GovernmentPost(playerid,amount,const source[],reference=0)
{
    if(!amount)return true;
    new q[384];
    if(amount>0)mysql_format(gDB,q,sizeof q,"UPDATE city_budget SET balance=balance+%d,collected=collected+%d,last_source='%e',last_actor=%d,last_ref=%d WHERE id=1",amount,amount,source,gCharId[playerid],reference);
    else mysql_format(gDB,q,sizeof q,"UPDATE city_budget SET balance=balance-%d,allocated=allocated+%d,last_source='%e',last_actor=%d,last_ref=%d WHERE id=1 AND balance>=%d",-amount,-amount,source,gCharId[playerid],reference,-amount);
    return InvSQL(q,1);
}
stock GovernmentStart()
{
    new Cache:r=mysql_query(gDB,"SELECT id FROM factions WHERE enabled=1 AND name='Government of Savana City'");
    gGovernmentFaction=0;
    if(r!=MYSQL_INVALID_CACHE){if(mysql_errno(gDB)==0&&cache_num_rows()==1)cache_get_value_name_int(0,"id",gGovernmentFaction);cache_delete(r);}
    return gGovernmentFaction>0?1:0;
}
