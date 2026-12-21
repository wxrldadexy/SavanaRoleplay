// One directional lane per persistent point; no client-controlled prices.
#define TOLL_LIMIT (48)
#define TOLL_DIALOG (4970)
new gTollPendingId[MAX_PLAYERS],gTollPendingVehicle[MAX_PLAYERS],gTollPendingFee[MAX_PLAYERS];
new gTollCount,gTollId[TOLL_LIMIT],gTollFee[TOLL_LIMIT],gTollArm[TOLL_LIMIT],gTollBooth[TOLL_LIMIT],Text3D:gTollLabel[TOLL_LIMIT];
new Float:gTollPos[TOLL_LIMIT][4],Float:gTollBarrier[TOLL_LIMIT][4],Float:gTollCabin[TOLL_LIMIT][4];
new gTollVehicle[TOLL_LIMIT],gTollUntil[TOLL_LIMIT],gTollTimer;
stock TollFind(id){for(new i;i<gTollCount;i++)if(gTollId[i]==id)return i;return -1;}
stock TollLoad()
{
    for(new i;i<gTollCount;i++){DestroyObject(gTollArm[i]);DestroyObject(gTollBooth[i]);Delete3DTextLabel(gTollLabel[i]);gTollVehicle[i]=0;gTollUntil[i]=0;}
    gTollCount=0;
    new Cache:r=mysql_query(gDB,"SELECT * FROM toll_points WHERE enabled=1 ORDER BY id LIMIT 48");
    if(r==MYSQL_INVALID_CACHE)return 0;
    for(new i;i<cache_num_rows();i++)
    {
        cache_get_value_name_int(i,"id",gTollId[i]);cache_get_value_name_int(i,"fee",gTollFee[i]);
        cache_get_value_name_float(i,"x",gTollPos[i][0]);cache_get_value_name_float(i,"y",gTollPos[i][1]);cache_get_value_name_float(i,"z",gTollPos[i][2]);cache_get_value_name_float(i,"heading",gTollPos[i][3]);
        cache_get_value_name_float(i,"barrier_x",gTollBarrier[i][0]);cache_get_value_name_float(i,"barrier_y",gTollBarrier[i][1]);cache_get_value_name_float(i,"barrier_z",gTollBarrier[i][2]);cache_get_value_name_float(i,"barrier_a",gTollBarrier[i][3]);
        cache_get_value_name_float(i,"booth_x",gTollCabin[i][0]);cache_get_value_name_float(i,"booth_y",gTollCabin[i][1]);cache_get_value_name_float(i,"booth_z",gTollCabin[i][2]);cache_get_value_name_float(i,"booth_a",gTollCabin[i][3]);
        gTollArm[i]=CreateObject(968,gTollBarrier[i][0],gTollBarrier[i][1],gTollBarrier[i][2],0.0,0.0,gTollBarrier[i][3]);
        gTollBooth[i]=CreateObject(967,gTollCabin[i][0],gTollCabin[i][1],gTollCabin[i][2],0.0,0.0,gTollCabin[i][3]);
        new line[120];format(line,sizeof line,"Gise #%d | $%d\nSurucu: dur ve Y",gTollId[i],gTollFee[i]);
        gTollLabel[i]=Create3DTextLabel(line,0xD2B578FF,gTollPos[i][0],gTollPos[i][1],gTollPos[i][2]+1.2,16.0,0);gTollCount++;
    }
    cache_delete(r);return 1;
}
stock bool:TollOpenLane(i)
{
    return gTollVehicle[i]>0;
}
stock TollCloseLane(i)
{
    SetObjectRot(gTollArm[i],0.0,0.0,gTollBarrier[i][3]);gTollVehicle[i]=0;gTollUntil[i]=0;return 1;
}
forward TollTick();
public TollTick()
{
    for(new i;i<gTollCount;i++)if(TollOpenLane(i))
    {
        new vid=gTollVehicle[i],Float:x,Float:y,Float:z;
        if(IsValidVehicle(vid))GetVehiclePos(vid,x,y,z);
        new Float:dx=x-gTollBarrier[i][0],Float:dy=y-gTollBarrier[i][1];
        new bool:left=!IsValidVehicle(vid)||floatabs(z-gTollBarrier[i][2])>5.0||dx*dx+dy*dy>144.0;
        if(!left&&gettime()<gTollUntil[i])continue;
        new bool:clear=true;
        for(new p,limit=PlayerSlotLimit();p<limit;p++)if(IsPlayerConnected(p)&&GetPlayerVirtualWorld(p)==0&&IsPlayerInRangeOfPoint(p,5.0,gTollBarrier[i][0],gTollBarrier[i][1],gTollBarrier[i][2])){clear=false;break;}
        if(clear)TollCloseLane(i);
    }
    return 1;
}
stock TollStart(){if(!TollLoad())return 0;gTollTimer=SetTimer("TollTick",500,true);return gTollTimer!=0;}
stock TollStop(){if(gTollTimer)KillTimer(gTollTimer);gTollTimer=0;return 1;}
stock TollInteract(playerid,bool:confirmed=false)
{
    if(GetPlayerState(playerid)!=PLAYER_STATE_DRIVER||GetPlayerVirtualWorld(playerid)||GetPlayerInterior(playerid))return 0;
    new vid=GetPlayerVehicleID(playerid),Float:a;GetVehicleZAngle(vid,a);
    new nearest=-1,Float:best=25.0;
    for(new i;i<gTollCount;i++)
    {
        new Float:d=GetPlayerDistanceFromPoint(playerid,gTollPos[i][0],gTollPos[i][1],gTollPos[i][2]),Float:r=floatabs(a-gTollPos[i][3]);if(r>180.0)r=360.0-r;
        if(d*d<best&&r<70.0){nearest=i;best=d*d;}
    }
    if(nearest<0)return 0;
    new i=nearest,Float:x,Float:y,Float:z;GetVehicleVelocity(vid,x,y,z);
    if(x*x+y*y+z*z>0.0009)return AdminNotice(playerid,"Giseden gecmek icin durun.");
    if(TollOpenLane(i))return AdminNotice(playerid,gTollVehicle[i]==vid?"Gecis ucretin odendi. Devam et.":"Once diger aracin gecmesini bekle.");
    if(!gBankReady[playerid]||!AdminIdle(playerid))return AdminNotice(playerid,"Gise odemesi su anda yapilamiyor.");
    if(!confirmed)
    {
        gTollPendingId[playerid]=gTollId[i];gTollPendingVehicle[playerid]=vid;gTollPendingFee[playerid]=gTollFee[i];
        new body[140];format(body,sizeof body,"Gise #%d gecis bedeli: $%d.\nNakit odemeyi onayliyor musunuz?",gTollId[i],gTollFee[i]);
        ShowPlayerDialog(playerid,TOLL_DIALOG,DIALOG_STYLE_MSGBOX,"Savana | Gise",body,"Ode","Iptal");
        return 1;
    }
    if(gTollPendingId[playerid]!=gTollId[i]||gTollPendingVehicle[playerid]!=vid||gTollPendingFee[playerid]!=gTollFee[i])return AdminNotice(playerid,"Gise bilgileri degisti. Tekrar Y kullanin.");
    new cash,bank,fee=gTollFee[i];
    if(!InvSQL("START TRANSACTION"))return AdminNotice(playerid,"Veritabani mesgul.");
    if(!MarketWallet(playerid,cash,bank)||cash<fee||!MarketWriteWallet(playerid,cash-fee,bank)||!GovernmentPost(playerid,fee,"toll",gTollId[i])||!InvSQL("COMMIT")){InvSQL("ROLLBACK");return AdminNotice(playerid,"Gise icin nakit yetersiz veya islem basarisiz.");}
    MarketWalletHUD(playerid,cash-fee,bank);gTollVehicle[i]=vid;gTollUntil[i]=gettime()+20;
    SetObjectRot(gTollArm[i],0.0,-90.0,gTollBarrier[i][3]);SendClientMessage(playerid,COLOR_INFO,"Savana | Gise #%d: $%d odendi. Ilerleyebilirsiniz.",gTollId[i],fee);
    return 1;
}
stock TollDialog(playerid,dialogid,response)
{
    if(dialogid!=TOLL_DIALOG)return 0;
    if(response&&gTollPendingId[playerid])TollInteract(playerid,true);
    gTollPendingId[playerid]=0;gTollPendingVehicle[playerid]=0;gTollPendingFee[playerid]=0;
    return 1;
}
stock TollCommand(playerid,const cmdtext[])
{
    new cursor,cmd[32],arg[24],part[24],op;
    if(!AdminArg(cmdtext,cursor,cmd,sizeof cmd))return 0;
    if(!strcmp(cmd,"/giseekle",true))op=1;
    else if(!strcmp(cmd,"/giseduzenle",true))op=2;
    else if(!strcmp(cmd,"/gisesil",true))op=3;
    else if(!strcmp(cmd,"/giseucret",true))op=4;
    else if(!strcmp(cmd,"/giseliste",true))op=5;
    else if(!strcmp(cmd,"/gisegit",true))op=6;
    else return 0;
    if(!AdminLevel(playerid)||!AdminIdle(playerid)||GetPlayerState(playerid)!=PLAYER_STATE_ONFOOT||GetPlayerVirtualWorld(playerid)||GetPlayerInterior(playerid))return AdminNotice(playerid,"Admin ve dis ortam gerekli.");
    if(op==5)
    {
        for(new i;i<gTollCount;i++)SendClientMessage(playerid,COLOR_INFO,"Gise #%d | $%d | %.1f %.1f %.1f",gTollId[i],gTollFee[i],gTollPos[i][0],gTollPos[i][1],gTollPos[i][2]);
        return AdminNotice(playerid,"Gise listesi tamamlandi.");
    }
    new Float:x,Float:y,Float:z,Float:a,q[768],id,slot=-1;
    GetPlayerPos(playerid,x,y,z);GetPlayerFacingAngle(playerid,a);
    if(op==1)
    {
        if(gTollCount>=TOLL_LIMIT||!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"Gise kapasitesi veya komut hatali.");
        new Float:bx=x-floatsin(a,degrees)*4.0,Float:by=y+floatcos(a,degrees)*4.0;
        new Float:cx=bx+floatcos(a,degrees)*3.0,Float:cy=by+floatsin(a,degrees)*3.0;
        mysql_format(gDB,q,sizeof q,"INSERT INTO toll_points(x,y,z,heading,barrier_x,barrier_y,barrier_z,barrier_a,booth_x,booth_y,booth_z,booth_a) VALUES(%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f)",x,y,z,a,bx,by,z+0.35,a,cx,cy,z-1.0,a);
    }
    else
    {
        if(!AdminArg(cmdtext,cursor,arg,sizeof arg))return AdminNotice(playerid,"Gise ID gerekli.");
        id=AdminNumber(arg,1000000);slot=TollFind(id);if(slot<0)return AdminNotice(playerid,"Gise bulunamadi.");
        if(op==6)return AdminMove(playerid,playerid,gTollPos[slot][0],gTollPos[slot][1],gTollPos[slot][2],gTollPos[slot][3],"tollgoto");
        if(op==3)mysql_format(gDB,q,sizeof q,"UPDATE toll_points SET enabled=0 WHERE id=%d",id);
        else if(op==4)
        {
            if(!AdminArg(cmdtext,cursor,arg,sizeof arg)||!AdminEnd(cmdtext,cursor))return AdminNotice(playerid,"/giseucret ID ucret");
            new fee=AdminNumber(arg,10000);if(fee<1)return AdminNotice(playerid,"Ucret 1-10000 olmali.");
            mysql_format(gDB,q,sizeof q,"UPDATE toll_points SET fee=%d WHERE id=%d",fee,id);
        }
        else
        {
            if(!AdminArg(cmdtext,cursor,part,sizeof part))format(part,sizeof part,"odeme");
            if(!strcmp(part,"odeme",true))mysql_format(gDB,q,sizeof q,"UPDATE toll_points SET x=%f,y=%f,z=%f,heading=%f WHERE id=%d",x,y,z,a,id);
            else if(!strcmp(part,"bariyer",true))mysql_format(gDB,q,sizeof q,"UPDATE toll_points SET barrier_x=%f,barrier_y=%f,barrier_z=%f,barrier_a=%f WHERE id=%d",x,y,z,a,id);
            else if(!strcmp(part,"kabin",true))mysql_format(gDB,q,sizeof q,"UPDATE toll_points SET booth_x=%f,booth_y=%f,booth_z=%f,booth_a=%f WHERE id=%d",x,y,z,a,id);
            else return AdminNotice(playerid,"/giseduzenle ID odeme|bariyer|kabin");
        }
    }
    for(new i;i<gTollCount;i++)if(TollOpenLane(i))return AdminNotice(playerid,"Gecis tamamlanana kadar duzenleme yapilamaz.");
    if(!InvSQL(q))return AdminNotice(playerid,"Gise kaydedilemedi.");
    TollLoad();return AdminNotice(playerid,"Gise ayari kalici kaydedildi.");
}
