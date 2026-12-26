#Requires -Version 7.2
# Signs both packages in an isolated directory. Never establishes trust.
param([string]$InputRoot = "$PSScriptRoot\..\out")
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$kit = (Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots').KitsRoot10
$sign = "$kit\bin\10.0.26100.0\arm64\signtool.exe"
$cat = "$root\.tools\wdk\c\bin\10.0.26100.0\x86\Inf2Cat.exe"
$test = "$root\tests\Test-Package.ps1"
foreach ($tool in $sign,$cat) {
    if (!(Test-Path -LiteralPath $tool)) { throw "Missing tool $tool" }
}
& $test -Package "$InputRoot\arm64"
& $test -Microphone -Package "$InputRoot\mic-arm64"
$dest = "$root\out\lab-" + (Get-Date -Format 'yyyyMMdd-HHmmss')
New-Item -ItemType Directory -Path $dest | Out-Null
$cert = New-SelfSignedCertificate -Subject 'CN=SparkBridge Lab ONLY' -Type CodeSigningCert -HashAlgorithm SHA256 -KeyAlgorithm RSA -KeyLength 3072 -KeyExportPolicy NonExportable -NotAfter (Get-Date).AddDays(30) -CertStoreLocation Cert:\CurrentUser\My
try {
    $id = $cert.Thumbprint
    $public = "$dest\Lab.cer"
    [IO.File]::WriteAllBytes($public, $cert.Export([Security.Cryptography.X509Certificates.X509ContentType]::Cert))
    foreach ($mic in $false,$true) {
        $name = if ($mic) { 'SparkBridgeMic' } else { 'SparkBridge' }
        $dir = if ($mic) { 'mic-arm64' } else { 'arm64' }
        $target = New-Item -ItemType Directory "$dest\$dir"
        Copy-Item "$InputRoot\$dir\$name.sys","$InputRoot\$dir\$name.inf" -Destination $target
        & $sign sign /sha1 $id /s My /fd SHA256 "$target\$name.sys"
        if ($LASTEXITCODE) { throw 'SYS signing failed' }
        & $cat "/driver:$target" /os:10_GE_ARM64
        if ($LASTEXITCODE) { throw 'CAT generation failed' }
        & $sign sign /sha1 $id /s My /fd SHA256 "$target\$name.cat"
        if ($LASTEXITCODE) { throw 'CAT signing failed' }
        & $test -Microphone:$mic -Package $target.FullName -LabCertificate $public
    }
    "Lab package $dest"
    "Lab signer $id"
} finally {
    Remove-Item -LiteralPath ("Cert:\CurrentUser\My\" + $cert.Thumbprint) -DeleteKey -Force
}
