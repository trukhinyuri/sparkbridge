#Requires -Version 7.2
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$check = "$PSScriptRoot\Test-Package.ps1"
& $check
& $check -Microphone
& "$root\out\Loopback.exe" --invalid
if ($LASTEXITCODE -ne 3) { throw 'Unexpected CLI behavior' }
function Assert-Rejected([string]$path, [string]$reason) {
    try { & $check -Package $path }
    catch { if ($_.Exception.Message -like "*$reason*") { return }; throw }
    throw "Expected rejection for $reason"
}
Assert-Rejected "$root\out\mic-arm64" 'Unexpected package'
$tmp = New-Item -ItemType Directory -Path "$root\out\fixture-$([guid]::NewGuid())"
try {
    Copy-Item "$root\out\arm64\*" $tmp
    $sys = "$tmp\SparkBridge.sys"
    $bytes = [IO.File]::ReadAllBytes($sys)
    $pe = [BitConverter]::ToInt32($bytes,60)
    $bytes[$pe+4] = 0x64
    $bytes[$pe+5] = 0x86
    [IO.File]::WriteAllBytes($sys,$bytes)
    Assert-Rejected $tmp.FullName 'Expected native ARM64'
    Copy-Item "$root\out\arm64\SparkBridge.sys" $tmp -Force
    Set-Content "$tmp\SparkBridge.inf" 'wrong target'
    Assert-Rejected $tmp.FullName 'Wrong INF target'
    Set-Content "$tmp\unexpected.txt" 'unexpected'
    Assert-Rejected $tmp.FullName 'Unexpected package'
} finally {
    foreach ($file in 'SparkBridge.sys','SparkBridge.inf','sparkbridge.cat','unexpected.txt') {
        if (Test-Path "$tmp\$file") { Remove-Item -LiteralPath "$tmp\$file" }
    }
    [IO.Directory]::Delete($tmp.FullName)
}
'PASS negative tests'
& "$root\out\Loopback.exe" --self-test
if ($LASTEXITCODE) { throw 'Detector failed' }
