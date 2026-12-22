// Local, character-only roleplay communication. No global broadcast.
#define RP_CHAT_MAX (100)
#define RP_CHAT_COOLDOWN (850)
enum E_RP_CHAT { RP_IC, RP_ME, RP_DO, RP_OOC, RP_SHOUT, RP_WHISPER, RP_LOW, RP_MELOW, RP_DOLOW, RP_TARGET, RP_TARGETLOW, RP_TARGETSHOUT, RP_AME, RP_ADO, RP_SME, RP_SDO }
new const gRPCommands[][] = {"/me", "/do", "/b", "/s", "/w", "/l", "/melow", "/dolow"};
new gRPLastChat[MAX_PLAYERS];
new bool:gRPHasChat[MAX_PLAYERS];
new gRPAnimStyle[MAX_PLAYERS],gRPSceneTimer[MAX_PLAYERS],Text3D:gRPSceneLabel[MAX_PLAYERS],bool:gRPSceneActive[MAX_PLAYERS];
forward RPSceneExpire(playerid,generation);
stock RPSceneClear(playerid)
{
    if(gRPSceneTimer[playerid])KillTimer(gRPSceneTimer[playerid]);
    gRPSceneTimer[playerid]=0;
    if(gRPSceneActive[playerid])Delete3DTextLabel(gRPSceneLabel[playerid]);
    gRPSceneActive[playerid]=false;
    return 1;
}
public RPSceneExpire(playerid,generation)
{
    if(gGeneration[playerid]==generation){gRPSceneTimer[playerid]=0;RPSceneClear(playerid);}
    return 1;
}
forward RPChatAnimate(playerid);
forward bool:AdminArg(const input[],&cursor,output[],size);
forward bool:AdminEnd(const input[],cursor);

