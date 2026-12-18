new MySQL:gDB = MYSQL_INVALID_HANDLE;
new bool:gDatabaseReady;

stock DatabaseStart()
{
    gDatabaseReady = false;
    gDB = mysql_connect_file("mysql.ini");
    if (gDB == MYSQL_INVALID_HANDLE || mysql_errno(gDB) != 0)
    {
        print("[SAVANA][DB] Baglanti kurulamadi; giris kapali.");
        return 0;
    }
    new Cache:result = mysql_query(gDB, "SELECT MAX(version) AS version FROM schema_migrations");
    if (mysql_errno(gDB) != 0 || result == MYSQL_INVALID_CACHE)
    {
        print("[SAVANA][DB] Migration kontrolu basarisiz; giris kapali.");
        return 0;
    }
    new version;
    if (cache_num_rows() == 1) cache_get_value_name_int(0, "version", version);
    cache_delete(result);
    if (version != SAVANA_SCHEMA_VERSION)
    {
        print("[SAVANA][DB] Schema surumu uyumsuz; giris kapali.");
        return 0;
    }
    gDatabaseReady = true;
    return 1;
}
stock bool:DatabaseReady()
{
    return gDatabaseReady;
}
stock DatabaseStop()
{
    gDatabaseReady = false;
    if (gDB != MYSQL_INVALID_HANDLE) mysql_close(gDB);
    gDB = MYSQL_INVALID_HANDLE;
    return 1;
}
