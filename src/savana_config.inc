#define SAVANA_SCHEMA_VERSION (55)
#define HOSPITAL_MENU_MODE (21)
#define MDT_MODE (23)
#define HOSPITAL_WORLD (740001)
#define LOCKPICK_MODE (20)
#define BUYBACK_MODE (19)
#define NEWS_MODE (17)
#define HELP_MODE (18)
#define CITY_MODE (16)
#define BETA_MODE (15)
#define FAC_MODE (14)
#define JAIL_WORLD (1900000)
#define ECO_MODE (13)
#define SERVICE_MODE (12)
#define BINCO_MODE (10)
#define AUTH_TIMEOUT_MS (60000)
#define AUTH_MAX_ATTEMPTS (3)
#define AUTH_COST (12)
#define COLOR_INFO 0x7EC8FFFF
#define COLOR_ERROR 0xE98989FF
#define DIALOG_LOGIN (1000)
#define DIALOG_REGISTER (1001)
#define DIALOG_WHITELIST (1002)

stock bool:ValidAccountName(const name[])
{
    new len = strlen(name);
    if (len < 3 || len > MAX_PLAYER_NAME) return false;
    for (new i = 0; i < len; i++)
    {
        new c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_')) return false;
    }
    return true;
}
stock bool:ValidPassword(const password[])
{
    // bcrypt has a 72-byte limit. The legacy client uses single-byte text.
    new len = strlen(password);
    return len >= 12 && len <= 64;
}


// GetMaxPlayers reflects the configured server capacity. Keep array bounds even
// when a deployment configures more slots than this gamemode was built for.
stock PlayerSlotLimit()
{
    new slots = GetMaxPlayers();
    return (slots > 0 && slots < MAX_PLAYERS) ? slots : MAX_PLAYERS;
}

new gMarketBiz[MAX_PLAYERS];
new gVehicleMode[MAX_PLAYERS];


// Stable point slots; legacy market/Binco IDs are reserved and never reused.
#define PUBLIC_SLOT_LIMIT (128)
#define PUBLIC_ACTIVE_LIMIT (96)
new bool:gPublicActive[7][PUBLIC_SLOT_LIMIT],bool:gPublicUsed[7][PUBLIC_SLOT_LIMIT];
new Float:gPublicPos[7][PUBLIC_SLOT_LIMIT][3],Float:gRepairHeading[PUBLIC_SLOT_LIMIT];
new gPublicAddress[7][PUBLIC_SLOT_LIMIT];
stock bool:PublicPointActive(kind,index)
{
    return kind>=0&&kind<7&&index>=0&&index<PUBLIC_SLOT_LIMIT&&gPublicActive[kind][index];
}
