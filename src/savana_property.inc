// Shared, permanent public address namespace: houses, private businesses, markets, Binco.
#define ADDRESS_MAX (9999)
#define ADDRESS_HOUSE (1)
#define ADDRESS_BUSINESS (2)
#define ADDRESS_MARKET (3)
#define ADDRESS_BINCO (4)
#define ADDRESS_AMMU (5)
#define ADDRESS_PUBLIC_PICKUP (1272)
new gAddressKind[ADDRESS_MAX+1],gAddressEntity[ADDRESS_MAX+1],bool:gAddressReady;
stock AddressStart()
{
    gAddressReady=false;
    if(!DatabaseReady())return 0;
    new Cache:r=mysql_query(gDB,"SELECT code,kind,entity_id FROM property_addresses ORDER BY code");
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return 0;}
    new bool:ok=cache_num_rows()<=ADDRESS_MAX;
    if(ok)for(new i,rows=cache_num_rows();i<rows;i++)
    {
        new code,kind,entity;
        cache_get_value_name_int(i,"code",code);cache_get_value_name_int(i,"kind",kind);cache_get_value_name_int(i,"entity_id",entity);
        if(code<1||code>ADDRESS_MAX||kind<ADDRESS_HOUSE||kind>ADDRESS_AMMU||entity<1){ok=false;break;}
        gAddressKind[code]=kind;gAddressEntity[code]=entity;
    }
    cache_delete(r);
    gAddressReady=ok;return ok?1:0;
}
stock AddressNumber(kind,entity)
{
    if(!gAddressReady||entity<1)return 0;
    for(new i=1;i<=ADDRESS_MAX;i++)if(gAddressKind[i]==kind&&gAddressEntity[i]==entity)return i;
    return 0;
}
// Reserve inside the caller's existing transaction. Cache only after COMMIT succeeds.
stock AddressAllocate(kind,entity)
{
    if(!gAddressReady||kind<ADDRESS_HOUSE||kind>ADDRESS_AMMU||entity<1||AddressNumber(kind,entity))return 0;
    new code,first=random(ADDRESS_MAX)+1;
    for(new i;i<ADDRESS_MAX;i++)
    {
        new candidate=(first-1+i)%ADDRESS_MAX+1;
        if(!gAddressKind[candidate]){code=candidate;break;}
    }
    if(!code)return 0;
    new query[160];
    mysql_format(gDB,query,sizeof query,"INSERT INTO property_addresses(code,kind,entity_id) VALUES(%d,%d,%d)",code,kind,entity);
    return InvSQL(query,1)?code:0;
}
stock AddressCommitted(code,kind,entity)
{
    gAddressKind[code]=kind;gAddressEntity[code]=entity;return 1;
}
