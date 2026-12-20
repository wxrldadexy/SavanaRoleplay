$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Set-Location (Split-Path -Parent $PSScriptRoot)
function Find-Required([string]$root,[string]$name) {
    $file = Get-ChildItem $root -Filter $name -File -Recurse | Select-Object -First 1
    if (!$file) { throw "Eksik: $name ($root)" }
    return $file
}
function Assert-X86($file) {
    $bytes = [IO.File]::ReadAllBytes($file.FullName)
    if ($bytes.Length -lt 64 -or $bytes[0] -ne 77 -or $bytes[1] -ne 90) { throw "Gecersiz PE: $($file.Name)" }
    $offset = [BitConverter]::ToInt32($bytes,60)
    if ($offset -lt 0 -or $offset+6 -gt $bytes.Length -or [BitConverter]::ToUInt16($bytes,$offset+4) -ne 0x14c) { throw "x86 degil: $($file.Name)" }
}
$omp = Find-Required 'deps/omp' 'omp-server.exe'
Assert-X86 $omp
$ompRoot = $omp.Directory.FullName
$mysql = Find-Required 'deps/mysql' 'mysql.dll'
Assert-X86 $mysql
$bcrypt = Find-Required 'deps/bcrypt' 'bcrypt-samp.dll'
Assert-X86 $bcrypt
$pack = Join-Path $PWD 'build/SavanaRoleplay-LocalTest'
$server = Join-Path $pack 'server'
$plugins = Join-Path $server 'plugins'
$notices = Join-Path $pack 'third-party-notices'
New-Item -ItemType Directory -Force -Path $pack,$server,$plugins,$notices,(Join-Path $server 'gamemodes'),(Join-Path $server 'scriptfiles'),(Join-Path $server 'filterscripts'),(Join-Path $server 'models'),(Join-Path $pack 'sql') | Out-Null
'Optional Savana handset: place redistribution-authorized mobilephone4.dff and mobilephone4.txd here, then create phone_prop.ok to opt in before LocalTest starts. Source: emexD iPhone X https://libertycity.net/files/gta-san-andreas/137107-iphone-x.html. No third-party handset files are bundled. Stock fallback: 18868.' | Set-Content (Join-Path $server 'models/README.txt') -Encoding ASCII
Copy-Item $omp.FullName $server
Get-ChildItem $ompRoot -Filter '*.dll' -File | Copy-Item -Destination $server
Copy-Item (Join-Path $ompRoot 'components') $server -Recurse
$cefComponent = Find-Required 'deps/cef' 'Cef.dll'
Assert-X86 $cefComponent
Copy-Item $cefComponent.FullName (Join-Path $server 'components')
New-Item -ItemType Directory -Force -Path (Join-Path $server 'scriptfiles/cef') | Out-Null
Copy-Item 'cef/savana' (Join-Path $server 'scriptfiles/cef/savana1214opt1') -Recurse
Copy-Item $mysql.FullName $plugins
foreach ($name in @('libmariadb.dll','log-core.dll')) {
    $dll = Find-Required 'deps/mysql' $name
    Assert-X86 $dll
    Copy-Item $dll.FullName $server
}
Copy-Item $bcrypt.FullName $plugins
Copy-Item 'build/savana.amx' (Join-Path $server 'gamemodes')
Copy-Item 'local-test/*' $pack
Copy-Item 'sql/*.sql' (Join-Path $pack 'sql')
Copy-Item 'config.example.json' $pack
Copy-Item 'README.md' $pack
Copy-Item 'docs/TEST_PLAN.md' $pack
# Preserve upstream notices supplied in the official packages.
foreach ($item in @(@{name='open.mp';root='deps/omp'},@{name='mysql';root='deps/mysql'},@{name='bcrypt';root='deps/bcrypt'},@{name='omp-cef';root='deps/cef'})) {
    $dest = Join-Path $notices $item.name
    New-Item -ItemType Directory -Path $dest -Force | Out-Null
    $index = 0
    Get-ChildItem $item.root -Recurse -File | Where-Object {$_.Name -match '^(LICENSE|COPYING|NOTICE)(\.|$)'} | ForEach-Object {
        $index++
        Copy-Item $_.FullName (Join-Path $dest "$index-$($_.Name)")
    }
}
@'
Official upstream releases (unmodified third-party binaries):
open.mp v1.5.8.3079 https://github.com/openmultiplayer/open.mp/releases/tag/v1.5.8.3079
SA-MP MySQL R41-4 https://github.com/pBlueG/SA-MP-MySQL/releases/tag/R41-4
bcrypt-samp v2.2.3 https://github.com/lassir/bcrypt-samp/releases/tag/v2.2.3
omp-cef v1.4.2 https://github.com/aurora-mp/omp-cef/releases/tag/v1.4.2
MariaDB 11.4.14 downloaded separately during local setup: https://mariadb.org/download/
Savana sources are in the private project repository.
'@ | Set-Content (Join-Path $notices 'UPSTREAM.txt') -Encoding ASCII
Get-ChildItem $pack -Recurse -File | ForEach-Object {
    $hash = (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    $relative = $_.FullName.Substring($pack.Length+1).Replace('\','/')
    "$hash  $relative"
} | Set-Content (Join-Path $pack 'SHA256SUMS.txt') -Encoding ASCII
Write-Host "Local test package created: $pack"

