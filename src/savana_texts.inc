// Human-editable labels. Values are literal and cannot inject format specifiers.
#define SAVANA_TEXT_LIMIT (96)
new gSavanaTextCount;
new gSavanaTextKey[SAVANA_TEXT_LIMIT][144],gSavanaTextValue[SAVANA_TEXT_LIMIT][180];
stock SavanaTextRead(const path[])
{
    if(!fexist(path))return 1;
    new File:file=fopen(path,io_read);
    if(!file)return 0;
    new line[340],len,split;
    while(gSavanaTextCount<SAVANA_TEXT_LIMIT&&fread(file,line))
    {
        len=strlen(line);
        while(len>0&&(line[len-1]==10||line[len-1]==13)){line[--len]=EOS;}
        if(!len||line[0]=='#')continue;
        split=strfind(line,"=");
        if(split<=0||split>=144||len-split>180)continue;
        strmid(gSavanaTextKey[gSavanaTextCount],line,0,split,144);
        strmid(gSavanaTextValue[gSavanaTextCount],line,split+1,len,180);
        gSavanaTextCount++;
    }
    fclose(file);return 1;
}
stock SavanaTextLoad()
{
    gSavanaTextCount=0;
    SavanaTextRead("marker_yazilari.ini");
    SavanaTextRead("sistem_yazilari.ini");
    return 1;
}
stock SavanaText(const key[],const fallback[],out[],size)
{
    for(new i;i<gSavanaTextCount;i++)if(!strcmp(key,gSavanaTextKey[i],false))
    {format(out,size,"%s",gSavanaTextValue[i]);return 1;}
    format(out,size,"%s",fallback);return 1;
}
