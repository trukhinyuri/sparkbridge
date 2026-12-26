#Requires -Version 7.2
$ErrorActionPreference = 'Stop'
if (!('SparkBridge.CiState' -as [type])) {
Add-Type @"
using System.Runtime.InteropServices;
namespace SparkBridge {
 public static class CiState {
  [DllImport("ntdll.dll")]
  public static extern int NtQuerySystemInformation(int type, [In, Out] uint[] info, int size, out int used);
 }
}
"@
}
$v = [uint32[]]@(8,0)
$n = 0
$status = [SparkBridge.CiState]::NtQuerySystemInformation(103,$v,8,[ref]$n)
if ($status -ne 0 -or $n -lt 8) { throw 'Unable to query active code integrity flags.' }
$user = [Security.Principal.WindowsPrincipal]::new([Security.Principal.WindowsIdentity]::GetCurrent())
[pscustomobject]@{
    Architecture = [Runtime.InteropServices.RuntimeInformation]::OSArchitecture
    Build = [Environment]::OSVersion.Version.Build
    Administrator = $user.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
    CIFlags = '0x{0:X}' -f $v[1]
    TestSigning = [bool]($v[1] -band 2)
    MemoryIntegrity = [bool]($v[1] -band 0x400)
    MicrophoneCount = @(Get-CimInstance Win32_PnPEntity -Filter "Service='SparkBridgeMic'").Count
    SpeakerCount = @(Get-CimInstance Win32_PnPEntity -Filter "Service='SparkBridge'").Count
}
