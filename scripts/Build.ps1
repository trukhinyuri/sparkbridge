#Requires -Version 7.2
param([switch]$Microphone, [string]$WdkRoot = "$PSScriptRoot\..\.tools\wdk\c")
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$src = "$root\src"
$out = "$root\out\arm64"
$obj = "$root\out\obj"
$name = 'SparkBridge'
if ($Microphone) {
    $name = 'SparkBridgeMic'
    $out = "$root\out\mic-arm64"
    $obj = "$root\out\mic-obj"
}
$version = '10.0.26100.0'
$sdk = (Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots').KitsRoot10
$locator = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $locator -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.ARM64 -property installationPath
if (!$vs) { throw 'Install the MSVC ARM64 build tools.' }
$vc = (Get-ChildItem "$vs\VC\Tools\MSVC" -Directory | Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1).FullName
$hostArch = [Runtime.InteropServices.RuntimeInformation]::ProcessArchitecture.ToString().ToLowerInvariant()
if ($hostArch -ne 'arm64') { throw 'Run native ARM64 PowerShell for this toolchain.' }
$bin = "$vc\bin\Host$hostArch\arm64"
$inc = "$WdkRoot\Include\$version"
$win = "$sdk\Include\$version"
$lib = "$WdkRoot\Lib"
$dirs = @($src, "$src\EndpointsCommon", "$inc\km", "$inc\km\crt", "$inc\shared", "$win\shared",
          "$WdkRoot\Include\wdf\kmdf\1.33", "$vc\include", "$win\ucrt", "$win\um")
$defines = @('_ARM64_', 'ARM64', '_WIN64', '_WIN32', 'WINNT=1', 'NTDDI_VERSION=0x0A00000C',
             '_WIN32_WINNT=0x0A00','WINVER=0x0A00','UNICODE','_UNICODE',
             'KMDF_VERSION_MAJOR=1','KMDF_VERSION_MINOR=33','_USE_WAVERT_', 'PC_IMPLEMENTATION',
             '_NEW_DELETE_OPERATORS_', 'DEPRECATE_DDK_FUNCTIONS=1', 'NDEBUG', 'DBG=0')
if ($Microphone) { $defines += 'SPARKBRIDGE_MIC' }
$flags = @('/nologo','/c','/kernel','/std:c++17','/Zl','/Zp8','/GR-','/GS','/O2','/Gy','/Gw','/W3','/WX','/guard:cf','/MP4','/utf-8')
$flags += $defines | ForEach-Object {"/D$_"}
$flags += $dirs | ForEach-Object {"/I$_"}
$files = Get-ChildItem $src -Filter *.cpp -File -Recurse | Sort-Object FullName
if (!$Microphone) { $files = $files | Where-Object Name -ne 'micintopo.cpp' }
if (!(Test-Path "$inc\km\ntddk.h")) { throw 'WDK is missing. Run scripts/Restore.ps1 first.' }
New-Item -Type Directory -Force $out,$obj | Out-Null
Push-Location $obj
try {
    & "$bin\cl.exe" @flags $files.FullName
    if ($LASTEXITCODE) { throw 'Compiler failed.' }
    & "$sdk\bin\$version\$hostArch\rc.exe" /nologo /i "$win\um" /i "$win\shared" /fo "$name.res" "$root\package\$name.rc"
    if ($LASTEXITCODE) { throw 'Version resource failed.' }
    $objects = $files | ForEach-Object { "$($_.BaseName).obj" }
    & "$bin\link.exe" /nologo /driver:wdm /subsystem:native,10.00 /machine:arm64 /entry:FxDriverEntry /nodefaultlib /incremental:no /opt:ref /opt:icf /dynamicbase /nxcompat /guard:cf /release "/out:$out\$name.sys" "/libpath:$lib\$version\km\arm64" "/libpath:$lib\wdf\kmdf\arm64\1.33" @objects "$name.res" WdfDriverEntry.lib WdfLdr.lib BufferOverflowFastFailK.lib ntoskrnl.lib hal.lib wmilib.lib portcls.lib stdunk.lib libcntpr.lib ks.lib
    if ($LASTEXITCODE) { throw 'Link failed.' }
} finally { Pop-Location }
# Build and verify an unsigned package. No test certificate is installed.
$inf = "$out\$name.inf"
Get-Content "$root\package\$name.inf" -Raw | Set-Content $inf -Encoding unicode -NoNewline
& "$WdkRoot\tools\$version\$hostArch\infverif.exe" /w /v $inf
if ($LASTEXITCODE) { throw 'INF validation failed.' }
& "$WdkRoot\bin\$version\x86\Inf2Cat.exe" "/driver:$out" /os:10_GE_ARM64
if ($LASTEXITCODE) { throw 'Catalog generation failed.' }

Push-Location $obj
try {
    $userIncludes = @("$vc\include","$win\ucrt","$win\shared","$win\um","$win\winrt") | ForEach-Object {"/I$_"}
    & "$bin\cl.exe" /nologo /W4 /WX /std:c++17 /MT /EHsc /O2 /guard:cf /DUNICODE /D_UNICODE @userIncludes "$root\tests\Loopback.cpp" "/Fe:$root\out\Loopback.exe" /link /guard:cf "/libpath:$vc\lib\arm64" "/libpath:$sdk\Lib\$version\um\arm64" "/libpath:$sdk\Lib\$version\ucrt\arm64" ole32.lib uuid.lib kernel32.lib cfgmgr32.lib
    if ($LASTEXITCODE) { throw 'Loopback test build failed.' }
} finally { Pop-Location }
