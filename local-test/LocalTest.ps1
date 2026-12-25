param(
    [ValidateSet('Start','Approve','Smoke','Admin','UCP')][string]$Mode = 'Start'
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
Set-Location $PSScriptRoot
$server = Join-Path $PSScriptRoot 'server'
$runtime = Join-Path $PSScriptRoot 'local-data'
$dbPort = 33307
$gamePort = 7777
$version = '11.4.14'
New-Item -ItemType Directory -Path $runtime -Force | Out-Null
$secretFile = Join-Path $runtime 'credentials.json'
$rootCnf = Join-Path $runtime 'root-client.ini'
$database = Join-Path $runtime 'database'
$dist = Join-Path $runtime "mariadb-$version-winx64"
$log = Join-Path $runtime 'mariadb.log'
$serverProcess = $null
$dbProcess = $null

function New-Secret {
    $bytes = New-Object byte[] 24
    $rng = [System.Security.Cryptography.RandomNumberGenerator]::Create()
    try { $rng.GetBytes($bytes) } finally { $rng.Dispose() }
    return ([BitConverter]::ToString($bytes) -replace '-','').ToLowerInvariant()
}
function Port-Open([int]$port) {
    $tcp = New-Object System.Net.Sockets.TcpClient
    try { $tcp.Connect('127.0.0.1', $port); return $true } catch { return $false } finally { $tcp.Dispose() }
}
function Find-MariaExe([string[]]$names) {
    foreach ($name in $names) {
        $p = Join-Path $dist "bin/$name"
        if (Test-Path $p) { return $p }
    }
    throw "MariaDB programi bulunamadi: $($names -join ', ')"
}
function Install-MariaDB {
    if (Test-Path (Join-Path $dist 'bin/mariadbd.exe')) { return }
    Write-Host 'Ilk kurulum: MariaDB portable resmi arsivden indiriliyor...'
    $name = "mariadb-$version-winx64.zip"
    $zip = Join-Path $runtime $name
    $base = "https://archive.mariadb.org/mariadb-$version/winx64-packages"
    $checksums = (Invoke-WebRequest -UseBasicParsing "$base/sha256sums.txt").Content
    if ($checksums -is [byte[]]) { $checksums = [Text.Encoding]::UTF8.GetString($checksums) }
    $pattern = '(?im)^([a-f0-9]{64})\s+\*?(?:\./)?' + [regex]::Escape($name) + '\s*$'
    $m = [regex]::Match([string]$checksums, $pattern)
    if (!$m.Success) { throw 'Resmi SHA256 listesinde MariaDB paketi bulunamadi.' }
    if ($m.Groups[1].Value -ne '9d9b410eb7b65f6616f29d933d76ee90cf7af4ba179a2d437e0f09f5bf6650df') { throw 'MariaDB yayinlanan SHA256 degeri beklenen surumden farkli.' }
    if (!(Test-Path $zip)) { Invoke-WebRequest -UseBasicParsing "$base/$name" -OutFile $zip }
    if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne $m.Groups[1].Value) {
        throw "MariaDB SHA256 dogrulamasi basarisiz. local-data icindeki zipi kontrol edin."
    }
    Expand-Archive $zip $runtime -Force
    if (!(Test-Path (Join-Path $dist 'bin/mariadbd.exe'))) { throw 'MariaDB arsivi beklenen yapida degil.' }
}
function Invoke-Sql([string]$sql, [switch]$Quiet) {
    $client = Find-MariaExe @('mariadb.exe','mysql.exe')
    $sql | & $client "--defaults-extra-file=$rootCnf" --protocol=tcp --host=127.0.0.1 "--port=$dbPort" --batch --skip-column-names
    if ($LASTEXITCODE -ne 0) { throw 'Yerel SQL islemi basarisiz.' }
}
function Write-RootConfig($credentials) {
    @("[client]","user=root","password=$($credentials.root)") | Set-Content -Path $rootCnf -Encoding ASCII
}
function Wait-Db($process) {
    $client = Find-MariaExe @('mariadb.exe','mysql.exe')
    for ($i=0; $i -lt 60; $i++) {
        if ($process.HasExited) { throw "MariaDB kapandi. $log dosyasini kontrol edin." }
        if (Port-Open $dbPort) {
            try {
                $result = & $client "--defaults-extra-file=$rootCnf" --protocol=tcp --host=127.0.0.1 "--port=$dbPort" --batch --skip-column-names --execute="SELECT 1" 2>$null
                if ($LASTEXITCODE -eq 0 -and $result -eq '1') { return }
            } catch {}
        }
        Start-Sleep -Seconds 1
    }
    throw "MariaDB baslamadi: $log"
}
if ($Mode -eq 'UCP') {
    if (!(Test-Path $secretFile) -or !(Test-Path $rootCnf) -or !(Port-Open $dbPort)) { throw 'Once Baslat.cmd ile sunucuyu acin.' }
    Write-Host 'Savana UCP - yerel whitelist yonetimi'
    Invoke-Sql "SELECT a.id,a.account_name,COALESCE(w.body,'Basvuru metni yok') FROM savana.accounts a LEFT JOIN savana.city_whitelist_applications w ON w.account_id=a.id WHERE a.whitelist_status=0 ORDER BY a.id LIMIT 100;"
    $account = Read-Host 'Hesap adi (bos = cikis)'
    if (!$account) { exit 0 }
    if ($account -cnotmatch '^[A-Za-z0-9_]{3,24}$') { throw 'Gecersiz hesap adi.' }
    Invoke-Sql "SELECT c.id,c.character_name,c.slot FROM savana.characters c JOIN savana.accounts a ON a.id=c.account_id WHERE a.account_name='$account' ORDER BY c.slot;"
    $decision=Read-Host '1 Onayla / 2 Reddet'
    if ($decision -cnotmatch '^[12]$') { throw 'Gecersiz karar.' }
    if ((Read-Host "$account icin karar $decision kaydedilsin mi? E/H") -ne 'E') { exit 0 }
    $r=Invoke-Sql "START TRANSACTION; UPDATE savana.accounts SET whitelist_status=$decision WHERE account_name='$account' AND whitelist_status=0; SET @changed=ROW_COUNT(); INSERT INTO savana.city_whitelist_review(account_id,decision) SELECT id,$decision FROM savana.accounts WHERE account_name='$account' AND @changed=1; SELECT @changed; COMMIT;"
    if ([string]$r -ne '1') { throw 'Bekleyen hesap bulunamadi.' }
    Write-Host 'Karar kaydedildi.'
    exit 0
}
if ($Mode -eq 'Approve') {
    if (!(Test-Path $secretFile) -or !(Test-Path $rootCnf) -or !(Port-Open $dbPort)) {
        throw 'Once Baslat.cmd ile Savana yerel sunucusunu acin.'
    }
    $account = Read-Host 'Onaylanacak mevcut oyun hesap adi'
    if ($account -cnotmatch '^[A-Za-z0-9_]{3,24}$') { throw 'Gecersiz hesap adi.' }
    $result = Invoke-Sql "UPDATE savana.accounts SET whitelist_status=1 WHERE account_name='$account'; SELECT ROW_COUNT(); SELECT CONCAT(account_name, ': ', whitelist_status) FROM savana.accounts WHERE account_name='$account';"
    if (!$result -or @($result).Count -lt 2) { Write-Host 'Hesap bulunamadi. Once oyundan kayit olun.'; exit 1 }
    Write-Host ($result | Out-String)
    Write-Host 'Whitelist onaylandi. Oyuna tekrar baglanin.'
    exit 0
}
if ($Mode -eq 'Admin') {
    if (!(Test-Path $secretFile) -or !(Test-Path $rootCnf) -or !(Port-Open $dbPort)) {
        throw 'Once Baslat.cmd ile Savana yerel sunucusunu acin.'
    }
    $account = Read-Host 'Oyuna giris yaptiginiz hesap adi (karakter adi degil)'
    if ($account -cnotmatch '^[A-Za-z0-9_]{3,24}$') { throw 'Gecersiz hesap adi.' }
    $id = Invoke-Sql "SELECT id FROM savana.accounts WHERE account_name='$account' AND whitelist_status=1;"
    if ([string]$id -cnotmatch '^[1-9][0-9]*$') { throw 'Whitelist onayli hesap bulunamadi.' }
    $level = Read-Host 'Yetki seviyesi (2=Yonetici, 1=Moderator, 0=Kaldir)'
    if ($level -cnotmatch '^[012]$') { throw 'Gecersiz yetki seviyesi.' }
    $confirm = Read-Host "$account icin seviye $level ayarlansin mi? (E/H)"
    if ($confirm -ne 'E') { Write-Host 'Islem iptal edildi.'; exit 0 }
    if ($level -eq '0') {
        Invoke-Sql "DELETE FROM savana.account_admins WHERE account_id=$id;" | Out-Null
    } else {
        Invoke-Sql "INSERT INTO savana.account_admins(account_id,admin_level) VALUES($id,$level) ON DUPLICATE KEY UPDATE admin_level=VALUES(admin_level),granted_at=CURRENT_TIMESTAMP;" | Out-Null
    }
    Write-Host "Yetki ayarlandi: $account, seviye $level. Oyunda /admin yazin."
    exit 0
}
if (!(Test-Path (Join-Path $server 'omp-server.exe'))) { throw 'Sunucu dosyalari eksik.' }
if (Port-Open $dbPort) { throw "Yerel DB portu $dbPort dolu. Baska bir sunucuya baglanilmayacak." }
if (Get-NetUDPEndpoint -LocalPort $gamePort -ErrorAction SilentlyContinue) { throw "Oyun portu $gamePort dolu." }
if (Port-Open $gamePort) { throw "0.3.DL model sunucusunun TCP portu $gamePort dolu." }
Install-MariaDB
if (Test-Path $secretFile) {
    $credentials = Get-Content $secretFile -Raw | ConvertFrom-Json
} else {
    if (Test-Path $database) { throw 'DB klasoru var ancak kimlik bilgileri eksik; veriler silinmedi.' }
    $credentials = [PSCustomObject]@{ root=(New-Secret); app=(New-Secret) }
    $credentials | ConvertTo-Json | Set-Content $secretFile -Encoding ASCII
}
if ($credentials.root -cnotmatch '^[0-9a-f]{48}$' -or $credentials.app -cnotmatch '^[0-9a-f]{48}$') { throw 'Yerel kimlik bilgileri gecersiz.' }
Write-RootConfig $credentials
if (!(Test-Path (Join-Path $database 'mysql'))) {
    if (Test-Path $database) { throw 'Kismen olusmus DB var. Veriler korunarak kurulum durduruldu.' }
    $installer = Find-MariaExe @('mariadb-install-db.exe','mysql_install_db.exe')
    & $installer "--datadir=$database" "--password=$($credentials.root)" "--port=$dbPort"
    if ($LASTEXITCODE -ne 0) { throw 'MariaDB sistem tablolari olusturulamadi.' }
}
try {
    $daemon = Find-MariaExe @('mariadbd.exe','mysqld.exe')
    $argsList = @('--no-defaults', "--basedir=`"$dist`"", "--datadir=`"$database`"", "--port=$dbPort", '--bind-address=127.0.0.1', "--log-error=`"$log`"", '--console')
    $dbProcess = Start-Process -FilePath $daemon -ArgumentList $argsList -WorkingDirectory $dist -PassThru -NoNewWindow
    Wait-Db $dbProcess
    $hasSchema = Invoke-Sql "SELECT COUNT(*) FROM information_schema.tables WHERE table_schema='savana' AND table_name='schema_migrations';"
    $installedSchema = 0
    if ([string]$hasSchema -eq '1') { $installedSchema = [int](Invoke-Sql "SELECT COALESCE(MAX(version),0) FROM savana.schema_migrations;") }
    if ($installedSchema -gt 55) { throw 'Veritabani daha yeni bir surumde; eski kodla acilmadi.' }
    $schema = ''
    if ($installedSchema -eq 23) {
        $schema = Get-Content (Join-Path $PSScriptRoot 'sql/024_dynamic_businesses.sql') -Raw
    } elseif ($installedSchema -lt 23) {
        $schema = (Get-Content (Join-Path $PSScriptRoot 'sql/001_core.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/002_characters.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/003_inventory.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/004_banking.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/005_ground_inventory.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/006_needs.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/007_market.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/008_state_markets_positions.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/009_vehicles.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/010_admin.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/011_houses.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/012_house_extras.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/013_moderation.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/014_house_key_items.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/015_phones.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/016_medical.sql') -Raw) + "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/017_calls.sql') -Raw)
        $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/018_binco.sql') -Raw)
        $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/019_binco_skin_zero.sql') -Raw)
        $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/020_animations.sql') -Raw)
        $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/021_phone_prop_settings.sql') -Raw)
        $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/022_licenses_weapons.sql') -Raw)
        $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/023_economy.sql') -Raw)
        $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/024_dynamic_businesses.sql') -Raw)
    }
    if ($installedSchema -lt 25) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/025_taxi.sql') -Raw) }
    if ($installedSchema -lt 26) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/026_factions.sql') -Raw) }
    if ($installedSchema -lt 27) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/027_law.sql') -Raw) }
    if ($installedSchema -lt 28) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/028_beta.sql') -Raw) }
    if ($installedSchema -lt 29) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/029_city.sql') -Raw) }
    if ($installedSchema -lt 30) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/030_map_atms.sql') -Raw) }
    if ($installedSchema -lt 31) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/031_service_keys.sql') -Raw) }
    if ($installedSchema -lt 32) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/032_dynamic_public_points.sql') -Raw) }
    if ($installedSchema -lt 33) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/033_property_addresses.sql') -Raw) }
    if ($installedSchema -lt 34) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/034_daily_billing.sql') -Raw) }
    if ($installedSchema -lt 35) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/035_government_garage.sql') -Raw) }
    if ($installedSchema -lt 36) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/036_transport_market.sql') -Raw) }
    if ($installedSchema -lt 37) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/037_classifieds_door.sql') -Raw) }
    if ($installedSchema -lt 38) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/038_news_tolls.sql') -Raw) }
    if ($installedSchema -lt 39) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/039_vehicle_safety_wounds.sql') -Raw) }
    if ($installedSchema -lt 40) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/040_phone_social.sql') -Raw) }
    if ($installedSchema -lt 41) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/041_property_social.sql') -Raw) }
    if ($installedSchema -lt 42) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/042_private_business_cleanup.sql') -Raw) }
    if ($installedSchema -lt 43) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/043_phone_shop_exits.sql') -Raw) }
    if ($installedSchema -lt 44) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/044_fixed_shop_exits.sql') -Raw) }
    if ($installedSchema -lt 45) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/045_government_opening_grant.sql') -Raw) }
    if ($installedSchema -lt 46) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/046_lockpick.sql') -Raw) }
    if ($installedSchema -lt 47) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/047_phone_hd_media.sql') -Raw) }
    if ($installedSchema -lt 48) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/048_social_badge_cleanup.sql') -Raw) }
    if ($installedSchema -lt 49) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/049_ems_ranks.sql') -Raw) }
    if ($installedSchema -lt 50) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/050_ems_service.sql') -Raw) }
    if ($installedSchema -lt 51) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/051_hospital_points.sql') -Raw) }
    if ($installedSchema -lt 52) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/052_hospital_service.sql') -Raw) }
    if ($installedSchema -lt 53) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/053_hospital_unified.sql') -Raw) }
    if ($installedSchema -lt 54) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/054_inventory_ems_supplies.sql') -Raw) }
    if ($installedSchema -lt 55) { $schema += "`n" + (Get-Content (Join-Path $PSScriptRoot 'sql/055_ems_patient_records.sql') -Raw) }
    $app = $credentials.app
    $init = @"
CREATE DATABASE IF NOT EXISTS savana CHARACTER SET utf8mb4;
USE savana;
$schema
CREATE USER IF NOT EXISTS 'savana_app'@'localhost' IDENTIFIED BY '$app';
CREATE USER IF NOT EXISTS 'savana_app'@'127.0.0.1' IDENTIFIED BY '$app';
GRANT SELECT, INSERT ON savana.businesses TO 'savana_app'@'localhost';
GRANT UPDATE (cash) ON savana.businesses TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.character_positions TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.character_vehicles TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, DELETE ON savana.vehicle_keys TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.vehicle_trunk TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.business_stock TO 'savana_app'@'localhost';
GRANT UPDATE (quantity) ON savana.business_stock TO 'savana_app'@'localhost';
GRANT SELECT ON savana.schema_migrations TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.map_atms TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.public_service_points TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.character_bills TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.vehicle_market_sites TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.vehicle_sale_listings TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.vehicle_sale_history TO 'savana_app'@'localhost';
GRANT SELECT, UPDATE ON savana.billing_config TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, DELETE ON savana.character_bats TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.property_addresses TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.vehicle_plates TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.map_markers TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.news_points TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.news_requests TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.toll_points TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.phone_profiles TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, DELETE ON savana.phone_social_follows TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.business_admissions TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.phone_tweets TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, DELETE ON savana.phone_tweet_likes TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.phone_tweet_comments TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.character_medical TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.phone_contacts TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.phone_messages TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.phone_transfers TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.phone_calls TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.character_clothing TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.character_animation_settings TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, DELETE ON savana.character_animation_favorites TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.phone_prop_settings TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.character_weapons TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.character_economy TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.private_businesses TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.business_locations TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.economy_ledger TO 'savana_app'@'localhost';
GRANT SELECT ON savana.wallet_transactions TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.taxi_trips TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.factions TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.faction_members TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.faction_audit TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.character_law TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.law_records TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.weapon_history TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.armory_storage TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.rp_workshop TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.rp_workshop_ledger TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.medical_assistance TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.ems_salary TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.hospital_points TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.hospital_doors TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.ems_staff TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.ems_sessions TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.ems_treatments TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.ems_patient_records TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.ems_events TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.law_fines TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.support_tickets TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.city_factions TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.city_faction_ledger TO 'savana_app'@'localhost';
GRANT SELECT, UPDATE ON savana.city_budget TO 'savana_app'@'localhost';
GRANT SELECT ON savana.government_ledger TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.garage_door_overrides TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.city_service_history TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.city_traffic TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.city_citations TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.city_impounds TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, DELETE ON savana.city_ads TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.city_whitelist_applications TO 'savana_app'@'localhost';
GRANT SELECT ON savana.accounts TO 'savana_app'@'localhost';
GRANT SELECT ON savana.account_admins TO 'savana_app'@'localhost';
GRANT INSERT ON savana.admin_actions TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.houses TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, DELETE ON savana.house_keys TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.house_key_items TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.vehicle_key_items TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.repair_markers TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.phone_pose_settings TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.house_storage TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.house_garages TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, DELETE ON savana.house_furniture TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON savana.account_moderation TO 'savana_app'@'localhost';
GRANT INSERT (account_name,password_hash) ON savana.accounts TO 'savana_app'@'localhost';
GRANT SELECT ON savana.characters TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.character_inventory TO 'savana_app'@'localhost';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.ground_inventory TO 'savana_app'@'localhost';
GRANT UPDATE (quantity) ON savana.character_inventory TO 'savana_app'@'localhost';
GRANT SELECT, INSERT (character_id) ON savana.character_needs TO 'savana_app'@'localhost';
GRANT UPDATE (hunger_seconds,thirst_seconds) ON savana.character_needs TO 'savana_app'@'localhost';
GRANT SELECT, INSERT (character_id) ON savana.character_wallets TO 'savana_app'@'localhost';
GRANT UPDATE (cash,bank) ON savana.character_wallets TO 'savana_app'@'localhost';
GRANT INSERT (account_id,slot,character_name,birth_date,gender,nationality,birthplace,height_cm,weight_kg,hair,eyes,background,skin) ON savana.characters TO 'savana_app'@'localhost';
GRANT SELECT, INSERT ON savana.businesses TO 'savana_app'@'127.0.0.1';
GRANT UPDATE (cash) ON savana.businesses TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.character_positions TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.character_vehicles TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, DELETE ON savana.vehicle_keys TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.vehicle_trunk TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.business_stock TO 'savana_app'@'127.0.0.1';
GRANT UPDATE (quantity) ON savana.business_stock TO 'savana_app'@'127.0.0.1';
GRANT SELECT ON savana.schema_migrations TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.map_atms TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.public_service_points TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.character_bills TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.vehicle_market_sites TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.vehicle_sale_listings TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.vehicle_sale_history TO 'savana_app'@'127.0.0.1';
GRANT SELECT, UPDATE ON savana.billing_config TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, DELETE ON savana.character_bats TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.property_addresses TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.vehicle_plates TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.map_markers TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.news_points TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.news_requests TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.toll_points TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.phone_profiles TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, DELETE ON savana.phone_social_follows TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.business_admissions TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.phone_tweets TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, DELETE ON savana.phone_tweet_likes TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.phone_tweet_comments TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.character_medical TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.phone_contacts TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.phone_messages TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.phone_transfers TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.phone_calls TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.character_clothing TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.character_animation_settings TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, DELETE ON savana.character_animation_favorites TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.phone_prop_settings TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.character_weapons TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.character_economy TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.private_businesses TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.business_locations TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.economy_ledger TO 'savana_app'@'127.0.0.1';
GRANT SELECT ON savana.wallet_transactions TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.taxi_trips TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.factions TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.faction_members TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.faction_audit TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.character_law TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.law_records TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.weapon_history TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.armory_storage TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.rp_workshop TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.rp_workshop_ledger TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.medical_assistance TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.ems_salary TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.hospital_points TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.hospital_doors TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.ems_staff TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.ems_sessions TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.ems_treatments TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.ems_patient_records TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.ems_events TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.law_fines TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.support_tickets TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.city_factions TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.city_faction_ledger TO 'savana_app'@'127.0.0.1';
GRANT SELECT, UPDATE ON savana.city_budget TO 'savana_app'@'127.0.0.1';
GRANT SELECT ON savana.government_ledger TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.garage_door_overrides TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.city_service_history TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.city_traffic TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.city_citations TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.city_impounds TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, DELETE ON savana.city_ads TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.city_whitelist_applications TO 'savana_app'@'127.0.0.1';
GRANT SELECT ON savana.accounts TO 'savana_app'@'127.0.0.1';
GRANT SELECT ON savana.account_admins TO 'savana_app'@'127.0.0.1';
GRANT INSERT ON savana.admin_actions TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.houses TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, DELETE ON savana.house_keys TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.house_key_items TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.vehicle_key_items TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.repair_markers TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.phone_pose_settings TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.house_storage TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.house_garages TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, DELETE ON savana.house_furniture TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE ON savana.account_moderation TO 'savana_app'@'127.0.0.1';
GRANT INSERT (account_name,password_hash) ON savana.accounts TO 'savana_app'@'127.0.0.1';
GRANT SELECT ON savana.characters TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT ON savana.character_inventory TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT, UPDATE, DELETE ON savana.ground_inventory TO 'savana_app'@'127.0.0.1';
GRANT UPDATE (quantity) ON savana.character_inventory TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT (character_id) ON savana.character_needs TO 'savana_app'@'127.0.0.1';
GRANT UPDATE (hunger_seconds,thirst_seconds) ON savana.character_needs TO 'savana_app'@'127.0.0.1';
GRANT SELECT, INSERT (character_id) ON savana.character_wallets TO 'savana_app'@'127.0.0.1';
GRANT UPDATE (cash,bank) ON savana.character_wallets TO 'savana_app'@'127.0.0.1';
GRANT INSERT (account_id,slot,character_name,birth_date,gender,nationality,birthplace,height_cm,weight_kg,hair,eyes,background,skin) ON savana.characters TO 'savana_app'@'127.0.0.1';
"@
    Invoke-Sql $init | Out-Null
    @('hostname = 127.0.0.1','username = savana_app',"password = $app",'database = savana',"server_port = $dbPort") | Set-Content (Join-Path $server 'mysql.ini') -Encoding ASCII
    # The original Savana handset ships with the pack. Fall back if either file is missing.
    $phoneModelPath = Join-Path $server 'models'
    $phoneFlag = Join-Path $server 'scriptfiles/phone_prop.enabled'
    if ((Test-Path (Join-Path $phoneModelPath 'phone_prop.ok')) -and (Test-Path (Join-Path $phoneModelPath 'mobilephone4.dff')) -and (Test-Path (Join-Path $phoneModelPath 'mobilephone4_call.dff')) -and (Test-Path (Join-Path $phoneModelPath 'mobilephone4.txd'))) {
        'enabled' | Set-Content $phoneFlag -Encoding ASCII
    } else {
        Remove-Item $phoneFlag -Force -ErrorAction SilentlyContinue
    }
    $cfg = Get-Content (Join-Path $PSScriptRoot 'config.example.json') -Raw | ConvertFrom-Json
    # Follow an explicitly configured Radmin host for model downloads.
    # Keep localhost as the default. Never auto-bind the artwork service to all interfaces.
    if ($cfg.artwork.web_server_bind -eq '127.0.0.1' -and $cfg.network.bind -match '^26[.]\d{1,3}[.]\d{1,3}[.]\d{1,3}$') {
        $cfg.artwork.web_server_bind = $cfg.network.bind
    }
    $cfg.rcon.password = New-Secret
    $cfg | ConvertTo-Json -Depth 10 | Set-Content (Join-Path $server 'config.json') -Encoding ASCII
    if ($Mode -eq 'Smoke') {
        $invSmoke = @'
USE savana;
START TRANSACTION;
INSERT INTO accounts(account_name,password_hash,whitelist_status) VALUES ('SavanaInvSmoke',REPEAT('x',60),1);
SET @a=LAST_INSERT_ID();
INSERT INTO characters(account_id,slot,character_name,birth_date,gender,nationality,birthplace,height_cm,weight_kg,hair,eyes,background,skin) VALUES (@a,1,'Savana_Probe','2000-01-01',0,'US','LS',180,70,'','','',21);
SET @c=LAST_INSERT_ID();
INSERT IGNORE INTO character_inventory VALUES (@c,1,2),(@c,2,2),(@c,3,2),(@c,4,1),(@c,5,1),(@c,6,0),(@c,7,0),(@c,8,0),(@c,9,0),(@c,10,0),(@c,11,0),(@c,12,0);
UPDATE character_inventory SET quantity=quantity-1 WHERE character_id=@c AND item_id=1 AND quantity=2 AND quantity>0;
UPDATE character_inventory SET quantity=quantity-1 WHERE character_id=@c AND item_id=1 AND quantity=1 AND quantity>0;
UPDATE character_inventory SET quantity=quantity-1 WHERE character_id=@c AND item_id=1 AND quantity=0 AND quantity>0;
INSERT IGNORE INTO character_inventory VALUES (@c,1,2),(@c,2,2),(@c,3,2),(@c,4,1),(@c,5,1),(@c,6,0),(@c,7,0),(@c,8,0),(@c,9,0),(@c,10,0),(@c,11,0),(@c,12,0);
SELECT IF((SELECT quantity FROM character_inventory WHERE character_id=@c AND item_id=1)=0 AND (SELECT COUNT(*) FROM character_inventory WHERE character_id=@c)=12,'INV_SMOKE_OK','INV_SMOKE_FAIL');
SAVEPOINT weapon_test;
UPDATE character_inventory SET quantity=1 WHERE character_id=@c AND item_id IN (6,7,8);
UPDATE character_inventory SET quantity=10 WHERE character_id=@c AND item_id=9;
INSERT INTO character_weapons(character_id,model) VALUES(@c,22);
UPDATE character_inventory SET quantity=quantity-1 WHERE character_id=@c AND item_id=9 AND quantity=10;
UPDATE character_inventory SET quantity=quantity-1 WHERE character_id=@c AND item_id=9 AND quantity=10;
SELECT IF((SELECT COUNT(*) FROM character_inventory WHERE character_id=@c AND item_id IN(6,7,8) AND quantity=1)=3
 AND (SELECT quantity FROM character_inventory WHERE character_id=@c AND item_id=9)=9
 AND (SELECT COUNT(*) FROM character_weapons WHERE character_id=@c AND model=22)=1,'SERVICE_SQL_OK','SERVICE_SQL_FAIL');
ROLLBACK TO SAVEPOINT weapon_test;
SELECT IF((SELECT COUNT(*) FROM character_weapons WHERE character_id=@c)=0 AND (SELECT SUM(quantity) FROM character_inventory WHERE character_id=@c AND item_id>=6)=0,'SERVICE_ROLLBACK_OK','SERVICE_ROLLBACK_FAIL');
INSERT IGNORE INTO character_needs(character_id) VALUES (@c);
UPDATE character_needs SET hunger_seconds=12000,thirst_seconds=6500 WHERE character_id=@c;
INSERT IGNORE INTO character_needs(character_id) VALUES (@c);
SELECT IF((SELECT hunger_seconds FROM character_needs WHERE character_id=@c)=12000 AND (SELECT thirst_seconds FROM character_needs WHERE character_id=@c)=6500,'NEEDS_PERSIST_OK','NEEDS_PERSIST_FAIL');
SAVEPOINT needs_use;
UPDATE character_inventory SET quantity=1 WHERE character_id=@c AND item_id=1;
UPDATE character_inventory SET quantity=quantity-1 WHERE character_id=@c AND item_id=1 AND quantity=1;
UPDATE character_needs SET thirst_seconds=LEAST(12000,thirst_seconds+3600) WHERE character_id=@c;
SELECT IF((SELECT quantity FROM character_inventory WHERE character_id=@c AND item_id=1)=0 AND (SELECT thirst_seconds FROM character_needs WHERE character_id=@c)=10100,'NEEDS_USE_OK','NEEDS_USE_FAIL');
ROLLBACK TO SAVEPOINT needs_use;
SELECT IF((SELECT thirst_seconds FROM character_needs WHERE character_id=@c)=6500,'NEEDS_ROLLBACK_OK','NEEDS_ROLLBACK_FAIL');
INSERT IGNORE INTO character_wallets(character_id) VALUES (@c);
UPDATE character_wallets SET cash=150,bank=1100 WHERE character_id=@c AND cash=250 AND bank=1000;
UPDATE character_wallets SET cash=200,bank=1050 WHERE character_id=@c AND cash=150 AND bank=1100;
UPDATE character_wallets SET cash=200,bank=1050 WHERE character_id=@c AND cash=150 AND bank=1100;
INSERT IGNORE INTO character_wallets(character_id) VALUES (@c);
SELECT IF((SELECT cash+bank FROM character_wallets WHERE character_id=@c)=1250 AND (SELECT cash FROM character_wallets WHERE character_id=@c)=200 AND (SELECT COUNT(*) FROM wallet_transactions WHERE character_id=@c)=2,'BANK_SMOKE_OK','BANK_SMOKE_FAIL');
SAVEPOINT economy_test;
INSERT IGNORE INTO character_economy(character_id) VALUES(@c);
UPDATE character_economy SET active_seconds=3595 WHERE character_id=@c;
UPDATE character_economy SET active_seconds=0,paydays=paydays+1 WHERE character_id=@c AND active_seconds=3595;
UPDATE character_wallets SET bank=bank+270 WHERE character_id=@c;
INSERT INTO economy_ledger(character_id,kind,reference_id,gross,tax) VALUES(@c,2,0,300,30);
UPDATE character_economy SET jobs_done=jobs_done+1 WHERE character_id=@c;
UPDATE character_wallets SET bank=bank+306 WHERE character_id=@c;
INSERT INTO economy_ledger(character_id,kind,reference_id,gross,tax) VALUES(@c,1,1,340,34);
UPDATE private_businesses SET owner_character_id=@c,entry_fee=100,locked=0 WHERE id=1 AND owner_character_id IS NULL;
UPDATE private_businesses SET cash=cash+100 WHERE id=1 AND owner_character_id=@c;
SELECT IF((SELECT active_seconds FROM character_economy WHERE character_id=@c)=0 AND (SELECT paydays FROM character_economy WHERE character_id=@c)=1 AND (SELECT jobs_done FROM character_economy WHERE character_id=@c)=1 AND (SELECT bank FROM character_wallets WHERE character_id=@c)=1626 AND (SELECT SUM(tax) FROM economy_ledger WHERE character_id=@c)=64 AND (SELECT cash FROM private_businesses WHERE id=1)=100,'ECONOMY_SQL_OK','ECONOMY_SQL_FAIL');
INSERT INTO private_businesses(id,sale_price) VALUES(500000,25000);
INSERT INTO business_locations(id,name,preset,x,y,z,angle) VALUES(500000,'Smoke Market',1,123.5,456.5,12.5,90);
UPDATE business_locations SET name='Smoke Market Edited',preset=2,x=125.5 WHERE id=500000 AND enabled=1;
SELECT IF((SELECT COUNT(*) FROM business_locations WHERE id BETWEEN 1 AND 3 AND enabled=1)=3 AND (SELECT COUNT(*) FROM business_locations l JOIN private_businesses p ON p.id=l.id WHERE l.id=500000 AND l.name='Smoke Market Edited' AND l.preset=2 AND p.sale_price=25000)=1 AND (SELECT cash FROM private_businesses WHERE id=1)=100,'DYNAMIC_BIZ_OK','DYNAMIC_BIZ_FAIL');
UPDATE business_locations SET enabled=0 WHERE id=500000 AND enabled=1;
SELECT IF((SELECT COUNT(*) FROM business_locations WHERE id=500000 AND enabled=1)=0 AND (SELECT COUNT(*) FROM private_businesses WHERE id=500000)=1,'DYNAMIC_BIZ_ARCHIVE_OK','DYNAMIC_BIZ_ARCHIVE_FAIL');
ROLLBACK TO SAVEPOINT economy_test;
SELECT IF((SELECT COUNT(*) FROM character_economy WHERE character_id=@c)=0 AND (SELECT COUNT(*) FROM economy_ledger WHERE character_id=@c)=0 AND (SELECT bank FROM character_wallets WHERE character_id=@c)=1050 AND (SELECT owner_character_id IS NULL FROM private_businesses WHERE id=1)=1 AND (SELECT cash FROM private_businesses WHERE id=1)=0,'ECONOMY_ROLLBACK_OK','ECONOMY_ROLLBACK_FAIL');

INSERT INTO ground_inventory(item_id,quantity,world_id,interior_id,x,y,z) VALUES (1,2,0,0,1480,-1770,19);
SET @g=LAST_INSERT_ID();
UPDATE character_inventory SET quantity=quantity+1 WHERE character_id=@c AND item_id=1;
UPDATE ground_inventory SET quantity=quantity-1 WHERE id=@g AND quantity=2;
SELECT IF((SELECT quantity FROM ground_inventory WHERE id=@g)=1 AND (SELECT quantity FROM character_inventory WHERE character_id=@c AND item_id=1)=1,'GROUND_SMOKE_OK','GROUND_SMOKE_FAIL');
SAVEPOINT ground_full;
UPDATE character_inventory SET quantity=quantity+1 WHERE character_id=@c AND item_id=1 AND quantity=1;
DELETE FROM ground_inventory WHERE id=@g AND quantity=1;
SELECT IF((SELECT COUNT(*) FROM ground_inventory WHERE id=@g)=0 AND (SELECT quantity FROM character_inventory WHERE character_id=@c AND item_id=1)=2,'GROUND_FULL_OK','GROUND_FULL_FAIL');
ROLLBACK TO SAVEPOINT ground_full;
INSERT INTO ground_inventory(item_id,quantity,world_id,interior_id,x,y,z) VALUES (2,1,7,5,1480,-1770,19);
SELECT IF((SELECT COUNT(*) FROM ground_inventory WHERE world_id=0 AND interior_id=0 AND item_id IN (1,2,3) AND quantity>0 AND POW(x-1480,2)+POW(y+1770,2)+POW(z-19,2)<=9)=1,'GROUND_WORLD_OK','GROUND_WORLD_FAIL');
INSERT IGNORE INTO ground_inventory(item_id,quantity,world_id,interior_id,x,y,z) VALUES (4,1,99,99,1480,-1770,19);
SELECT IF((SELECT COUNT(*) FROM ground_inventory WHERE world_id=99 AND interior_id=99)=0,'GROUND_PROTECTED_OK','GROUND_PROTECTED_FAIL');
SAVEPOINT ground_cluster;
INSERT INTO ground_inventory(item_id,quantity,world_id,interior_id,x,y,z) VALUES (1,1,4242,0,1480,-1770,19),(1,1,4242,0,1480,-1770,19),(1,1,4242,0,1480,-1770,19),(1,1,4242,0,1480,-1770,19),(1,1,4242,0,1480,-1770,19),(1,1,4242,0,1480,-1770,19),(1,1,4242,0,1480,-1770,19),(1,1,4242,0,1480,-1770,19),(1,1,4242,0,1480,-1770,19),(1,1,4242,0,1480,-1770,19),(1,1,4242,0,1480,-1770,19),(1,1,4242,0,1480,-1770,19);
SELECT IF((SELECT COUNT(*) FROM (SELECT id FROM ground_inventory WHERE world_id=4242 AND interior_id=0 AND quantity>0 AND x BETWEEN 1477 AND 1483 AND y BETWEEN -1773 AND -1767 AND POW(x-1480,2)+POW(y+1770,2)+POW(z-19,2)<=9 LIMIT 12) AS cluster_rows)=12,'GROUND_CLUSTER_OK','GROUND_CLUSTER_FAIL');
ROLLBACK TO SAVEPOINT ground_cluster;
INSERT INTO characters(account_id,slot,character_name,birth_date,gender,nationality,birthplace,height_cm,weight_kg,hair,eyes,background,skin) VALUES (@a,2,'Savana_Recipient','2000-01-01',0,'US','LS',180,70,'','','',21);
SET @r=LAST_INSERT_ID();
INSERT IGNORE INTO character_inventory VALUES (@r,1,2),(@r,2,2),(@r,3,2),(@r,4,1),(@r,5,1),(@r,6,0),(@r,7,0),(@r,8,0),(@r,9,0),(@r,10,0),(@r,11,0),(@r,12,0);
UPDATE character_inventory SET quantity=quantity-1 WHERE character_id=@c AND item_id=1 AND quantity=1;
UPDATE character_inventory SET quantity=quantity+1 WHERE character_id=@r AND item_id=1 AND quantity=2;
SELECT IF((SELECT quantity FROM character_inventory WHERE character_id=@c AND item_id=1)=0 AND (SELECT quantity FROM character_inventory WHERE character_id=@r AND item_id=1)=3,'GIVE_SMOKE_OK','GIVE_SMOKE_FAIL');
SAVEPOINT binco_start;
UPDATE character_wallets SET cash=cash-65 WHERE character_id=@c AND cash>=65;
INSERT INTO character_clothing(character_id,category,model,equipped) VALUES(@c,1,18939,1);
UPDATE character_wallets SET bank=bank-250 WHERE character_id=@c AND bank>=250;
INSERT INTO character_clothing(character_id,category,model,equipped) VALUES(@c,0,20,1);
SELECT IF((SELECT cash=135 AND bank=800 FROM character_wallets WHERE character_id=@c)
    AND (SELECT COUNT(*) FROM wallet_transactions WHERE character_id=@c)=4
    AND (SELECT COUNT(*) FROM character_clothing WHERE character_id=@c AND equipped=1)=2
    AND (SELECT COUNT(*) FROM character_clothing WHERE character_id=@r)=0,'BINCO_BUY_OK','BINCO_BUY_FAIL');
SAVEPOINT binco_duplicate;
UPDATE character_wallets SET bank=bank-250 WHERE character_id=@c AND bank>=250;
INSERT IGNORE INTO character_clothing(character_id,category,model) VALUES(@c,0,20);
SET @duplicate_rows=ROW_COUNT();
ROLLBACK TO SAVEPOINT binco_duplicate;
SELECT IF(@duplicate_rows=0 AND (SELECT cash=135 AND bank=800 FROM character_wallets WHERE character_id=@c)
    AND (SELECT COUNT(*) FROM wallet_transactions WHERE character_id=@c)=4,'BINCO_DUP_OK','BINCO_DUP_FAIL');
INSERT IGNORE INTO character_clothing(character_id,category,model,equipped) VALUES(@c,0,22,1);
SET @conflict_rows=ROW_COUNT();
UPDATE character_clothing SET equipped=NULL WHERE character_id=@c AND category=0 AND equipped=1;
INSERT INTO character_clothing(character_id,category,model,equipped) VALUES(@c,0,22,1),(@r,0,20,1);
UPDATE character_clothing SET off_x=0.125,rot_y=45,scale_x=1.25,scale_y=1,scale_z=1 WHERE character_id=@c AND category=1 AND model=18939 AND equipped=1;
UPDATE character_clothing SET equipped=NULL WHERE character_id=@c AND category=0 AND equipped=1;
SELECT IF(@conflict_rows=0 AND (SELECT skin FROM characters WHERE id=@c)=21
    AND (SELECT COUNT(*) FROM character_clothing WHERE character_id=@c AND category=0 AND equipped IS NULL)=2
    AND (SELECT model FROM character_clothing WHERE character_id=@r AND category=0 AND equipped=1)=20
    AND (SELECT off_x=0.125 AND rot_y=45 AND scale_x=1.25 FROM character_clothing WHERE character_id=@c AND category=1 AND equipped=1),'BINCO_WEAR_OK','BINCO_WEAR_FAIL');
INSERT INTO character_clothing(character_id,category,model,equipped) VALUES(@c,0,0,1);
SELECT IF(COALESCE((SELECT model FROM character_clothing WHERE character_id=@c AND category=0 AND equipped=1),-1)=0
    AND (SELECT skin FROM characters WHERE id=@c)=21,'BINCO_ZERO_OK','BINCO_ZERO_FAIL');
ROLLBACK TO SAVEPOINT binco_start;
SELECT IF((SELECT cash=200 AND bank=1050 FROM character_wallets WHERE character_id=@c)
    AND (SELECT COUNT(*) FROM character_clothing WHERE character_id IN (@c,@r))=0
    AND (SELECT COUNT(*) FROM wallet_transactions WHERE character_id=@c)=2,'BINCO_ROLLBACK_OK','BINCO_ROLLBACK_FAIL');
SAVEPOINT anim_start;
INSERT INTO character_animation_settings(character_id,walk_style) VALUES(@c,2),(@r,5);
INSERT INTO character_animation_favorites(character_id,animation_id) VALUES(@c,1),(@r,1);
INSERT IGNORE INTO character_animation_favorites(character_id,animation_id) VALUES(@c,1);
DELETE FROM character_animation_favorites WHERE character_id=@c AND animation_id=1;
SELECT IF((SELECT walk_style FROM character_animation_settings WHERE character_id=@c)=2
    AND (SELECT walk_style FROM character_animation_settings WHERE character_id=@r)=5
    AND (SELECT COUNT(*) FROM character_animation_favorites WHERE character_id=@c)=0
    AND (SELECT COUNT(*) FROM character_animation_favorites WHERE character_id=@r)=1,'ANIM_SQL_OK','ANIM_SQL_FAIL');
ROLLBACK TO SAVEPOINT anim_start;
SAVEPOINT phonefit_start;
UPDATE phone_prop_settings SET rot_z=123.5,scale_x=1.125 WHERE pose=0;
-- Re-running the seed must not replace the saved global reading transform.
INSERT IGNORE INTO phone_prop_settings(pose,off_x,off_y,off_z,rot_x,rot_y,rot_z,scale_x,scale_y,scale_z)
VALUES (0,0.075,0.025,0,0,90,90,1,1,1),(1,0.075,0.025,0,0,90,270,1,1,1);
INSERT INTO admin_actions(actor_account_id,target_character_id,action,amount,item_id,detail)
VALUES(@a,@c,'phone_prop_save',0,0,'smoke');
SELECT IF((SELECT COUNT(*) FROM phone_prop_settings)=2
    AND (SELECT rot_z=123.5 AND scale_x=1.125 FROM phone_prop_settings WHERE pose=0)
    AND (SELECT rot_z=270 AND scale_x=1 FROM phone_prop_settings WHERE pose=1)
    AND (SELECT COUNT(*) FROM admin_actions WHERE actor_account_id=@a AND action='phone_prop_save')=1,'PHONEFIT_SQL_OK','PHONEFIT_SQL_FAIL');
ROLLBACK TO SAVEPOINT phonefit_start;
SELECT IF((SELECT rot_z=90 AND scale_x=1 FROM phone_prop_settings WHERE pose=0) AND (SELECT COUNT(*) FROM admin_actions WHERE actor_account_id=@a AND action='phone_prop_save')=0,'PHONEFIT_ROLLBACK_OK','PHONEFIT_ROLLBACK_FAIL');
SET @stock=(SELECT quantity FROM business_stock WHERE business_id=1 AND item_id=1);
SET @till=(SELECT cash FROM businesses WHERE id=1);
UPDATE business_stock SET quantity=quantity-2 WHERE business_id=1 AND item_id=1 AND quantity>=2;
UPDATE businesses SET cash=cash+4 WHERE id=1;
UPDATE character_wallets SET cash=cash-4 WHERE character_id=@c;
UPDATE character_inventory SET quantity=quantity+2 WHERE character_id=@c AND item_id=1;
SELECT IF((SELECT quantity FROM business_stock WHERE business_id=1 AND item_id=1)=@stock-2 AND (SELECT cash FROM businesses WHERE id=1)=@till+4 AND (SELECT cash FROM character_wallets WHERE character_id=@c)=196 AND (SELECT quantity FROM character_inventory WHERE character_id=@c AND item_id=1)=2,'MARKET_SMOKE_OK','MARKET_SMOKE_FAIL');
INSERT INTO character_positions(character_id,x,y,z,angle,world_id,interior_id) VALUES(@c,1352.31,-1758.30,13.51,90,0,0);
SELECT IF((SELECT COUNT(*) FROM businesses WHERE id BETWEEN 1 AND 14 AND owner_character_id IS NULL)=14 AND (SELECT COUNT(*) FROM business_stock WHERE business_id BETWEEN 1 AND 14)=42,'STATE_MARKET_OK','STATE_MARKET_FAIL');
SELECT IF((SELECT COUNT(*) FROM character_positions WHERE character_id=@c AND angle=90 AND world_id=0 AND interior_id=0)=1,'POSITION_SMOKE_OK','POSITION_SMOKE_FAIL');
SELECT IF((SELECT COUNT(*) FROM business_locations b LEFT JOIN property_addresses a ON a.kind=2 AND a.entity_id=b.id WHERE a.code IS NULL)=0,'PROPERTY_MIGRATION_OK','PROPERTY_MIGRATION_FAIL');
SAVEPOINT property_address_start;
SET @addr=(SELECT MIN(s.seq) FROM seq_1_to_9999 s LEFT JOIN property_addresses a ON a.code=s.seq WHERE a.code IS NULL);
INSERT INTO property_addresses(code,kind,entity_id) VALUES(@addr,3,15);
INSERT IGNORE INTO property_addresses(code,kind,entity_id) VALUES(@addr,4,5);
SELECT IF((SELECT COUNT(*) FROM property_addresses WHERE code=@addr AND kind=3 AND entity_id=15)=1 AND (SELECT COUNT(*) FROM property_addresses WHERE kind=4 AND entity_id=5)=0,'PROPERTY_UNIQUE_OK','PROPERTY_UNIQUE_FAIL');
ROLLBACK TO SAVEPOINT property_address_start;
SELECT IF((SELECT COUNT(*) FROM property_addresses WHERE code=@addr)=0,'PROPERTY_ROLLBACK_OK','PROPERTY_ROLLBACK_FAIL');
SAVEPOINT public_point_start;
INSERT INTO public_service_points(kind,slot,enabled,x,y,z) VALUES(0,14,1,1500,-1700,15),(1,4,1,1505,-1700,15),(2,0,1,1510,-1700,15),(5,0,1,1515,-1700,15);
INSERT INTO businesses(id,name) VALUES(15,'Devlet Marketi #15');
INSERT INTO business_stock(business_id,item_id,price,quantity) VALUES(15,1,2,100),(15,2,8,100),(15,3,5,100);
UPDATE public_service_points SET x=1520 WHERE kind=2 AND slot=0;
UPDATE public_service_points SET enabled=0 WHERE kind=5 AND slot=0;
INSERT INTO map_atms(x,y,z,angle) VALUES(1530,-1700,15,0);
SET @editatm=LAST_INSERT_ID();
UPDATE map_atms SET x=1531,angle=90 WHERE id=@editatm;
UPDATE phone_pose_settings SET read_ms=500,read_speed=2.0 WHERE id=1;
SELECT IF((SELECT COUNT(*) FROM public_service_points WHERE enabled=1 AND ((kind=0 AND slot=14) OR (kind=1 AND slot=4) OR (kind=2 AND slot=0 AND x=1520)))=3 AND (SELECT enabled FROM public_service_points WHERE kind=5 AND slot=0)=0 AND (SELECT COUNT(*) FROM business_stock WHERE business_id=15)=3 AND (SELECT angle FROM map_atms WHERE id=@editatm)=90 AND (SELECT read_speed FROM phone_pose_settings WHERE id=1)=2.0,'PUBLIC_DYNAMIC_OK','PUBLIC_DYNAMIC_FAIL');
ROLLBACK TO SAVEPOINT public_point_start;
SELECT IF((SELECT COUNT(*) FROM public_service_points WHERE (kind=0 AND slot=14) OR (kind=1 AND slot=4) OR (kind=2 AND slot=0) OR (kind=5 AND slot=0))=0 AND (SELECT COUNT(*) FROM businesses WHERE id=15)=0 AND (SELECT COUNT(*) FROM map_atms WHERE id=@editatm)=0,'PUBLIC_ROLLBACK_OK','PUBLIC_ROLLBACK_FAIL');

UPDATE character_wallets SET bank=bank-900 WHERE character_id=@c AND bank>=900;
INSERT INTO character_vehicles(owner_character_id,model,color1,color2,x,y,z,angle) VALUES(@c,401,0,0,548,-1282,17.2,0);
SET @v=LAST_INSERT_ID();
INSERT INTO vehicle_trunk(vehicle_id,item_id,quantity) VALUES(@v,1,0),(@v,2,0),(@v,3,0);
INSERT INTO vehicle_keys(vehicle_id,character_id) VALUES(@v,@r);
UPDATE character_inventory SET quantity=quantity-1 WHERE character_id=@c AND item_id=1 AND quantity>=1;
UPDATE vehicle_trunk SET quantity=quantity+1 WHERE vehicle_id=@v AND item_id=1;
UPDATE character_vehicles SET fuel=76,mileage=12.5,health=850,locked=0 WHERE id=@v;
SELECT IF((SELECT bank FROM character_wallets WHERE character_id=@c)=150 AND (SELECT COUNT(*) FROM character_vehicles WHERE id=@v AND owner_character_id=@c AND fuel=76 AND mileage=12.5 AND health=850 AND locked=0)=1 AND (SELECT quantity FROM vehicle_trunk WHERE vehicle_id=@v AND item_id=1)=1 AND (SELECT quantity FROM character_inventory WHERE character_id=@c AND item_id=1)=1 AND (SELECT COUNT(*) FROM vehicle_keys WHERE vehicle_id=@v AND character_id=@r)=1,'VEHICLE_SMOKE_OK','VEHICLE_SMOKE_FAIL');
SAVEPOINT safety_health;
UPDATE character_vehicles SET health=300,roleplay_health=149 WHERE id=@v;
SELECT IF((SELECT COUNT(*) FROM character_vehicles WHERE id=@v AND health=300 AND roleplay_health=149)=1,'VEHICLE_SAFETY_OK','VEHICLE_SAFETY_FAIL');
ROLLBACK TO SAVEPOINT safety_health;
SELECT IF((SELECT COUNT(*) FROM account_admins WHERE account_id=@a)=0,'ADMIN_DEFAULT_OK','ADMIN_DEFAULT_FAIL');
INSERT INTO account_admins(account_id,admin_level) VALUES(@a,2);
UPDATE character_wallets SET cash=cash+100 WHERE character_id=@c;
INSERT INTO admin_actions(actor_account_id,target_character_id,action,amount) VALUES(@a,@c,'paraver',100);
UPDATE character_inventory SET quantity=quantity+2 WHERE character_id=@c AND item_id=1;
INSERT INTO admin_actions(actor_account_id,target_character_id,action,amount,item_id) VALUES(@a,@c,'itemver',2,1);
SELECT IF((SELECT admin_level FROM account_admins WHERE account_id=@a)=2 AND (SELECT cash FROM character_wallets WHERE character_id=@c)=296 AND (SELECT quantity FROM character_inventory WHERE character_id=@c AND item_id=1)=3 AND (SELECT COUNT(*) FROM admin_actions WHERE actor_account_id=@a)=2,'ADMIN_SMOKE_OK','ADMIN_SMOKE_FAIL');
DELETE FROM account_admins WHERE account_id=@a;
SELECT IF((SELECT COUNT(*) FROM account_admins WHERE account_id=@a)=0,'ADMIN_REVOKE_OK','ADMIN_REVOKE_FAIL');
INSERT INTO houses(x,y,z,angle,preset,price) VALUES(1500,-1700,13,0,1,100);
SET @h=LAST_INSERT_ID();
UPDATE houses SET owner_id=@c WHERE id=@h AND owner_id IS NULL;
UPDATE character_wallets SET bank=bank-100 WHERE character_id=@c AND bank>=100;
INSERT INTO house_keys(house_id,character_id) VALUES(@h,@r);
INSERT INTO house_key_items(house_id,character_id) VALUES(@h,@c);
SET @key=LAST_INSERT_ID();
UPDATE house_key_items SET character_id=@r WHERE id=@key AND character_id=@c;
INSERT INTO house_storage(house_id,item_id,quantity) VALUES(@h,1,1);
UPDATE character_inventory SET quantity=quantity-1 WHERE character_id=@c AND item_id=1 AND quantity>=1;
INSERT INTO house_garages(house_id,x,y,z,angle) VALUES(@h,1502,-1700,13,0);
INSERT INTO house_furniture(house_id,model,x,y,z,angle) VALUES(@h,0,224,1289,1081,0);
SELECT IF((SELECT owner_id FROM houses WHERE id=@h)=@c AND (SELECT bank FROM character_wallets WHERE character_id=@c)=50 AND (SELECT COUNT(*) FROM house_keys WHERE house_id=@h AND character_id=@r)=1 AND (SELECT COUNT(*) FROM house_key_items WHERE id=@key AND house_id=@h AND character_id=@r)=1 AND (SELECT quantity FROM house_storage WHERE house_id=@h AND item_id=1)=1 AND (SELECT quantity FROM character_inventory WHERE character_id=@c AND item_id=1)=2 AND (SELECT COUNT(*) FROM house_garages WHERE house_id=@h)=1 AND (SELECT COUNT(*) FROM house_furniture WHERE house_id=@h)=1,'HOUSE_SMOKE_OK','HOUSE_SMOKE_FAIL');
INSERT INTO account_moderation(account_id,ban_until,mute_until) VALUES(@a,-1,123456);
SELECT IF((SELECT ban_until FROM account_moderation WHERE account_id=@a)=-1 AND (SELECT mute_until FROM account_moderation WHERE account_id=@a)=123456,'MOD_SMOKE_OK','MOD_SMOKE_FAIL');
INSERT INTO phone_profiles(character_id) VALUES(@c),(@r);
SET @num1=1000000+FLOOR(RAND()*9000000);
SET @num2=IF(@num1=9999999,1000000,@num1+1);
UPDATE IGNORE phone_profiles SET number=@num1 WHERE character_id=@c AND number IS NULL;
UPDATE IGNORE phone_profiles SET number=@num1 WHERE character_id=@r AND number IS NULL;
SET @collision=ROW_COUNT();
UPDATE IGNORE phone_profiles SET number=@num2 WHERE character_id=@r AND number IS NULL;
SELECT IF(@collision=0 AND (SELECT number FROM phone_profiles WHERE character_id=@c)=@num1 AND (SELECT number FROM phone_profiles WHERE character_id=@r)=@num2,'PHONE_NUMBER_OK','PHONE_NUMBER_FAIL');
INSERT INTO phone_calls(caller_id,receiver_id,caller_number,receiver_number,status,created_at) VALUES(@c,@r,@num1,@num2,0,12345);
UPDATE phone_calls SET status=1,answered_at=12350,ended_at=12360 WHERE caller_id=@c AND receiver_id=@r;
SELECT IF((SELECT COUNT(*) FROM phone_calls WHERE caller_id=@c AND receiver_id=@r AND status=1 AND ended_at-answered_at=10)=1,'CALL_SQL_OK','CALL_SQL_FAIL');
INSERT INTO phone_contacts(owner_id,number,name_hex) VALUES(@c,@num2,'4672616e6b');
SAVEPOINT phone_social_test;
UPDATE phone_contacts SET favorite=1 WHERE owner_id=@c AND number=@num2;
UPDATE phone_profiles SET airplane=1,avatar=3 WHERE character_id=@r;
INSERT INTO phone_tweets(author_id,body_hex,media,created_at) VALUES(@c,'c59f',4,12345);
SET @tweet=LAST_INSERT_ID();
INSERT IGNORE INTO phone_tweet_likes(tweet_id,character_id,created_at) VALUES(@tweet,@r,12345),(@tweet,@r,12346);
INSERT INTO phone_tweet_comments(tweet_id,author_id,body_hex,created_at) VALUES(@tweet,@r,'74657374',12346);
SELECT IF((SELECT favorite FROM phone_contacts WHERE owner_id=@c AND number=@num2)=1 AND (SELECT airplane=1 AND avatar=3 FROM phone_profiles WHERE character_id=@r) AND (SELECT COUNT(*) FROM phone_tweet_likes WHERE tweet_id=@tweet)=1 AND (SELECT COUNT(*) FROM phone_tweet_comments WHERE tweet_id=@tweet AND hidden_at=0)=1 AND (SELECT body_hex='c59f' AND media=4 FROM phone_tweets WHERE id=@tweet),'PHONE_SOCIAL_OK','PHONE_SOCIAL_FAIL');
UPDATE phone_tweet_comments SET hidden_at=12347,hidden_by=@r WHERE tweet_id=@tweet AND author_id=@r;
UPDATE phone_tweets SET hidden_at=12347,hidden_by=@c WHERE id=@tweet AND author_id=@c;
SELECT IF((SELECT COUNT(*) FROM phone_tweets WHERE id=@tweet AND hidden_at=0)=0 AND (SELECT COUNT(*) FROM phone_tweet_comments WHERE tweet_id=@tweet AND hidden_at=0)=0,'PHONE_SOCIAL_HIDE_OK','PHONE_SOCIAL_HIDE_FAIL');
ROLLBACK TO SAVEPOINT phone_social_test;
INSERT INTO phone_messages(sender_id,receiver_id,body_hex,created_at) VALUES(@c,@r,'4d657268616261',12345);
SELECT IF((SELECT COUNT(*) FROM phone_messages WHERE receiver_id=p.character_id AND read_at=0)=1 AND p.number=@num2,'PHONE_PROFILE_OK','PHONE_PROFILE_FAIL')
FROM phone_profiles p JOIN character_inventory i ON i.character_id=p.character_id AND i.item_id=4 AND i.quantity>0 WHERE p.character_id=@r;
UPDATE character_inventory SET quantity=0 WHERE item_id=4 AND character_id=@r;
SELECT IF(COUNT(*)=0,'PHONE_REMOVED_OK','PHONE_REMOVED_FAIL')
FROM phone_profiles p JOIN character_inventory i ON i.character_id=p.character_id AND i.item_id=4 AND i.quantity>0 WHERE p.character_id=@r;
UPDATE character_inventory SET quantity=1 WHERE item_id=4 AND character_id=@r;
UPDATE phone_messages SET read_at=12346 WHERE sender_id=@c AND receiver_id=@r;
SAVEPOINT phone_index_test;
INSERT INTO phone_messages(sender_id,receiver_id,body_hex,created_at) VALUES(@r,@c,'74657374',12347);
SET @last_message=LAST_INSERT_ID();
SELECT IF(COUNT(*)=1 AND MAX(latest.last_id)=@last_message AND MAX(latest.peer)=@r,'PHONE_THREAD_INDEX_OK','PHONE_THREAD_INDEX_FAIL')
FROM (SELECT peer,MAX(last_id) AS last_id FROM (SELECT receiver_id AS peer,MAX(id) AS last_id FROM phone_messages WHERE sender_id=@c GROUP BY receiver_id UNION ALL SELECT sender_id AS peer,MAX(id) AS last_id FROM phone_messages WHERE receiver_id=@c GROUP BY sender_id) grouped GROUP BY peer ORDER BY last_id DESC LIMIT 50) latest;
ROLLBACK TO SAVEPOINT phone_index_test;

INSERT IGNORE INTO character_wallets(character_id) VALUES(@r);
SET @before=(SELECT bank FROM character_wallets WHERE character_id=@c)+(SELECT bank FROM character_wallets WHERE character_id=@r);
UPDATE character_wallets SET bank=bank-10 WHERE character_id=@c AND bank>=10;
UPDATE character_wallets SET bank=bank+10 WHERE character_id=@r AND bank<=999990;
INSERT INTO phone_transfers(sender_id,receiver_id,amount,created_at) VALUES(@c,@r,10,12345);
SELECT IF((SELECT COUNT(*) FROM phone_contacts WHERE owner_id=@c)=1 AND (SELECT COUNT(*) FROM phone_messages WHERE receiver_id=@r AND read_at=12346)=1 AND (SELECT COUNT(*) FROM phone_transfers WHERE sender_id=@c AND amount=10)=1 AND (SELECT bank FROM character_wallets WHERE character_id=@c)+(SELECT bank FROM character_wallets WHERE character_id=@r)=@before,'PHONE_SMOKE_OK','PHONE_SMOKE_FAIL');
INSERT INTO character_medical(character_id,condition_code,until_at,health,x,y,z,cause) VALUES(@c,1,123456,20,123,456,15,24);
SELECT IF((SELECT condition_code FROM character_medical WHERE character_id=@c)=1 AND (SELECT until_at FROM character_medical WHERE character_id=@c)=123456 AND (SELECT x FROM character_medical WHERE character_id=@c)=123,'MEDICAL_DOWN_OK','MEDICAL_DOWN_FAIL');
UPDATE character_medical SET wound_data='0:0,1:24' WHERE character_id=@c;
SELECT IF((SELECT wound_data FROM character_medical WHERE character_id=@c)='0:0,1:24','MEDICAL_WOUND_OK','MEDICAL_WOUND_FAIL');
UPDATE character_medical SET wound_data='' WHERE character_id=@c;
UPDATE character_medical SET condition_code=0,until_at=0,health=20 WHERE character_id=@c;
UPDATE character_wallets SET cash=4000 WHERE character_id=@c;
UPDATE character_wallets SET cash=cash-3000 WHERE character_id=@c AND cash>=3000;
UPDATE character_medical SET condition_code=2,until_at=123756 WHERE character_id=@c;
SELECT IF((SELECT cash FROM character_wallets WHERE character_id=@c)=1000 AND (SELECT condition_code FROM character_medical WHERE character_id=@c)=2 AND (SELECT health FROM character_medical WHERE character_id=@c)=20,'MEDICAL_TREAT_OK','MEDICAL_TREAT_FAIL');
UPDATE character_medical SET condition_code=0,until_at=0,health=100 WHERE character_id=@c;
UPDATE character_medical SET condition_code=3 WHERE character_id=@c;
SELECT IF((SELECT condition_code FROM character_medical WHERE character_id=@c)=3 AND (SELECT COUNT(*) FROM characters WHERE id=@c)=1 AND (SELECT COUNT(*) FROM character_inventory WHERE character_id=@c)>0,'MEDICAL_CK_OK','MEDICAL_CK_FAIL');
SAVEPOINT v23_test;
SET @taxi_total=(SELECT SUM(bank) FROM character_wallets WHERE character_id IN (@c,@r));
UPDATE character_wallets SET bank=bank-10 WHERE character_id=@r AND bank>=10;
UPDATE character_wallets SET bank=bank+10 WHERE character_id=@c;
INSERT INTO taxi_trips(driver_id,passenger_id,metres,waiting_seconds,fare) VALUES(@c,@r,0,0,10);
INSERT INTO faction_members(character_id,faction_id,rank_no) VALUES(@c,1,3),(@r,1,1);
INSERT INTO faction_audit(faction_id,actor_id,target_id,action,rank_no) VALUES(1,@c,@r,'join',1);
INSERT INTO character_law(character_id,wanted,jail_until) VALUES(@r,2,0);
INSERT INTO law_records(character_id,officer_id,action,points,jail_seconds,reason) VALUES(@r,@c,1,2,0,'Smoke');
UPDATE character_law SET wanted=0,jail_until=123456 WHERE character_id=@r;
INSERT INTO law_records(character_id,officer_id,action,points,jail_seconds,reason) VALUES(@r,@c,2,2,600,'Smoke jail');
SELECT IF((SELECT SUM(bank) FROM character_wallets WHERE character_id IN (@c,@r))=@taxi_total AND (SELECT COUNT(*) FROM taxi_trips WHERE driver_id=@c AND passenger_id=@r AND fare=10)=1 AND (SELECT COUNT(*) FROM faction_members WHERE faction_id=1 AND character_id IN(@c,@r))=2 AND (SELECT jail_until FROM character_law WHERE character_id=@r)=123456 AND (SELECT COUNT(*) FROM law_records WHERE character_id=@r)=2,'V23_SQL_OK','V23_SQL_FAIL');
SAVEPOINT ems_test;
INSERT INTO ems_staff(character_id,specialty,assignment) VALUES(@c,2,1);
INSERT INTO ems_sessions(character_id,rank_no,hourly,started_at,ended_at,active_seconds,earned,paid) VALUES(@c,3,400,123456,127056,3600,400,0);
INSERT INTO ems_treatments(patient_id,medic_id,treatment,fee,started_at,ends_at) VALUES(@r,@c,3,250,123456,123486);
SET @ems_id=LAST_INSERT_ID();
INSERT INTO character_bills(kind,asset_id,payer_id,due_at,amount,reason,officer_id) VALUES(5,@ems_id,@r,123456,250,'Orta tedavi',@c);
INSERT INTO ems_patient_records(patient_id,created_by,updated_by,record_text,created_at,updated_at) VALUES(@r,@c,@c,'Alerji testi',123456,123456);
SELECT IF((SELECT COUNT(*) FROM ems_salary)=9 AND (SELECT earned FROM ems_sessions WHERE character_id=@c)=400 AND (SELECT COUNT(*) FROM character_bills WHERE kind=5 AND asset_id=@ems_id AND payer_id=@r AND amount=250)=1 AND (SELECT COUNT(*) FROM ems_patient_records WHERE patient_id=@r)=1,'EMS_SQL_OK','EMS_SQL_FAIL');
ROLLBACK TO SAVEPOINT ems_test;
SAVEPOINT beta_test;
INSERT INTO character_weapons(character_id,model) VALUES(@c,22);
SET @serial=LAST_INSERT_ID();
UPDATE character_weapons SET storage_kind=1,storage_id=987 WHERE id=@serial;
INSERT INTO weapon_history(serial_id,actor_id,target_id,action,storage_kind,storage_id) VALUES(@serial,@c,@c,'store',1,987);
INSERT INTO armory_storage(kind,storage_id,ammo) VALUES(1,987,20);
UPDATE character_weapons SET character_id=@r,storage_kind=0,storage_id=NULL WHERE id=@serial;
INSERT INTO weapon_history(serial_id,actor_id,target_id,action) VALUES(@serial,@c,@r,'retrieve');
INSERT INTO rp_workshop(character_id,supplies,packages) VALUES(@c,1,1);
INSERT INTO rp_workshop_ledger(character_id,operation,amount) VALUES(@c,1,-120);
INSERT INTO medical_assistance(patient_id,medic_id) VALUES(@r,@c);
INSERT INTO law_fines(character_id,officer_id,record_id,amount,reason) SELECT @r,@c,id,100,'Smoke' FROM law_records WHERE character_id=@r AND action=1 LIMIT 1;
INSERT INTO support_tickets(character_id,body) VALUES(@r,'54657374');
SET @ticket=LAST_INSERT_ID();
UPDATE support_tickets SET status=1,assigned_id=@c WHERE id=@ticket AND status=0;
UPDATE support_tickets SET status=2,resolution='4f4b' WHERE id=@ticket AND assigned_id=@c;
SELECT IF((SELECT COUNT(*) FROM character_weapons WHERE id=@serial AND character_id=@r AND storage_kind=0)=1 AND (SELECT COUNT(*) FROM weapon_history WHERE serial_id=@serial)=2 AND (SELECT ammo FROM armory_storage WHERE kind=1 AND storage_id=987)=20 AND (SELECT COUNT(*) FROM rp_workshop_ledger WHERE character_id=@c)=1 AND (SELECT COUNT(*) FROM medical_assistance WHERE patient_id=@r)=1 AND (SELECT COUNT(*) FROM law_fines WHERE character_id=@r)=1 AND (SELECT status FROM support_tickets WHERE id=@ticket)=2,'BETA_SQL_OK','BETA_SQL_FAIL');
ROLLBACK TO SAVEPOINT beta_test;
SELECT IF((SELECT COUNT(*) FROM character_weapons WHERE id=@serial)=0 AND (SELECT COUNT(*) FROM weapon_history WHERE serial_id=@serial)=0 AND (SELECT COUNT(*) FROM support_tickets WHERE id=@ticket)=0 AND (SELECT COUNT(*) FROM medical_assistance WHERE patient_id=@r)=0 AND (SELECT COUNT(*) FROM law_fines WHERE character_id=@r)=0,'BETA_ROLLBACK_OK','BETA_ROLLBACK_FAIL');
ROLLBACK TO SAVEPOINT v23_test;
SELECT IF((SELECT COUNT(*) FROM taxi_trips WHERE driver_id=@c)=0 AND (SELECT COUNT(*) FROM faction_members WHERE character_id=@c)=0 AND (SELECT COUNT(*) FROM character_law WHERE character_id=@r)=0,'V23_ROLLBACK_OK','V23_ROLLBACK_FAIL');
SAVEPOINT gov_test;
SET @govbase=(SELECT balance FROM city_budget WHERE id=1);
SET @govcount=(SELECT COUNT(*) FROM government_ledger);
UPDATE city_budget SET balance=balance+250,collected=collected+250,last_source='repair_smoke',last_actor=@c,last_ref=987 WHERE id=1;
INSERT INTO garage_door_overrides(door_id,x,y,z,rx,ry,rz) VALUES(18,2006,2317.6,11.5,0,0,90) ON DUPLICATE KEY UPDATE rz=90;
SET @ammu=(SELECT MIN(s.seq) FROM seq_1_to_9999 s LEFT JOIN property_addresses a ON a.code=s.seq WHERE a.code IS NULL);
INSERT INTO property_addresses(code,kind,entity_id) VALUES(@ammu,5,99999);
SELECT IF((SELECT balance FROM city_budget WHERE id=1)=@govbase+250 AND (SELECT COUNT(*) FROM government_ledger WHERE source='repair_smoke' AND reference_id=987 AND amount=250)=1 AND (SELECT COUNT(*) FROM factions f JOIN city_factions cf ON cf.faction_id=f.id WHERE f.name='Government of Savana City' AND cf.category=3)=1 AND (SELECT COUNT(*) FROM garage_door_overrides WHERE door_id=18 AND rz=90)=1 AND (SELECT COUNT(*) FROM property_addresses WHERE code=@ammu AND kind=5)=1,'GOV_SQL_OK','GOV_SQL_FAIL');
ROLLBACK TO SAVEPOINT gov_test;
SELECT IF((SELECT balance FROM city_budget WHERE id=1)=@govbase AND (SELECT COUNT(*) FROM government_ledger)=@govcount AND (SELECT COUNT(*) FROM property_addresses WHERE code=@ammu)=0,'GOV_ROLLBACK_OK','GOV_ROLLBACK_FAIL');
SAVEPOINT city_test;
SET @citybase=(SELECT balance FROM city_budget WHERE id=1);
SET @citytreasury=(SELECT treasury FROM city_factions WHERE faction_id=1);
INSERT INTO economy_ledger(character_id,kind,reference_id,gross,tax) VALUES(@c,1,0,100,10);
UPDATE city_factions SET treasury=treasury+20 WHERE faction_id=1;
INSERT INTO city_faction_ledger(faction_id,actor_id,amount,kind) VALUES(1,@c,20,1);
INSERT INTO city_traffic(character_id,points,debt) VALUES(@r,4,400);
INSERT INTO city_citations(character_id,officer_id,violation,points,amount,issued_at) VALUES(@r,@c,3,4,400,UNIX_TIMESTAMP());
SET @citycitation=LAST_INSERT_ID();
INSERT INTO character_vehicles(owner_character_id,model,color1,color2,x,y,z,angle) VALUES(@r,401,0,0,548,-1282,17.2,0);
SET @cityv=LAST_INSERT_ID();
UPDATE character_vehicles SET city_wheel=1073,city_impound=1 WHERE id=@cityv;
INSERT INTO city_impounds(vehicle_id,citation_id,officer_id) VALUES(@cityv,@citycitation,@c);
INSERT INTO city_service_history(vehicle_id,payer_id,mechanic_id,kind,amount) VALUES(@cityv,@r,@c,3,250);
INSERT INTO city_ads(character_id,number,body,expires_at) VALUES(@r,5000001,'54657374',UNIX_TIMESTAMP()+86400);
INSERT INTO city_whitelist_applications(account_id,body) VALUES(@a,'Smoke application only');
INSERT INTO city_whitelist_review(account_id,decision) VALUES(@a,1);
SELECT IF((SELECT balance FROM city_budget WHERE id=1)=@citybase+10 AND (SELECT treasury FROM city_factions WHERE faction_id=1)=@citytreasury+20 AND (SELECT debt FROM city_traffic WHERE character_id=@r)=400 AND (SELECT city_wheel FROM character_vehicles WHERE id=@cityv)=1073 AND (SELECT COUNT(*) FROM city_impounds WHERE vehicle_id=@cityv AND active=1)=1 AND (SELECT COUNT(*) FROM city_service_history WHERE vehicle_id=@cityv)=1 AND (SELECT COUNT(*) FROM city_ads WHERE character_id=@r)=1 AND (SELECT COUNT(*) FROM city_whitelist_applications WHERE account_id=@a)=1,'CITY_SQL_OK','CITY_SQL_FAIL');
UPDATE city_impounds SET active=NULL,release_at=UNIX_TIMESTAMP() WHERE vehicle_id=@cityv AND active=1;
UPDATE character_vehicles SET city_impound=0 WHERE id=@cityv;
SELECT IF((SELECT COUNT(*) FROM city_impounds WHERE vehicle_id=@cityv AND active=1)=0 AND (SELECT city_impound FROM character_vehicles WHERE id=@cityv)=0,'CITY_RELEASE_OK','CITY_RELEASE_FAIL');
ROLLBACK TO SAVEPOINT city_test;
SELECT IF((SELECT balance FROM city_budget WHERE id=1)=@citybase AND (SELECT treasury FROM city_factions WHERE faction_id=1)=@citytreasury AND (SELECT COUNT(*) FROM character_vehicles WHERE id=@cityv)=0 AND (SELECT COUNT(*) FROM city_ads WHERE character_id=@r)=0 AND (SELECT COUNT(*) FROM city_whitelist_review WHERE account_id=@a)=0,'CITY_ROLLBACK_OK','CITY_ROLLBACK_FAIL');
SAVEPOINT sale_test;
INSERT INTO character_vehicles(owner_character_id,model,color1,color2,x,y,z,angle) VALUES(@c,401,0,0,548,-1282,17.2,0);
SET @salev=LAST_INSERT_ID();
SET @site=(SELECT MIN(id) FROM vehicle_market_sites);
INSERT INTO vehicle_sale_listings(vehicle_id,seller_id,price,expires_at,market_id,bay) VALUES(@salev,@c,1000,UNIX_TIMESTAMP()+604800,@site,1);
INSERT INTO vehicle_keys(vehicle_id,character_id) VALUES(@salev,@r);
INSERT INTO vehicle_key_items(vehicle_id,character_id) VALUES(@salev,@r);
UPDATE character_vehicles SET owner_character_id=@r WHERE id=@salev AND owner_character_id=@c;
DELETE FROM vehicle_keys WHERE vehicle_id=@salev;
DELETE FROM vehicle_key_items WHERE vehicle_id=@salev;
DELETE FROM vehicle_sale_listings WHERE vehicle_id=@salev;
INSERT INTO vehicle_sale_history(vehicle_id,seller_id,buyer_id,price,fee,sold_at) VALUES(@salev,@c,@r,1000,20,UNIX_TIMESTAMP());
INSERT INTO character_bills(kind,asset_id,payer_id,amount,due_at,reason,officer_id) VALUES(4,987654,@r,400,UNIX_TIMESTAMP(),'Smoke',@c);
SET @bill=LAST_INSERT_ID();
INSERT INTO city_traffic(character_id,debt) VALUES(@r,400);
UPDATE city_traffic SET debt=debt-400 WHERE character_id=@r AND debt>=400;
UPDATE character_bills SET paid_at=UNIX_TIMESTAMP() WHERE id=@bill AND paid_at=0;
SELECT IF((SELECT owner_character_id FROM character_vehicles WHERE id=@salev)=@r AND (SELECT COUNT(*) FROM vehicle_keys WHERE vehicle_id=@salev)=0 AND (SELECT COUNT(*) FROM vehicle_key_items WHERE vehicle_id=@salev)=0 AND (SELECT COUNT(*) FROM vehicle_sale_listings WHERE vehicle_id=@salev)=0 AND (SELECT COUNT(*) FROM vehicle_sale_history WHERE vehicle_id=@salev AND fee=20)=1 AND (SELECT paid_at>0 FROM character_bills WHERE id=@bill)=1 AND (SELECT debt FROM city_traffic WHERE character_id=@r)=0,'SALE_SQL_OK','SALE_SQL_FAIL');
ROLLBACK TO SAVEPOINT sale_test;
SELECT IF((SELECT COUNT(*) FROM vehicle_sale_history WHERE vehicle_id=@salev)=0 AND (SELECT COUNT(*) FROM character_vehicles WHERE id=@salev)=0 AND (SELECT COUNT(*) FROM character_bills WHERE id=@bill)=0,'SALE_ROLLBACK_OK','SALE_ROLLBACK_FAIL');
ROLLBACK;
'@
        $smokeResults = Invoke-Sql $invSmoke
        foreach ($marker in @('BINCO_BUY_OK','BINCO_DUP_OK','BINCO_WEAR_OK','BINCO_ZERO_OK','BINCO_ROLLBACK_OK','ANIM_SQL_OK')) {
            if ($smokeResults -notcontains $marker) { throw "Binco SQL smoke failed: $marker" }
        }
        Write-Host 'PASS: Binco wallet audit, duplicate rejection, wardrobe isolation, accessory edits and rollback.'
        foreach ($marker in @('PHONEFIT_SQL_OK','PHONEFIT_ROLLBACK_OK','SERVICE_SQL_OK','SERVICE_ROLLBACK_OK','ECONOMY_SQL_OK','ECONOMY_ROLLBACK_OK','DYNAMIC_BIZ_OK','DYNAMIC_BIZ_ARCHIVE_OK','PHONE_THREAD_INDEX_OK','PHONE_SOCIAL_OK','PHONE_SOCIAL_HIDE_OK','V23_SQL_OK','V23_ROLLBACK_OK','EMS_SQL_OK','BETA_SQL_OK','BETA_ROLLBACK_OK','CITY_SQL_OK','CITY_RELEASE_OK','CITY_ROLLBACK_OK','GOV_SQL_OK','GOV_ROLLBACK_OK','SALE_SQL_OK','SALE_ROLLBACK_OK')) {
            if ($smokeResults -notcontains $marker) { throw "Phone prop SQL smoke failed: $marker" }
        }
        Write-Host 'PASS: phone pose, economy, dynamic business creation/edit/archive and rollback.'
        foreach ($marker in @('NEEDS_PERSIST_OK','NEEDS_USE_OK','NEEDS_ROLLBACK_OK')) {
            if ($smokeResults -notcontains $marker) { throw "Needs smoke failed: $marker" }
        }
        Write-Host 'PASS: persistent needs, atomic inventory-consumption SQL and rollback.'
        foreach ($marker in @('ADMIN_DEFAULT_OK','ADMIN_SMOKE_OK','ADMIN_REVOKE_OK')) {
            if ($smokeResults -notcontains $marker) { throw "Admin SQL smoke failed: $marker" }
        }
        Write-Host 'PASS: admin default denial, role grant/revoke, wallet and inventory audit.'
        if ($smokeResults -notcontains 'PHONE_PROFILE_OK' -or $smokeResults -notcontains 'PHONE_REMOVED_OK') { throw 'Phone handset / unread SQL smoke failed.' }
        if ($smokeResults -notcontains 'PHONE_SMOKE_OK' -or $smokeResults -notcontains 'PHONE_NUMBER_OK' -or $smokeResults -notcontains 'CALL_SQL_OK') { throw 'Phone persistence / unique number SQL smoke failed.' }
        Write-Host 'PASS: phone number collision rejection and distinct permanent lines.'
        foreach ($marker in @('MEDICAL_DOWN_OK','MEDICAL_TREAT_OK','MEDICAL_CK_OK')) { if ($smokeResults -notcontains $marker) { throw "Medical smoke failed: $marker" } }
        Write-Host 'PASS: persisted injury, paid treatment and archived CK.'
        if ($smokeResults -notcontains 'HOUSE_SMOKE_OK') { throw 'House SQL smoke failed.' }
        Write-Host 'PASS: property ownership, wallet, keys, storage, garage and furniture schema.'
        if ($smokeResults -notcontains 'MOD_SMOKE_OK') { throw 'Moderation SQL smoke failed.' }
        if ($smokeResults -notcontains 'VEHICLE_SAFETY_OK' -or $smokeResults -notcontains 'MEDICAL_WOUND_OK') { throw 'Safety and wound SQL smoke failed.' }
        if ($smokeResults -notcontains 'VEHICLE_SMOKE_OK') { throw 'Vehicle SQL smoke failed.' }
        if ($smokeResults -notcontains 'POSITION_SMOKE_OK' -or $smokeResults -notcontains 'STATE_MARKET_OK') { throw 'Position/state market SQL smoke failed.' }
        foreach ($marker in @('PROPERTY_MIGRATION_OK','PROPERTY_UNIQUE_OK','PROPERTY_ROLLBACK_OK')) { if ($smokeResults -notcontains $marker) { throw "Property address smoke failed: $marker" } }
        if ($smokeResults -notcontains 'PUBLIC_DYNAMIC_OK' -or $smokeResults -notcontains 'PUBLIC_ROLLBACK_OK') { throw 'Dynamic public service / ATM / phone SQL smoke failed.' }
        if ($smokeResults -notcontains 'MARKET_SMOKE_OK') { throw 'Market SQL smoke failed.' }
        if ($smokeResults -notcontains 'GIVE_SMOKE_OK') { throw 'Transfer conservation smoke failed.' }
        if ($smokeResults -notcontains 'GROUND_SMOKE_OK') { throw 'Ground inventory smoke failed.' }
        foreach ($marker in @('GROUND_FULL_OK','GROUND_WORLD_OK','GROUND_PROTECTED_OK','GROUND_CLUSTER_OK')) {
            if ($smokeResults -notcontains $marker) { throw "Ground smoke failed: $marker" }
        }
        Write-Host 'PASS: archived ground schema compatibility (gameplay disabled).'
        if ($smokeResults -notcontains 'BANK_SMOKE_OK') { throw 'Bank persistence and audit smoke failed.' }
        Write-Host 'PASS: bank seed, atomic deposit/withdraw, stale write rejection and audit.'
        if ($smokeResults -notcontains 'INV_SMOKE_OK') { throw 'Inventory persistence smoke failed.' }
        Write-Host 'PASS: inventory seed, atomic debit and no refill.'
        $stdout = Join-Path $runtime 'omp-smoke-stdout.txt'
        $stderr = Join-Path $runtime 'omp-smoke-stderr.txt'
        $serverProcess = Start-Process -FilePath (Join-Path $server 'omp-server.exe') -WorkingDirectory $server -PassThru -RedirectStandardOutput $stdout -RedirectStandardError $stderr
        $ready = $false
        for ($i=0; $i -lt 40; $i++) {
            $output = Get-Content $stdout -Raw -ErrorAction SilentlyContinue
            if ($output -and $output.Contains('[SAVANA] CORE v0.56 | DB ready=1') -and $output.Contains('[SAVANA] NPC ready=1') -and $output.Contains('[SAVANA] ATM ready=1') -and $output.Contains('[SAVANA] ADDRESS ready=1') -and $output.Contains('[SAVANA] MAPEDIT ready=1') -and $output.Contains('[SAVANA] MARKET ready=1') -and $output.Contains('[SAVANA] BINCO ready=1') -and $output.Contains('[SAVANA] ANIM ready=1') -and $output.Contains('[SAVANA] POSITION ready=1') -and $output.Contains('[SAVANA] VEHICLES ready=1') -and $output.Contains('[SAVANA] ADMIN ready=1') -and $output.Contains('[SAVANA] HOUSES ready=1') -and $output.Contains('[SAVANA] BILLING ready=1') -and $output.Contains('[SAVANA] DOCUMENTS ready=1') -and $output.Contains('[SAVANA] SERVICES ready=1') -and $output.Contains('[SAVANA] ECONOMY ready=1') -and $output.Contains('[SAVANA] LAW ready=1') -and $output.Contains('[SAVANA] BETA ready=1') -and $output.Contains('[SAVANA] EMS ready=1') -and $output.Contains('[SAVANA] CITY ready=1') -and $output.Contains('[SAVANA] PHONE ready=1') -and $output.Contains('[SAVANA] PHONEFIT ready=1') -and $output.Contains('[SAVANA][PHONEFIT] loaded=2/2') -and $output.Contains('[SAVANA] MEDICAL ready=1') -and $output.Contains('[SAVANA] HOSPITAL ready=1') -and $output.Contains('[SAVANA] CALLS ready=1') -and $output.Contains('[SAVANA] Vanilla interior markers disabled=1') -and $output.Contains('[SAVANA] GROUND disabled=1') -and $output.Contains('[SAVANA] NEEDS ready=1') -and $output.Contains("Resource 'savana055' successfully packed") -and $output.Contains('[CEF] Network Server started successfully')) { $ready = $true; break }
            if ($serverProcess.HasExited) { break }
            Start-Sleep -Seconds 1
        }
        Get-Content $stdout -ErrorAction SilentlyContinue | Write-Host
        Get-Content $stderr -ErrorAction SilentlyContinue | Write-Host
        if (!$ready) { throw 'Gercek open.mp + DB baslangic testi basarisiz.' }
        # open.mp starts its artwork HTTP service lazily on the first registered model.
        if (!$output.Contains('[SAVANA][PHONE] custom prop=1 call prop=1')) { throw 'Savana phone model registration failed.' }
        foreach ($model in @('mobilephone4.dff','mobilephone4_call.dff','mobilephone4.txd')) {
            $asset = Get-Item (Join-Path $phoneModelPath $model)
            if ($asset.Length -lt 1024) { throw "Invalid phone asset: $model" }
            Write-Host "PASS: $model $($asset.Length) bytes"
        }
        $listeners = @(Get-NetTCPConnection -LocalPort $gamePort -State Listen -ErrorAction SilentlyContinue | Where-Object { $_.OwningProcess -eq $serverProcess.Id })
        if (@($listeners | Where-Object { $_.LocalAddress -ne '127.0.0.1' }).Count -gt 0) { throw 'Model sunucusu loopback disinda dinliyor.' }
        if ($listeners.Count -eq 0) { throw 'Model dosyalari var ama model HTTP sunucusu dinlemiyor.' }
        Write-Host 'PASS: Savana phone model registered, model download service listening.'
        Write-Host 'PASS: open.mp gamemode ve MySQL semasi hazir; DL yapilandirmasi etkin.' 
    } else {
        Write-Host 'Savana 0.3.DL aciliyor: 127.0.0.1:7777 (sadece bu bilgisayar).'
        Write-Host 'Yeni hesap icin Whitelist_Onayla.cmd dosyasini ikinci pencerede acin.'
        Push-Location $server
        try { & (Join-Path $server 'omp-server.exe') } finally { Pop-Location }
    }
} finally {
    if ($null -ne $serverProcess -and !$serverProcess.HasExited) { $serverProcess.Kill(); $serverProcess.WaitForExit() }
    if ($null -ne $dbProcess -and !$dbProcess.HasExited) {
        try {
            $admin = Find-MariaExe @('mariadb-admin.exe','mysqladmin.exe')
            & $admin "--defaults-extra-file=$rootCnf" --protocol=tcp --host=127.0.0.1 "--port=$dbPort" shutdown
        } catch { Write-Warning "MariaDB kapanis istegi basarisiz: $_" }
        if (!$dbProcess.WaitForExit(15000)) { Write-Warning 'MariaDB hala acik. Kendi surecinizi kontrol edin; veri guvenligi icin zorla kapatilmadi.' }
    }
}


