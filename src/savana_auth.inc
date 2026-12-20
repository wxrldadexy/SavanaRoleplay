// Async callbacks carry a generation so old work cannot affect a reused player slot.
forward AuthAccountLoaded(playerid, generation);
forward AuthPasswordHashed(playerid, generation);
forward AuthAccountCreated(playerid, generation);
forward AuthPasswordChecked(playerid, generation);
forward AuthWhitelistLoaded(playerid, generation);
forward AuthApplicationSaved(playerid,generation);
forward AuthTimeout(playerid, generation);
forward AuthKick(playerid, generation);

stock AuthClose(playerid, const message[])
{
    if (gAuthState[playerid] == AUTH_CLOSING) return 1;
    gAuthState[playerid] = AUTH_CLOSING;
    gPasswordHash[playerid][0] = EOS;
    if (gAuthTimer[playerid] != 0) KillTimer(gAuthTimer[playerid]);
    gAuthTimer[playerid] = 0;
    SendClientMessage(playerid, COLOR_ERROR, message);
    SetTimerEx("AuthKick", 400, false, "ii", playerid, gGeneration[playerid]);
    return 1;
}
public AuthKick(playerid, generation)
{
    if (SessionMatches(playerid, generation, AUTH_CLOSING)) Kick(playerid);
    return 1;
}
public AuthTimeout(playerid, generation)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    if (!IsPlayerConnected(playerid) || gGeneration[playerid] != generation) return 1;
    gAuthTimer[playerid] = 0;
    if (!SessionReady(playerid)) AuthClose(playerid, "Oturum suresi doldu. Yeniden baglanin.");
    return 1;
}
stock AuthStart(playerid)
{
    if (!DatabaseReady()) return AuthClose(playerid, "Kimlik sistemi bakimda.");
    if (!ValidAccountName(gAccountName[playerid]))
        return AuthClose(playerid, "Hesap adi 3-24 karakter; harf, rakam ve alt cizgi.");
    gAuthTimer[playerid] = SetTimerEx("AuthTimeout", AUTH_TIMEOUT_MS, false, "ii", playerid, gGeneration[playerid]);
    new query[240];
    mysql_format(gDB, query, sizeof query,
        "SELECT id,password_hash FROM accounts WHERE account_name='%e' LIMIT 1", gAccountName[playerid]);
    mysql_tquery(gDB, query, "AuthAccountLoaded", "ii", playerid, gGeneration[playerid]);
    return 1;
}
public AuthAccountLoaded(playerid, generation)
{
    if (!SessionMatches(playerid, generation, AUTH_LOOKUP)) return 1;
    AuthBackdrop(playerid);
    if (cache_num_rows() == 0)
    {
        gAuthState[playerid] = AUTH_REGISTER;
        ShowPlayerDialog(playerid, DIALOG_REGISTER, DIALOG_STYLE_PASSWORD, "Savana | Kayit",
            "12-64 karakterlik bir parola belirle.\nHesabin whitelist basvurusu onaylanana kadar oyuna giremezsin.",
            "Kaydol", "Cikis");
        return 1;
    }
    cache_get_value_name_int(0, "id", gAccountId[playerid]);
    cache_get_value_name(0, "password_hash", gPasswordHash[playerid], BCRYPT_HASH_LENGTH);
    if (gAccountId[playerid] <= 0 || strlen(gPasswordHash[playerid]) != 60)
        return AuthClose(playerid, "Hesap verisi gecersiz. Destek ile iletisim kurun.");
    gAuthState[playerid] = AUTH_LOGIN;
    ShowPlayerDialog(playerid, DIALOG_LOGIN, DIALOG_STYLE_PASSWORD, "Savana | Giris",
        "Hesap parolanizi girin.", "Giris", "Cikis");
    return 1;
}
stock AuthDialog(playerid, dialogid, response, inputtext[])
{
    if(dialogid==DIALOG_WHITELIST&&gAuthState[playerid]==AUTH_APPLICATION)
    {
        if(!response)return AuthClose(playerid,"Basvuru iptal edildi.");
        new len=strlen(inputtext),bool:valid=len>=15&&len<=140;
        for(new i;i<len;i++)if(inputtext[i]<32||inputtext[i]>126)valid=false;
        if(!valid){ShowPlayerDialog(playerid,DIALOG_WHITELIST,DIALOG_STYLE_INPUT,"Savana | Whitelist","15-140 ASCII karakter kullan. RP deneyimini ve kurallara yaklasimini yaz; kisisel bilgi girme.","Gonder","Cikis");return 1;}
        new q[550];mysql_format(gDB,q,sizeof q,"INSERT IGNORE INTO city_whitelist_applications(account_id,body) SELECT id,'%e' FROM accounts WHERE id=%d AND whitelist_status=0",inputtext,gAccountId[playerid]);
        gAuthState[playerid]=AUTH_APPLICATION_WAIT;
        if(!mysql_tquery(gDB,q,"AuthApplicationSaved","ii",playerid,gGeneration[playerid]))return AuthClose(playerid,"Basvuru kaydedilemedi.");
        return 1;
    }
    if (dialogid == DIALOG_REGISTER && gAuthState[playerid] == AUTH_REGISTER)
    {
        if (!response) return AuthClose(playerid, "Kayit iptal edildi.");
        if (!ValidPassword(inputtext))
        {
            ShowPlayerDialog(playerid, DIALOG_REGISTER, DIALOG_STYLE_PASSWORD, "Savana | Kayit",
                "Parola 12-64 karakter olmalidir.", "Kaydol", "Cikis");
            return 1;
        }
        gAuthState[playerid] = AUTH_HASHING;
        new callback[] = "AuthPasswordHashed", args[] = "ii";
        bcrypt_hash(inputtext, AUTH_COST, callback, args, playerid, gGeneration[playerid]);
        return 1;
    }
    if (dialogid == DIALOG_LOGIN && gAuthState[playerid] == AUTH_LOGIN)
    {
        if (!response) return AuthClose(playerid, "Giris iptal edildi.");
        if (!ValidPassword(inputtext))
        {
            gAttempts[playerid]++;
            if (gAttempts[playerid] >= AUTH_MAX_ATTEMPTS)
                return AuthClose(playerid, "Giris denemesi siniri doldu.");
            ShowPlayerDialog(playerid, DIALOG_LOGIN, DIALOG_STYLE_PASSWORD, "Savana | Giris",
                "Parola gecersiz. Yeniden deneyin.", "Giris", "Cikis");
            return 1;
        }
        gAuthState[playerid] = AUTH_VERIFYING;
        new callback[] = "AuthPasswordChecked", args[] = "ii";
        bcrypt_check(inputtext, gPasswordHash[playerid], callback, args, playerid, gGeneration[playerid]);
        return 1;
    }
    return 0;
}
public AuthPasswordHashed(playerid, generation)
{
    if (!SessionMatches(playerid, generation, AUTH_HASHING)) return 1;
    new hash[BCRYPT_HASH_LENGTH];
    bcrypt_get_hash(hash);
    if (strlen(hash) != 60) return AuthClose(playerid, "Parola olusturulamadi.");
    new query[350];
    // Registration never grants whitelist; schema default is pending.
    mysql_format(gDB, query, sizeof query,
        "INSERT IGNORE INTO accounts(account_name,password_hash) VALUES('%e','%e')",
        gAccountName[playerid], hash);
    gAuthState[playerid] = AUTH_INSERTING;
    mysql_tquery(gDB, query, "AuthAccountCreated", "ii", playerid, generation);
    return 1;
}
public AuthAccountCreated(playerid, generation)
{
    if (!SessionMatches(playerid, generation, AUTH_INSERTING)) return 1;
    if (cache_affected_rows() != 1)
        return AuthClose(playerid, "Kayit tamamlanamadi. Hesap mevcut olabilir.");
    printf("[SAVANA][AUTH] Registration pending whitelist");
    return AuthClose(playerid, "Hesap olusturuldu. Tekrar girerek whitelist basvurusu gonder.");
}
public AuthPasswordChecked(playerid, generation)
{
    if (!SessionMatches(playerid, generation, AUTH_VERIFYING)) return 1;
    if (!bcrypt_is_equal())
    {
        gAttempts[playerid]++;
        if (gAttempts[playerid] >= AUTH_MAX_ATTEMPTS)
            return AuthClose(playerid, "Giris denemesi siniri doldu.");
        gAuthState[playerid] = AUTH_LOGIN;
        ShowPlayerDialog(playerid, DIALOG_LOGIN, DIALOG_STYLE_PASSWORD, "Savana | Giris",
            "Parola gecersiz. Yeniden deneyin.", "Giris", "Cikis");
        return 1;
    }
    gPasswordHash[playerid][0] = EOS;
    gAuthState[playerid] = AUTH_APPROVAL;
    new query[512];
    mysql_format(gDB, query, sizeof query,
        "SELECT a.whitelist_status,COALESCE(m.ban_until,0) AS ban_until,COALESCE(m.mute_until,0) AS mute_until,(w.account_id IS NOT NULL) AS applied FROM accounts a LEFT JOIN account_moderation m ON m.account_id=a.id LEFT JOIN city_whitelist_applications w ON w.account_id=a.id WHERE a.id=%d LIMIT 1", gAccountId[playerid]);
    printf("[SAVANA][AUTH] Password verified; approval check account=%d",gAccountId[playerid]);
    if (!mysql_tquery(gDB, query, "AuthWhitelistLoaded", "ii", playerid, generation))
        return AuthClose(playerid,"Hesap onay sorgusu baslatilamadi.");
    return 1;
}
public AuthWhitelistLoaded(playerid, generation)
{
    if (!SessionMatches(playerid, generation, AUTH_APPROVAL)) return 1;
    new approval;
    if (cache_num_rows() != 1)
    {
        printf("[SAVANA][AUTH] Approval query returned unexpected rows account=%d",gAccountId[playerid]);
        return AuthClose(playerid, "Hesap onay bilgisi okunamadi.");
    }
    if (!cache_get_value_name_int(0, "whitelist_status", approval)) return AuthClose(playerid,"Whitelist bilgisi okunamadi.");
    if (approval != 1)
    {
        new applied,blocked;
        if(!cache_get_value_name_int(0,"applied",applied)||!cache_get_value_name_int(0,"ban_until",blocked))return AuthClose(playerid,"Basvuru bilgisi okunamadi.");
        if(blocked<0||blocked>gettime())return AuthClose(playerid,"Hesabiniz yasakli.");
        if(approval!=0||applied)return AuthClose(playerid,approval==2?"Whitelist basvurusu reddedildi.":"Whitelist basvurusu incelemede.");
        if(gAuthTimer[playerid])KillTimer(gAuthTimer[playerid]);
        gAuthTimer[playerid]=SetTimerEx("AuthTimeout",180000,false,"ii",playerid,generation);
        gAuthState[playerid]=AUTH_APPLICATION;
        ShowPlayerDialog(playerid,DIALOG_WHITELIST,DIALOG_STYLE_INPUT,"Savana | Whitelist","RP deneyimini ve kurallara yaklasimini yaz. 15-140 ASCII karakter; kisisel bilgi girme.","Gonder","Cikis");
        return 1;
    }
    new banUntil;
    if (!cache_get_value_name_int(0,"ban_until",banUntil) || !cache_get_value_name_int(0,"mute_until",gMuteUntil[playerid]))
        return AuthClose(playerid,"Hesap ceza bilgisi okunamadi.");
    if (banUntil<0 || banUntil>gettime()) return AuthClose(playerid,"Hesabiniz yasakli.");
    if (gAuthTimer[playerid] != 0) KillTimer(gAuthTimer[playerid]);
    gAuthTimer[playerid] = 0;
    gAuthState[playerid] = AUTH_READY;
    printf("[SAVANA][AUTH] Login approved account=%d", gAccountId[playerid]);
    return CharacterStart(playerid);
}

public AuthApplicationSaved(playerid,generation)
{
    if(!SessionMatches(playerid,generation,AUTH_APPLICATION_WAIT))return 1;
    return AuthClose(playerid,cache_affected_rows()==1?"Whitelist basvurun gonderildi.":"Basvuru zaten kayitli veya kaydedilemedi.");
}
