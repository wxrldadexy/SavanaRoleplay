// Dynamic, bounded catalogue. Slots are stable for the lifetime of an enabled business.
// SQL is authoritative for transactions; committed state is cached for menus and labels.
#define ECO_BIZ_MAX (128)
#define ECO_BIZ_ID_MAX (1000000)
#define ECO_BIZ_WORLD (2000000)
#define ECO_BIZ_NEAR (3.0)
enum E_ECO_BIZ { EB_ID,EB_ADDRESS,EB_ITEM,EB_PRESET,EB_OWNER,EB_CASH,EB_STOCK,EB_PRICE,EB_SALE,Float:EB_X,Float:EB_Y,Float:EB_Z,Float:EB_A,EB_PICKUP,Text3D:EB_LABEL,EB_EXIT_PICKUP,Text3D:EB_EXIT_LABEL,EB_LOCK,EB_FEE,EB_CUSTOM,Float:EB_ENTRY_X,Float:EB_ENTRY_Y,Float:EB_ENTRY_Z,Float:EB_ENTRY_A }
new gEcoBiz[ECO_BIZ_MAX][E_ECO_BIZ],gEcoBizName[ECO_BIZ_MAX][41],gEcoBizOwner[ECO_BIZ_MAX][25],gEcoBizCount,gEcoBizNextId;
new const gEcoBizCost[3]={6,10,18};
// Existing server interiors: market, Binco room, and small office/room.
new const gEcoBizInterior[4]={0,17,15,1};
new const Float:gEcoBizDoor[4][3]={{0.0,0.0,0.0},{-25.7220,-187.8216,1004.0},{207.74,-109.02,1005.13},{224.2880,1289.1907,1082.1406}};
stock bool:EcoBizSlot(b){return b>=0&&b<ECO_BIZ_MAX&&gEcoBiz[b][EB_ID]>0;}
stock EcoBizFind(id)
{
    if(id<1||id>ECO_BIZ_ID_MAX)return -1;
    for(new b;b<ECO_BIZ_MAX;b++)if(gEcoBiz[b][EB_ID]==id)return b;
    return -1;
}
stock EcoBizWorldSlot(world){return world>ECO_BIZ_WORLD&&world<=ECO_BIZ_WORLD+ECO_BIZ_ID_MAX?EcoBizFind(world-ECO_BIZ_WORLD):-1;}
stock bool:EcoBusinessPosition(world,interior,Float:x,Float:y,Float:z)
{
    new b=EcoBizWorldSlot(world);
    if(!EcoBizSlot(b))return false;
    new p=gEcoBiz[b][EB_PRESET];
    return p>0&&interior==gEcoBizInterior[p]&&floatabs(x-gEcoBizDoor[p][0])<45.0&&floatabs(y-gEcoBizDoor[p][1])<45.0&&floatabs(z-gEcoBizDoor[p][2])<8.0;
}
stock EcoBizDoorPoint(b,Float:out[4])
{
    new p=gEcoBiz[b][EB_PRESET];
    out[0]=gEcoBiz[b][EB_CUSTOM]?gEcoBiz[b][EB_ENTRY_X]:gEcoBizDoor[p][0];
    out[1]=gEcoBiz[b][EB_CUSTOM]?gEcoBiz[b][EB_ENTRY_Y]:gEcoBizDoor[p][1];
    out[2]=gEcoBiz[b][EB_CUSTOM]?gEcoBiz[b][EB_ENTRY_Z]:gEcoBizDoor[p][2];
    out[3]=gEcoBiz[b][EB_CUSTOM]?gEcoBiz[b][EB_ENTRY_A]:0.0;
    return 1;
}
stock bool:EcoBizExitNear(playerid,b)
{
    if(!EcoBizInside(playerid,b))return false;
    new Float:v[4];EcoBizDoorPoint(b,v);return IsPlayerInRangeOfPoint(playerid,2.0,v[0],v[1],v[2]);
}
stock bool:EcoBizInside(playerid,b)
{
    return EcoBizSlot(b)&&gEcoBiz[b][EB_PRESET]>0&&GetPlayerVirtualWorld(playerid)==ECO_BIZ_WORLD+gEcoBiz[b][EB_ID]&&GetPlayerInterior(playerid)==gEcoBizInterior[gEcoBiz[b][EB_PRESET]];
}
stock EcoBizNear(playerid)
{
    new world=GetPlayerVirtualWorld(playerid);
    if(world!=0)
    {
        new b=EcoBizWorldSlot(world);
        return EcoBizInside(playerid,b)?b:-1;
    }
    if(GetPlayerInterior(playerid)!=0)return -1;
    new Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
    new Float:best=ECO_BIZ_NEAR*ECO_BIZ_NEAR;new bestSlot=-1;
    for(new b;b<ECO_BIZ_MAX;b++)if(gEcoBiz[b][EB_ID])
    {
        new Float:dx=x-gEcoBiz[b][EB_X],Float:dy=y-gEcoBiz[b][EB_Y],Float:dz=z-gEcoBiz[b][EB_Z],Float:d=dx*dx+dy*dy+dz*dz;
        if(d<best){best=d;bestSlot=b;}
    }
    return bestSlot;
}
stock bool:EcoBizNameValid(const name[])
{
    new len=strlen(name);
    if(len<3||len>40||name[0]==' '||name[len-1]==' ')return false;
    for(new i;i<len;i++)
    {
        new c=name[i];
        if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c==' '||c=='-'||c=='_'))return false;
    }
    return true;
}
stock EcoBizLabel(b)
{
    new line[256],price[24],owner[25],zone[32];
    HouseMoney(gEcoBiz[b][EB_SALE],price,sizeof price);
    AddressZone(gEcoBiz[b][EB_X],gEcoBiz[b][EB_Y],zone,sizeof zone);
    CharDisplayName(gEcoBizOwner[b],owner,sizeof owner);
    if(gEcoBiz[b][EB_OWNER])
        format(line,sizeof line,"{E8E5DE}%s {7EC8FF}#%d\n{E8E5DE}%s\nMulk degeri: $%s\nSahip: %s\n%s",zone,gEcoBiz[b][EB_ADDRESS],gEcoBizName[b],price,owner,gEcoBiz[b][EB_LOCK]?"{D4A7A0}Kilitli":"{86C79A}Acik | Y");
    else format(line,sizeof line,"{E8E5DE}%s {7EC8FF}#%d\n{E8E5DE}%s\nMulk degeri: $%s\nSahip: Devlet\n{86C79A}Satilik | Y",zone,gEcoBiz[b][EB_ADDRESS],gEcoBizName[b],price);
    Update3DTextLabelText(gEcoBiz[b][EB_LABEL],0xD0B16EFF,line);
    new model=gEcoBiz[b][EB_OWNER]?(gEcoBiz[b][EB_LOCK]?HOUSE_MARKER_RED:HOUSE_MARKER_GREEN):19470;
    if(GetPickupModel(gEcoBiz[b][EB_PICKUP])!=model)SetPickupModel(gEcoBiz[b][EB_PICKUP],model);
    return 1;
}
stock EcoBizMarkers(b)
{
    gEcoBiz[b][EB_PICKUP]=CreatePickup(gEcoBiz[b][EB_OWNER]?(gEcoBiz[b][EB_LOCK]?HOUSE_MARKER_RED:HOUSE_MARKER_GREEN):19470,1,gEcoBiz[b][EB_X],gEcoBiz[b][EB_Y],gEcoBiz[b][EB_Z]-0.45,0);
    gEcoBiz[b][EB_LABEL]=Create3DTextLabel("Savana",0xD0B16EFF,gEcoBiz[b][EB_X],gEcoBiz[b][EB_Y],gEcoBiz[b][EB_Z]+0.3,3.5,0,true);
    return EcoBizLabel(b);
}
stock EcoBizRemoveMarkers(b)
{
    DestroyPickup(gEcoBiz[b][EB_PICKUP]);Delete3DTextLabel(gEcoBiz[b][EB_LABEL]);
    return 1;
}
stock EcoBizLoad()
{
    if(!gAddressReady)return 0;
    new Cache:r=mysql_query(gDB,"SELECT COALESCE(MAX(id),0) AS last_id FROM private_businesses");
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return 0;}
    cache_get_value_name_int(0,"last_id",gEcoBizNextId);cache_delete(r);gEcoBizNextId++;
    r=mysql_query(gDB,"SELECT l.id,l.name,l.item_type,l.preset,l.x,l.y,l.z,l.angle,COALESCE(p.owner_character_id,0) AS owner,COALESCE(c.character_name,'') AS owner_name,p.cash,p.stock,p.price,p.sale_price,p.locked,p.entry_fee,p.entry_custom,p.entry_x,p.entry_y,p.entry_z,p.entry_a FROM business_locations l JOIN private_businesses p ON p.id=l.id LEFT JOIN characters c ON c.id=p.owner_character_id WHERE l.enabled=1 ORDER BY l.id LIMIT 129");
    if(r==MYSQL_INVALID_CACHE||mysql_errno(gDB)!=0){if(r!=MYSQL_INVALID_CACHE)cache_delete(r);return 0;}
    new count=cache_num_rows();
    if(count>ECO_BIZ_MAX){cache_delete(r);return 0;}
    for(new b;b<count;b++)
    {
        cache_get_value_name_int(b,"id",gEcoBiz[b][EB_ID]);
        gEcoBiz[b][EB_ADDRESS]=AddressNumber(ADDRESS_BUSINESS,gEcoBiz[b][EB_ID]);
        cache_get_value_name(b,"name",gEcoBizName[b],41);
        cache_get_value_name_int(b,"item_type",gEcoBiz[b][EB_ITEM]);gEcoBiz[b][EB_ITEM]--;
        cache_get_value_name_int(b,"preset",gEcoBiz[b][EB_PRESET]);
        cache_get_value_name_float(b,"x",gEcoBiz[b][EB_X]);cache_get_value_name_float(b,"y",gEcoBiz[b][EB_Y]);cache_get_value_name_float(b,"z",gEcoBiz[b][EB_Z]);cache_get_value_name_float(b,"angle",gEcoBiz[b][EB_A]);
        cache_get_value_name_int(b,"owner",gEcoBiz[b][EB_OWNER]);cache_get_value_name(b,"owner_name",gEcoBizOwner[b],25);
        cache_get_value_name_int(b,"cash",gEcoBiz[b][EB_CASH]);cache_get_value_name_int(b,"stock",gEcoBiz[b][EB_STOCK]);cache_get_value_name_int(b,"price",gEcoBiz[b][EB_PRICE]);cache_get_value_name_int(b,"sale_price",gEcoBiz[b][EB_SALE]);
        cache_get_value_name_int(b,"locked",gEcoBiz[b][EB_LOCK]);cache_get_value_name_int(b,"entry_fee",gEcoBiz[b][EB_FEE]);cache_get_value_name_int(b,"entry_custom",gEcoBiz[b][EB_CUSTOM]);
        cache_get_value_name_float(b,"entry_x",gEcoBiz[b][EB_ENTRY_X]);cache_get_value_name_float(b,"entry_y",gEcoBiz[b][EB_ENTRY_Y]);cache_get_value_name_float(b,"entry_z",gEcoBiz[b][EB_ENTRY_Z]);cache_get_value_name_float(b,"entry_a",gEcoBiz[b][EB_ENTRY_A]);
        if(!gEcoBiz[b][EB_ADDRESS]||gEcoBiz[b][EB_ID]<1||gEcoBiz[b][EB_ID]>ECO_BIZ_ID_MAX||gEcoBiz[b][EB_ITEM]<0||gEcoBiz[b][EB_ITEM]>2||gEcoBiz[b][EB_PRESET]<0||gEcoBiz[b][EB_PRESET]>3||!EcoBizNameValid(gEcoBizName[b])||!PositionValid(gEcoBiz[b][EB_X],gEcoBiz[b][EB_Y],gEcoBiz[b][EB_Z],gEcoBiz[b][EB_A],0,0))
        {
            cache_delete(r);for(new i;i<count;i++)gEcoBiz[i][EB_ID]=0;return 0;
        }
    }
    cache_delete(r);
    gEcoBizCount=count;
    for(new b;b<count;b++)EcoBizMarkers(b);
    return 1;
}
stock EcoBizAdmission(playerid,b)
{
    new id=gEcoBiz[b][EB_ID],cid=gCharId[playerid],owner=gEcoBiz[b][EB_OWNER],fee=gEcoBiz[b][EB_FEE],q[420],cash,bank;
    if(fee<100||fee>500||!InvSQL("START TRANSACTION"))return 0;
    mysql_format(gDB,q,sizeof q,"SELECT paid_at FROM business_admissions WHERE business_id=%d AND character_id=%d AND owner_id=%d AND paid_at>UNIX_TIMESTAMP()-300 FOR UPDATE",id,cid,owner);
    new Cache:r=mysql_query(gDB,q);new valid=r!=MYSQL_INVALID_CACHE&&mysql_errno(gDB)==0,freeEntry;
    if(valid)freeEntry=cache_num_rows()>0;
    if(r!=MYSQL_INVALID_CACHE)cache_delete(r);
    if(!valid){InvSQL("ROLLBACK");return 0;}
    if(freeEntry){InvSQL("ROLLBACK");return 1;}
    if(!MarketWallet(playerid,cash,bank)||bank<fee||gEcoBiz[b][EB_CASH]>BANK_MAX-fee){InvSQL("ROLLBACK");EcoNotice(playerid,"Giris ucreti icin banka bakiyesi veya is yeri kasasi yetersiz.");return 0;}
    mysql_format(gDB,q,sizeof q,"UPDATE private_businesses SET cash=cash+%d WHERE id=%d AND owner_character_id=%d AND locked=0 AND entry_fee=%d AND cash<=%d",fee,id,owner,fee,BANK_MAX-fee);
    if(!InvSQL(q,1)||!MarketWriteWallet(playerid,cash,bank-fee)){InvSQL("ROLLBACK");return 0;}
    mysql_format(gDB,q,sizeof q,"INSERT INTO business_admissions(business_id,character_id,paid_at,owner_id) VALUES(%d,%d,UNIX_TIMESTAMP(),%d) ON DUPLICATE KEY UPDATE paid_at=VALUES(paid_at),owner_id=VALUES(owner_id)",id,cid,owner);
    if(!InvSQL(q)||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return 0;}
    gEcoBiz[b][EB_CASH]+=fee;MarketWalletHUD(playerid,cash,bank-fee);EcoBizRefreshViewers(b,playerid);return 1;
}
stock EcoBizMove(playerid,b,bool:inside)
{
    if(!EcoBizSlot(b)||!InvCanOpen(playerid))return 0;
    new p=gEcoBiz[b][EB_PRESET],world=0,interior=0;
    new Float:x=gEcoBiz[b][EB_X],Float:y=gEcoBiz[b][EB_Y],Float:z=gEcoBiz[b][EB_Z],Float:a=gEcoBiz[b][EB_A];
    if(inside)
    {
        if(!p||!gEcoBiz[b][EB_OWNER]||EcoBizInside(playerid,b)||EcoBizNear(playerid)!=b)return 0;
        if(gEcoBiz[b][EB_LOCK]){EcoNotice(playerid,"Is yeri kilitli.");return 0;}
        if(gEcoBiz[b][EB_OWNER]!=gCharId[playerid]&&!EcoBizAdmission(playerid,b))return 0;
        new Float:v[4];EcoBizDoorPoint(b,v);
        world=ECO_BIZ_WORLD+gEcoBiz[b][EB_ID];interior=gEcoBizInterior[p];x=v[0];y=v[1];z=v[2];a=v[3];
    }
    else if(!EcoBizExitNear(playerid,b)){EcoNotice(playerid,"Cikmak icin kapiya yaklasin.");return 0;}
    SavanaCefClose(playerid);
    SetPlayerVirtualWorld(playerid,world);SetPlayerInterior(playerid,interior);SetPlayerPos(playerid,x,y,z);SetPlayerFacingAngle(playerid,a);SetCameraBehindPlayer(playerid);TransitionBegin(playerid);
    PositionRemember(playerid,x,y,z,a,world,interior);
    return 1;
}
stock EcoBizRefreshViewers(b,except=-1,bool:close=false)
{
    for(new i,limit=PlayerSlotLimit();i<limit;i++)
        if(i!=except&&gEcoMenu[i]==b+3&&gCefMode[i]==ECO_MODE&&IsPlayerConnected(i))
        {
            if(close)SavanaCefClose(i);
            else if(gCefPage[i])EcoSnapshot(i);
        }
    return 1;
}
stock bool:EcoBizOccupied(b)
{
    new world=ECO_BIZ_WORLD+gEcoBiz[b][EB_ID];
    for(new i,limit=PlayerSlotLimit();i<limit;i++)if(CharacterReady(i)&&IsPlayerConnected(i)&&GetPlayerVirtualWorld(i)==world)return true;
    return false;
}
stock EcoBizAdminPlace(playerid,b)
{
    if(GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerVirtualWorld(playerid)!=0||GetPlayerInterior(playerid)!=0)return 0;
    new near=EcoBizNear(playerid);
    return (near<0||near==b)&&!IsPlayerInRangeOfPoint(playerid,5.0,ECO_HUB_X,ECO_HUB_Y,ECO_HUB_Z)&&HouseNear(playerid)<0&&!MarketNear(playerid);
}
stock EcoBizAdminCreate(playerid,price,item,preset,const name[])
{
    if(!gEcoBizNextId||gEcoBizNextId>ECO_BIZ_ID_MAX||gEcoBizCount>=ECO_BIZ_MAX||price<2||price>BANK_MAX||item<0||item>2||preset<0||preset>3||!EcoBizNameValid(name)||!EcoBizAdminPlace(playerid,-1))return AdminNotice(playerid,"Gecersiz fiyat, tur, interior, isim veya konum.");
    new b=-1;
    for(new i;i<ECO_BIZ_MAX;i++)if(!gEcoBiz[i][EB_ID]){b=i;break;}
    if(b<0)return AdminNotice(playerid,"Is yeri kapasitesi dolu.");
    new Float:x,Float:y,Float:z,Float:a;GetPlayerPos(playerid,x,y,z);GetPlayerFacingAngle(playerid,a);
    if(!PositionValid(x,y,z,a,0,0))return AdminNotice(playerid,"Konum gecersiz.");
    if(!preset)preset=3;
    new id=gEcoBizNextId,q[384];
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"DB mesgul.");
    mysql_format(gDB,q,sizeof q,"INSERT INTO private_businesses(id,price,sale_price) VALUES(%d,%d,%d)",id,gEcoBizCost[item]*2,price);
    if(!InvSQL(q,1))return AdminRollback(playerid,"Is yeri olusturulamadi.");
    mysql_format(gDB,q,sizeof q,"INSERT INTO business_locations(id,name,item_type,preset,x,y,z,angle) VALUES(%d,'%e',%d,%d,%f,%f,%f,%f)",id,name,item+1,preset,x,y,z,a);
    if(!InvSQL(q,1))return AdminRollback(playerid,"Is yeri olusturulamadi.");
    new code=AddressAllocate(ADDRESS_BUSINESS,id);
    if(!code||!AdminAudit(playerid,playerid,"isyeriolustur",id,item+1,name)||!InvSQL("COMMIT"))return AdminRollback(playerid,"Is yeri olusturulamadi veya mulk numarasi kalmadi.");
    AddressCommitted(code,ADDRESS_BUSINESS,id);
    gEcoBizNextId++;gEcoBizCount++;
    gEcoBiz[b][EB_ID]=id;gEcoBiz[b][EB_ADDRESS]=code;gEcoBiz[b][EB_ITEM]=item;gEcoBiz[b][EB_PRESET]=preset;gEcoBiz[b][EB_OWNER]=0;gEcoBiz[b][EB_LOCK]=0;gEcoBiz[b][EB_FEE]=100;gEcoBiz[b][EB_CUSTOM]=0;gEcoBiz[b][EB_CASH]=0;gEcoBiz[b][EB_STOCK]=0;gEcoBiz[b][EB_PRICE]=gEcoBizCost[item]*2;gEcoBiz[b][EB_SALE]=price;
    gEcoBiz[b][EB_X]=x;gEcoBiz[b][EB_Y]=y;gEcoBiz[b][EB_Z]=z;gEcoBiz[b][EB_A]=a;format(gEcoBizName[b],41,"%s",name);gEcoBizOwner[b][0]=EOS;
    EcoBizMarkers(b);SendClientMessage(playerid,COLOR_INFO,"Savana | Is yeri ID %d | Mulk #%d",id,code);return 1;
}
stock EcoBizAdminEdit(playerid,b,op,value,const name[]="")
{
    if(!EcoBizSlot(b))return AdminNotice(playerid,"Is yeri bulunamadi.");
    new id=gEcoBiz[b][EB_ID],item=gEcoBiz[b][EB_ITEM],q[384],action[24],detail[64],Float:x,Float:y,Float:z,Float:a;
    switch(op)
    {
        case 3:
        {
            if(value<2||value>BANK_MAX||value==gEcoBiz[b][EB_SALE])return AdminNotice(playerid,"Gecersiz veya ayni fiyat.");
            mysql_format(gDB,q,sizeof q,"UPDATE private_businesses SET sale_price=%d WHERE id=%d",value,id);format(action,sizeof action,"isyerifiyat");
        }
        case 4:
        {
            if(value<1||value>3||value==gEcoBiz[b][EB_PRESET]||gEcoBiz[b][EB_OWNER]||EcoBizOccupied(b))return AdminNotice(playerid,"Bos ve sahipsiz is yeri, interior 1-3 gerekli.");
            mysql_format(gDB,q,sizeof q,"UPDATE business_locations SET preset=%d WHERE id=%d AND enabled=1",value,id);format(action,sizeof action,"isyeriinterior");
        }
        case 5:
        {
            if(!EcoBizNameValid(name)||!strcmp(name,gEcoBizName[b],false))return AdminNotice(playerid,"Isim 3-40 ASCII harf/rakam/ bosluk/ - / _ olmali.");
            mysql_format(gDB,q,sizeof q,"UPDATE business_locations SET name='%e' WHERE id=%d AND enabled=1",name,id);format(action,sizeof action,"isyeriisim");format(detail,sizeof detail,"%s",name);
        }
        case 6:
        {
            if(value<1||value>3||value-1==item||gEcoBiz[b][EB_OWNER]||gEcoBiz[b][EB_CASH]||gEcoBiz[b][EB_STOCK])return AdminNotice(playerid,"Sahipsiz ve bos is yeri, tur 1-3 gerekli.");
            mysql_format(gDB,q,sizeof q,"UPDATE business_locations SET item_type=%d WHERE id=%d AND enabled=1",value,id);format(action,sizeof action,"isyeritur");
        }
        case 7:
        {
            if(!AdminTarget(value)||gEcoBiz[b][EB_OWNER]==gCharId[value]||gEcoBiz[b][EB_CASH]||gEcoBiz[b][EB_STOCK])return AdminNotice(playerid,"Aktif karakter ve bos kasa/stok gerekli.");
            mysql_format(gDB,q,sizeof q,"UPDATE private_businesses SET owner_character_id=%d WHERE id=%d AND cash=0 AND stock=0",gCharId[value],id);format(action,sizeof action,"isyerisahip");format(detail,sizeof detail,"%d",gCharId[value]);
        }
        case 8:
        {
            if(!EcoBizAdminPlace(playerid,b)||EcoBizOccupied(b))return AdminNotice(playerid,"Disarida bos bir konum ve bos interior gerekli.");
            GetPlayerPos(playerid,x,y,z);GetPlayerFacingAngle(playerid,a);
            if(!PositionValid(x,y,z,a,0,0))return AdminNotice(playerid,"Konum gecersiz.");
            mysql_format(gDB,q,sizeof q,"UPDATE business_locations SET x=%f,y=%f,z=%f,angle=%f WHERE id=%d AND enabled=1",x,y,z,a,id);format(action,sizeof action,"isyerikonum");
            format(detail,sizeof detail,"%.2f %.2f %.2f",x,y,z);
        }
        case 9:
        {
            if(gEcoBiz[b][EB_OWNER]||gEcoBiz[b][EB_CASH]||gEcoBiz[b][EB_STOCK]||EcoBizOccupied(b))return AdminNotice(playerid,"Sadece sahipsiz ve bos is yeri silinebilir.");
            mysql_format(gDB,q,sizeof q,"UPDATE business_locations SET enabled=0 WHERE id=%d AND enabled=1",id);format(action,sizeof action,"isyerisil");
        }
        default:return AdminNotice(playerid,"Gecersiz islem.");
    }
    if(!detail[0])format(detail,sizeof detail,"%d",value);
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"DB mesgul.");
    if(!InvSQL(q,1))return AdminRollback(playerid,"Is yeri guncellenemedi.");
    if(op==6)
    {
        mysql_format(gDB,q,sizeof q,"UPDATE private_businesses SET price=%d WHERE id=%d AND owner_character_id IS NULL AND stock=0 AND cash=0",gEcoBizCost[value-1]*2,id);
        // A coincidentally identical default price is legitimate.
        if(!InvSQL(q))return AdminRollback(playerid,"Tur fiyati guncellenemedi.");
    }
    if(!AdminAudit(playerid,op==7?value:playerid,action,id,0,detail)||!InvSQL("COMMIT"))return AdminRollback(playerid,"Is yeri guncellenemedi.");
    EcoBizRefreshViewers(b,-1,true);
    switch(op)
    {
        case 3:gEcoBiz[b][EB_SALE]=value;
        case 4:{EcoBizRemoveMarkers(b);gEcoBiz[b][EB_PRESET]=value;EcoBizMarkers(b);}
        case 5:format(gEcoBizName[b],41,"%s",name);
        case 6:{gEcoBiz[b][EB_ITEM]=value-1;gEcoBiz[b][EB_PRICE]=gEcoBizCost[value-1]*2;}
        case 7:{gEcoBiz[b][EB_OWNER]=gCharId[value];format(gEcoBizOwner[b],25,"%s",gCharName[value]);}
        case 8:{EcoBizRemoveMarkers(b);gEcoBiz[b][EB_X]=x;gEcoBiz[b][EB_Y]=y;gEcoBiz[b][EB_Z]=z;gEcoBiz[b][EB_A]=a;EcoBizMarkers(b);}
        case 9:{EcoBizRemoveMarkers(b);gEcoBiz[b][EB_ID]=0;gEcoBizCount--;return AdminNotice(playerid,"Is yeri arsivlendi.");}
    }
    if(op!=8&&op!=4)EcoBizLabel(b);
    return AdminNotice(playerid,"Is yeri guncellendi.");
}
stock EcoBizAdminCommand(playerid,const cmdtext[])
{
    new cursor,cmd[24],arg[24],op;
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/isyeriolustur",true))op=1;
    else if(!strcmp(cmd,"/isyerigoto",true)||!strcmp(cmd,"/isyerigit",true))op=2;
    else if(!strcmp(cmd,"/isyerifiyat",true))op=3;
    else if(!strcmp(cmd,"/isyeriinterior",true))op=4;
    else if(!strcmp(cmd,"/isyeriisim",true))op=5;
    else if(!strcmp(cmd,"/isyeritur",true))op=6;
    else if(!strcmp(cmd,"/isyerisahip",true))op=7;
    else if(!strcmp(cmd,"/isyerikonum",true))op=8;
    else if(!strcmp(cmd,"/isyerisil",true))op=9;
    else if(!strcmp(cmd,"/isyeriliste",true))op=10;
    else if(!strcmp(cmd,"/isyeribilgi",true))op=11;
    else if(!strcmp(cmd,"/isyeriduzenle",true))op=12;
    else return 0;
    if(AdminLevel(playerid)<ADMIN_OWNER||!AdminIdle(playerid)||!gEcoBizNextId)return AdminNotice(playerid,"Yonetici yetkisi ve kapali menuler gerekli.");
    if(op==10)
    {
        new page=1;
        if(!AdminEnd(cmdtext,cursor)){if(!AdminArg(cmdtext,cursor,arg,sizeof arg)||!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"/isyeriliste [sayfa]");page=AdminNumber(arg,16);}
        if(page<1||page>16)return AdminNotice(playerid,"/isyeriliste [1-16]");
        new skip=(page-1)*8,n;
        for(new i;i<ECO_BIZ_MAX;i++)
        {
            if(!gEcoBiz[i][EB_ID])continue;
            if(skip){skip--;continue;}
            SendClientMessage(playerid,COLOR_INFO,"#%d | %s | $%d | Sahip %d",gEcoBiz[i][EB_ID],gEcoBizName[i],gEcoBiz[i][EB_SALE],gEcoBiz[i][EB_OWNER]);
            if(++n==8)break;
        }
        if(!n)return AdminNotice(playerid,"Bu sayfada is yeri yok.");
        return 1;
    }
    if(!AdminArg(cmdtext,cursor,arg,sizeof arg))return AdminNotice(playerid,op==1?"/isyeriolustur fiyat [tur(1-3) interior(0-3) isim]":"Is yeri ID gerekli.");
    new id=AdminNumber(arg,op==1?BANK_MAX:ECO_BIZ_ID_MAX),name[41],value;
    if(op==1)
    {
        new item=0,preset=1;
        if(!AdminEnd(cmdtext,cursor))
        {
            if(!AdminArg(cmdtext,cursor,arg,sizeof arg))return AdminNotice(playerid,"Tur gerekli.");
            item=AdminNumber(arg,3)-1;
            if(!AdminArg(cmdtext,cursor,arg,sizeof arg))return AdminNotice(playerid,"Interior gerekli.");
            preset=AdminNumber(arg,3);
        }
        while(cmdtext[cursor]==' ')cursor++;
        if(!cmdtext[cursor])format(name,sizeof name,"Savana Is Yeri %d",gEcoBizNextId);
        else {if(strlen(cmdtext[cursor])>40)return AdminNotice(playerid,"Isim en fazla 40 karakter.");strmid(name,cmdtext,cursor,strlen(cmdtext),sizeof name);}
        return EcoBizAdminCreate(playerid,id,item,preset,name);
    }
    new b=EcoBizFind(id);
    if(b<0)return AdminNotice(playerid,"Is yeri bulunamadi.");
    if(op==2||op==8||op==9||op==11||op==12)
    {
        if(!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"Gecersiz parametre.");
        if(op==2)return AdminMove(playerid,playerid,gEcoBiz[b][EB_X],gEcoBiz[b][EB_Y],gEcoBiz[b][EB_Z],gEcoBiz[b][EB_A],"isyerigoto");
        if(op==11){SendClientMessage(playerid,COLOR_INFO,"#%d | %s | Fiyat $%d | Sahip %d | Tur %d | Interior %d",id,gEcoBizName[b],gEcoBiz[b][EB_SALE],gEcoBiz[b][EB_OWNER],gEcoBiz[b][EB_ITEM]+1,gEcoBiz[b][EB_PRESET]);return 1;}
        if(op==12){AdminNotice(playerid,"/isyerifiyat /isyeriisim /isyeritur /isyeriinterior /isyerisahip ID deger");return AdminNotice(playerid,"/isyerikonum ID | /isyerisil ID | /isyeribilgi ID");}
        return EcoBizAdminEdit(playerid,b,op,0);
    }
    if(op==5)
    {
        while(cmdtext[cursor]==' ')cursor++;
        if(strlen(cmdtext[cursor])>40)return AdminNotice(playerid,"Isim en fazla 40 karakter.");
        strmid(name,cmdtext,cursor,strlen(cmdtext),sizeof name);
        return EcoBizAdminEdit(playerid,b,op,0,name);
    }
    if(!AdminArg(cmdtext,cursor,arg,sizeof arg)||!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"ID ve deger gerekli.");
    value=AdminNumber(arg,op==3?BANK_MAX:op==7?MAX_PLAYERS-1:3);
    if(value<0)return AdminNotice(playerid,"Gecersiz deger.");
    return EcoBizAdminEdit(playerid,b,op,value);
}
public SavanaCefAdminBizEvent(playerid,browserid,op,id,value,item,preset,const name[])
{
    if(!SavanaCefValid(playerid,browserid)||!gCefPage[playerid]||gCefMode[playerid]!=6||AdminLevel(playerid)<ADMIN_OWNER)return 1;
    if(id<0||id>ECO_BIZ_ID_MAX||value<0||value>BANK_MAX||item<1||item>3||preset<0||preset>3||strlen(name)>40)return 1;
    new cmd[128];
    switch(op)
    {
        case 1:format(cmd,sizeof cmd,"/isyeriolustur %d %d %d %s",value,item,preset,name);
        case 2:format(cmd,sizeof cmd,"/isyerigoto %d",id);
        case 3:format(cmd,sizeof cmd,"/isyerifiyat %d %d",id,value);
        case 4:format(cmd,sizeof cmd,"/isyeriinterior %d %d",id,preset);
        case 5:format(cmd,sizeof cmd,"/isyeriisim %d %s",id,name);
        case 6:format(cmd,sizeof cmd,"/isyeritur %d %d",id,item);
        case 7:format(cmd,sizeof cmd,"/isyerisahip %d %d",id,value);
        case 8:format(cmd,sizeof cmd,"/isyerikonum %d",id);
        case 9:format(cmd,sizeof cmd,"/isyerisil %d",id);
        case 10:format(cmd,sizeof cmd,"/isyeriliste %d",value);
        case 11:format(cmd,sizeof cmd,"/isyeribilgi %d",id);
        default:return 1;
    }
    SavanaCefClose(playerid);return EcoBizAdminCommand(playerid,cmd);
}

