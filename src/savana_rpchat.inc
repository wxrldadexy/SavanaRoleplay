// Local, character-only roleplay communication. No global broadcast.
#define RP_CHAT_MAX (100)
#define RP_CHAT_COOLDOWN (850)
enum E_RP_CHAT { RP_IC, RP_ME, RP_DO, RP_OOC, RP_SHOUT, RP_WHISPER }
new const gRPCommands[][] = {"/me", "/do", "/b", "/s", "/w"};
new gRPLastChat[MAX_PLAYERS];
new bool:gRPHasChat[MAX_PLAYERS];

stock RPChatReset(playerid)
{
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
stock RPChatSend(playerid, E_RP_CHAT:kind, const input[], bool:automatic = false)
{
    if (!CharacterReady(playerid)) return 1;
    if (!automatic && gMuteUntil[playerid]>gettime()) { SendClientMessage(playerid,COLOR_ERROR,"Savana | Sohbet cezaniz devam ediyor."); return 1; }
    new length = strlen(input);
    if (length > RP_CHAT_MAX)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Savana | Mesaj en fazla 100 karakter olabilir.");
        return 1;
    }
    new clean[RP_CHAT_MAX+1], n, bool:nonspace;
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
    switch (kind)
    {
        case RP_IC: format(line, sizeof line, "%s: %s", name, clean);
        case RP_ME: { colour = 0xC3A2E8FF; format(line, sizeof line, "* %s %s", name, clean); }
        case RP_DO: { colour = 0x92D39AFF; format(line, sizeof line, "* %s (( %s ))", clean, name); }
        case RP_OOC: { colour = 0xB0B0B0FF; format(line, sizeof line, "(( %s: %s ))", name, clean); }
        case RP_SHOUT: { radius = 40.0; format(line, sizeof line, "%s bagirir: %s", name, clean); }
        case RP_WHISPER: { radius = 5.0; colour = 0xD5D5D5FF; format(line, sizeof line, "%s fisildar: %s", name, clean); }
    }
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


