#Requires -Version 7.2
$ErrorActionPreference = 'Stop'
$base = Join-Path (Split-Path $PSScriptRoot) '.tools'
$dest = Join-Path $base 'wdk'
if (Test-Path "$dest\c\Include\10.0.26100.0\km\ntddk.h") { return }
if (Test-Path $dest) { throw 'Incomplete WDK cache. Inspect .tools/wdk before retrying.' }
New-Item -ItemType Directory -Force $base | Out-Null
$id = 'microsoft.windows.wdk.arm64'
$version = '10.0.26100.6584'
$expected = 'E705B2A63EAB891DEF8F98087666F93E8F21DA8E3B5DEF81A624B83FEF5BDAE9'
$tmp = Join-Path $base ([guid]::NewGuid().ToString())
try {
    Invoke-WebRequest "https://api.nuget.org/v3-flatcontainer/$id/$version/$id.$version.nupkg" -OutFile "$tmp.zip"
    if ((Get-FileHash "$tmp.zip" -Algorithm SHA256).Hash -ne $expected) { throw 'WDK hash mismatch.' }
    [IO.Compression.ZipFile]::ExtractToDirectory("$tmp.zip", $tmp)
    [IO.Directory]::Move($tmp, $dest)
} finally {
    if (Test-Path "$tmp.zip") { Remove-Item -LiteralPath "$tmp.zip" }
}
