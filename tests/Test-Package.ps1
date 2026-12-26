#Requires -Version 7.2
param([switch]$Microphone, [string]$Package, [string]$LabCertificate)
$ErrorActionPreference = 'Stop'
$name = if ($Microphone) { 'SparkBridgeMic' } else { 'SparkBridge' }
if (!$Package) {
    $dir = if ($Microphone) { 'mic-arm64' } else { 'arm64' }
    $Package = "$PSScriptRoot\..\out\$dir"
}
$path = (Resolve-Path -LiteralPath $Package).Path
$files = @(Get-ChildItem -LiteralPath $path -Force)
if ($files.Count -ne 3 -or @($files | Where-Object { $_.Name -notin "$name.sys","$name.inf","$name.cat" }).Count) { throw 'Unexpected package contents.' }
$inf = Get-Content "$path\$name.inf" -Raw
if ($inf -notmatch 'NTarm64\.10\.0\.\.\.26100' -or $inf -notmatch "ROOT\\${name}Audio" -or $inf -match 'NTamd64|NTx86|ROOT\\Steam') { throw 'Wrong INF target.' }
$b = [IO.File]::ReadAllBytes("$path\$name.sys")
function Read-U16($offset) { [BitConverter]::ToUInt16($b,$offset) }
function Read-U32($offset) { [BitConverter]::ToUInt32($b,$offset) }
$pe = Read-U32 60
$opt = $pe + 24
if ((Read-U32 $pe) -ne 0x4550 -or (Read-U16 ($pe+4)) -ne 0xaa64 -or
    (Read-U16 $opt) -ne 0x20b -or (Read-U16 ($opt+68)) -ne 1) { throw 'Expected native ARM64 PE32+.' }
if (((Read-U16 ($opt+70)) -band 0x4140) -ne 0x4140) { throw 'Missing ASLR, NX or CFG flag.' }
$first = $opt + (Read-U16 ($pe+20))
for ($i=0; $i -lt (Read-U16 ($pe+6)); $i++) {
    $flags = Read-U32 ($first + $i*40 + 36)
    if (($flags -band 0xa0000000L) -eq 0xa0000000L) { throw 'Writable executable section.' }
}
if ([Text.Encoding]::ASCII.GetString($b) -match 'ZwWriteFile|ZwCreateFile') { throw 'File I/O import detected.' }
$offset = Read-U32 ($opt+144)
if ($LabCertificate) {
    $cert = [Security.Cryptography.X509Certificates.X509Certificate2]::new((Resolve-Path $LabCertificate).Path)
    if (!$offset) { throw 'Missing SYS signature.' }
    $end = $offset + (Read-U32 $offset)
    foreach ($blob in @(@{Bytes=$b[($offset+8)..($end-1)]},@{Bytes=[IO.File]::ReadAllBytes("$path\$name.cat")})) {
        $cms = [Security.Cryptography.Pkcs.SignedCms]::new()
        $cms.Decode([byte[]]$blob.Bytes)
        $cms.CheckSignature($true)
        if ($cms.SignerInfos.Count -ne 1 -or $cms.SignerInfos[0].Certificate.Thumbprint -ne $cert.Thumbprint) { throw 'Unexpected signer.' }
    }
    'Lab CMS signatures match the supplied certificate. Trust and catalog membership require separate validation.'
} elseif ($offset) { throw 'Expected unsigned SYS.' }
'PASS ARM64 package structure'
