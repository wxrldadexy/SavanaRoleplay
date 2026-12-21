stock HelpSnapshot(playerid)
{
    CEF_EmitEvent(playerid,gCefBrowser[playerid],"savana:help",CEF_INT(AdminLevel(playerid)));
    return 1;
}
stock HelpCommand(playerid,const cmdtext[])
{
    if(strcmp(cmdtext,"/yardim",true))return 0;
    if(!CharacterReady(playerid)||gCefOpen[playerid])return AdminNotice(playerid,"Once diger menuyu kapatin.");
    return SavanaCefOpenMode(playerid,HELP_MODE);
}