stock RPChatReset(playerid)
{
    RPSceneClear(playerid);gRPAnimStyle[playerid]=0;
    gRPLastChat[playerid] = 0;
    gRPHasChat[playerid] = false;
}
stock RPChatTurkish(text[])
{
    new read, write, a, b, mapped;
    while (text[read])
    {
        a = text[read];
        switch(a)
        {
            case 0x011E:a=0xD0;
            case 0x011F:a=0xF0;
            case 0x0130:a=0xDD;
            case 0x0131:a=0xFD;
            case 0x015E:a=0xDE;
            case 0x015F:a=0xFE;
        }
        if(text[read]>255){text[write++]=a<=255?a:63;read++;continue;}
        a &= 0xFF;
        b = text[read+1] & 0xFF;
        mapped = 0;
        if (a == 0xC3)
        {
            switch (b)
            {
                case 0x87,0xA7,0x96,0xB6,0x9C,0xBC: mapped = b+0x40;
            }
        }
        else if (a == 0xC4)
        {
            switch (b)
            {
                case 0x9E: mapped=0xD0;
                case 0x9F: mapped=0xF0;
                case 0xB0: mapped=0xDD;
                case 0xB1: mapped=0xFD;
            }
        }
        else if (a == 0xC5)
        {
            switch (b)
            {
                case 0x9E: mapped=0xDE;
                case 0x9F: mapped=0xFE;
            }
        }
        if (mapped) { text[write++] = mapped; read += 2; }
        else text[write++] = text[read++];
    }
    text[write] = EOS;
}
stock RPChatLetterCase(c,bool:upper)
{
    if(upper)
    {
        switch(c)
        {
            case 'i':return 0xDD;
            case 0xFD:return 'I';
            case 0xE7,0xF0,0xF6,0xFE,0xFC:return c-32;
        }
        if(c>='a'&&c<='z')return c-32;
    }
    else
    {
        switch(c)
        {
            case 'I':return 0xFD;
            case 0xDD:return 'i';
            case 0xC7,0xD0,0xD6,0xDE,0xDC:return c+32;
        }
        if(c>='A'&&c<='Z')return c+32;
    }
    return c;
}
stock RPChatFormat(E_RP_CHAT:kind,text[],capacity)
{
    new bool:spoken=kind==RP_IC||kind==RP_SHOUT||kind==RP_WHISPER||kind==RP_LOW||kind==RP_TARGET||kind==RP_TARGETLOW||kind==RP_TARGETSHOUT;
    new bool:action=kind==RP_ME||kind==RP_MELOW||kind==RP_AME||kind==RP_SME;
    if(!spoken&&!action)return 1; // /do and OOC remain byte-for-byte unchanged after sanitation.
    new start,len=strlen(text);
    while(start<len&&text[start]==' ')start++;
    if(start==len)return 1;
    if(start){for(new i;i<=len-start;i++)text[i]=text[i+start];len-=start;}
    while(len>0&&text[len-1]==' ')text[--len]=EOS;
    text[0]=RPChatLetterCase(text[0],spoken);
    if(spoken&&len>0&&len<capacity-1&&text[len-1]!='.'&&text[len-1]!='!'&&text[len-1]!='?')
    {text[len++]='.';text[len]=EOS;}
    return 1;
}
stock RPChatSend(playerid, E_RP_CHAT:kind, const input[], bool:automatic = false,target=INVALID_PLAYER_ID,duration=5)
{
    if (!CharacterReady(playerid)) return 1;
    if (!automatic && (gMuteUntil[playerid]>gettime()||gMuteUntil[playerid]<0)) { SendClientMessage(playerid,COLOR_ERROR,"Savana | Sohbet cezaniz devam ediyor."); return 1; }
    new length = strlen(input);
    if (length > RP_CHAT_MAX)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Mesaj en fazla 100 karakter olabilir.");
        return 1;
    }
    new clean[RP_CHAT_MAX+2], n, bool:nonspace;
    for (new i = 0; i < length; i++)
    {
        // Keep legacy client Turkish bytes, but reject control and colour markup.
        if (input[i] < 32 || input[i] == '{' || input[i] == '}') continue;
        clean[n++] = input[i];
        if (input[i] != ' ') nonspace = true;
    }
    clean[n] = EOS;
    RPChatTurkish(clean);
    if (!nonspace)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Mesajinizi yazin.");
        return 1;
    }
    RPChatFormat(kind,clean,sizeof clean);
    // Only fixed, server-generated item emotes bypass manual chat cooldown.
    if (automatic && kind != RP_ME && kind != RP_DO) return 1;
    if (!automatic && gRPHasChat[playerid] && GetTickCount()-gRPLastChat[playerid] < RP_CHAT_COOLDOWN)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Lutfen biraz bekleyin.");
        return 1;
    }
    if (!automatic)
    {
        gRPHasChat[playerid] = true;
        gRPLastChat[playerid] = GetTickCount();
    }

    new name[25], line[145], colour = 0xFFFFFFFF;
    new Float:radius = 20.0;
    CharDisplayName(gCharName[playerid], name, sizeof name);
    if(kind==RP_IC && CallTalk(playerid,name,clean))return 1;
    if(kind==RP_TARGET||kind==RP_TARGETLOW||kind==RP_TARGETSHOUT)
    {
        radius=kind==RP_TARGETLOW?10.0:kind==RP_TARGETSHOUT?40.0:20.0;
        new Float:tx,Float:ty,Float:tz;
        if(target<0||target>=MAX_PLAYERS||target==playerid||!IsPlayerConnected(target)||!CharacterReady(target)||GetPlayerVirtualWorld(target)!=GetPlayerVirtualWorld(playerid)||GetPlayerInterior(target)!=GetPlayerInterior(playerid))return SendClientMessage(playerid,COLOR_ERROR,"Savana | Hedef oyuncu yakinda degil.");
        GetPlayerPos(target,tx,ty,tz);
        if(!IsPlayerInRangeOfPoint(playerid,radius,tx,ty,tz))return SendClientMessage(playerid,COLOR_ERROR,"Savana | Hedef oyuncu yakinda degil.");
        new recipient[25];CharDisplayName(gCharName[target],recipient,sizeof recipient);
        if(strlen(clean)>80){clean[79]=EOS;RPChatFormat(kind,clean,sizeof clean);}
        format(line,sizeof line,"%s (%s%s): %s",name,kind==RP_TARGETLOW?"kisik sesle ":kind==RP_TARGETSHOUT?"bagirarak ":"",recipient,clean);
    }
    switch (kind)
    {
        case RP_IC: format(line, sizeof line, "%s: %s", name, clean);
        case RP_ME: { colour = 0xC3A2E8FF; format(line, sizeof line, "* %s %s", name, clean); }
        case RP_DO: { colour = 0x92D39AFF; format(line, sizeof line, "* %s (( %s ))", clean, name); }
        case RP_OOC: { colour = 0xB0B0B0FF; format(line, sizeof line, "(( %s: %s ))", name, clean); }
        case RP_SHOUT: { radius = 40.0; format(line, sizeof line, "%s bagirir: %s", name, clean); }
        case RP_LOW: { radius=10.0;colour=0xD5D5D5FF;format(line,sizeof line,"%s kisik sesle: %s",name,clean); }
        case RP_MELOW: { radius=5.0;colour=0xC3A2E8FF;format(line,sizeof line,"* %s %s",name,clean); }
        case RP_DOLOW: { radius=5.0;colour=0x92D39AFF;format(line,sizeof line,"* %s (( %s ))",clean,name); }
        case RP_AME,RP_SME: { colour=0xC3A2E8FF;format(line,sizeof line,"* %s",clean); }
        case RP_ADO,RP_SDO: { colour=0x92D39AFF;format(line,sizeof line,"* %s",clean); }
        case RP_WHISPER: { radius = 5.0; colour = 0xD5D5D5FF; format(line, sizeof line, "%s fisildar: %s", name, clean); }
    }
    if(kind==RP_AME||kind==RP_ADO||kind==RP_SME||kind==RP_SDO)
    {
        SetPlayerChatBubble(playerid,line,colour,15.0,duration*1000);
        return 1;
    }
    if(kind==RP_IC||kind==RP_LOW||kind==RP_SHOUT||kind==RP_WHISPER||kind==RP_TARGET||kind==RP_TARGETLOW||kind==RP_TARGETSHOUT)RPChatAnimate(playerid);
    new Float:x, Float:y, Float:z;
    GetPlayerPos(playerid, x, y, z);
    new world = GetPlayerVirtualWorld(playerid), interior = GetPlayerInterior(playerid);
    for (new i, slotLimit = PlayerSlotLimit(); i < slotLimit; i++)
    {
        if (!CharacterReady(i) || !IsPlayerConnected(i) || IsPlayerNPC(i)) continue;
        if (GetPlayerVirtualWorld(i) != world || GetPlayerInterior(i) != interior) continue;
        if (!IsPlayerInRangeOfPoint(i, radius, x, y, z)) continue;
        SendClientMessage(i, colour, "%s", line);
    }
    return 1;
}
stock RPChatCommand(playerid, const cmdtext[])
{
    if (!CharacterReady(playerid)) return 0;
    if (!strcmp(cmdtext, "/rpkomutlar", true))
    {
        SendClientMessage(playerid, COLOR_INFO, "Savana | IC: normal sohbet (20m), /me eylem, /do durum, /b yerel OOC (20m).");
        SendClientMessage(playerid, COLOR_INFO, "Savana | /s mesaj (bagirma: 40m), /w mesaj (fisildama: 5m).");
        return 1;
    }
    if(!strcmp(cmdtext,"/ccmy",true))
    {
        for(new i;i<45;i++)SendClientMessage(playerid,-1," ");
        return 1;
    }
    new cursor,command[24],arg[12],type=-1;
    if(!AdminArg(cmdtext,cursor,command,sizeof command))return 0;
    if(!strcmp(command,"/to",true))type=_:RP_TARGET;
    else if(!strcmp(command,"/lto",true))type=_:RP_TARGETLOW;
    else if(!strcmp(command,"/sto",true))type=_:RP_TARGETSHOUT;
    else if(!strcmp(command,"/sme",true))type=_:RP_SME;
    else if(!strcmp(command,"/sdo",true))type=_:RP_SDO;
    else if(!strcmp(command,"/ame",true)||!strcmp(command,"/ado",true))
    {
        while(cmdtext[cursor]==' ')cursor++;
        return RPChatSend(playerid,!strcmp(command,"/ame",true)?RP_AME:RP_ADO,cmdtext[cursor]);
    }
    else if(!strcmp(command,"/sohbetanim",true))
    {
        if(!AdminArg(cmdtext,cursor,arg,sizeof arg)||!AdminEnd(cmdtext,cursor))return SendClientMessage(playerid,COLOR_INFO,"/sohbetanim 0 (kapali), 1 (normal), 2/3 (el hareketli)");
        new style=AdminNumber(arg,3);if(style<0)return SendClientMessage(playerid,COLOR_ERROR,"Savana | Secim 0-3 olmali.");
        gRPAnimStyle[playerid]=style;return SendClientMessage(playerid,COLOR_INFO,"Savana | Sohbet animasyonu: %d",style);
    }
    else if(!strcmp(command,"/senaryo",true))
    {
        if((gMuteUntil[playerid]>gettime()||gMuteUntil[playerid]<0))return SendClientMessage(playerid,COLOR_ERROR,"Savana | Sohbet cezaniz devam ediyor.");
        while(cmdtext[cursor]==' ')cursor++;
        if(!strcmp(cmdtext[cursor],"sil",true))return RPSceneClear(playerid);
        new len=strlen(cmdtext[cursor]);if(len<3||len>100)return SendClientMessage(playerid,COLOR_ERROR,"/senaryo [3-100 karakter] veya /senaryo sil");
        if(gRPSceneActive[playerid])return SendClientMessage(playerid,COLOR_ERROR,"Savana | Once /senaryo sil kullanin.");
        new clean[101],n;for(new i=cursor;cmdtext[i];i++)if(cmdtext[i]>=32&&cmdtext[i]!='{'&&cmdtext[i]!='}')clean[n++]=cmdtext[i];
        clean[n]=EOS;RPChatTurkish(clean);if(n<3)return 1;
        new Float:x,Float:y,Float:z;GetPlayerPos(playerid,x,y,z);
        gRPSceneLabel[playerid]=Create3DTextLabel(clean,0x92D39AFF,x,y,z+0.8,12.0,GetPlayerVirtualWorld(playerid),true);
        if(gRPSceneLabel[playerid]==Text3D:0xFFFF)return 1;
        gRPSceneActive[playerid]=true;gRPSceneTimer[playerid]=SetTimerEx("RPSceneExpire",120000,false,"ii",playerid,gGeneration[playerid]);
        return SendClientMessage(playerid,COLOR_INFO,"Savana | Senaryo yazisi 2 dakika boyunca gorunecek.");
    }
    if(type>=0)
    {
        if(!AdminArg(cmdtext,cursor,arg,sizeof arg))return SendClientMessage(playerid,COLOR_ERROR,"Kullanim: %s [ID veya saniye] [mesaj]",command);
        new num=AdminNumber(arg,(type==_:RP_SME||type==_:RP_SDO)?60:MAX_PLAYERS-1);
        while(cmdtext[cursor]==' ')cursor++;
        if(type==_:RP_SME||type==_:RP_SDO)
        {
            if(num<1)return SendClientMessage(playerid,COLOR_ERROR,"Savana | Sure 1-60 saniye olmali.");
            return RPChatSend(playerid,E_RP_CHAT:type,cmdtext[cursor],false,INVALID_PLAYER_ID,num);
        }
        if(num<0)return SendClientMessage(playerid,COLOR_ERROR,"Savana | Oyuncu ID hatali.");
        return RPChatSend(playerid,E_RP_CHAT:type,cmdtext[cursor],false,num);
    }
    for (new i = 0; i < sizeof gRPCommands; i++)
    {
        new len = strlen(gRPCommands[i]);
        if (strcmp(cmdtext, gRPCommands[i], true, len)) continue;
        if (cmdtext[len] != EOS && cmdtext[len] != ' ') continue;
        if (cmdtext[len] == EOS)
        {
            SendClientMessage(playerid, COLOR_ERROR, "Kullanim: %s [mesaj]", gRPCommands[i]);
            return 1;
        }
        return RPChatSend(playerid, E_RP_CHAT:(i+1), cmdtext[len+1]);
    }
    return 0;
}


