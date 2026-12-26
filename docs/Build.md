# Build and test

Use a fresh checkout and native ARM64 PowerShell 7.2 or later. Install Visual Studio Build Tools with MSVC C++ ARM64 tools and Windows SDK 10.0.26100.0 including SignTool. The local build used MSVC 14.52.37025. The WDK package contains x86 Inf2Cat, so Windows must support that build tool.

```powershell
git clone https://github.com/trukhinyuri/sparkbridge.git
Set-Location sparkbridge
./scripts/Restore.ps1
./scripts/Build.ps1
./scripts/Build.ps1 -Microphone
./tests/Run.ps1
```

Restore checks the initial [WDK NuGet download](https://www.nuget.org/packages/Microsoft.Windows.WDK.ARM64/10.0.26100.6584) against a pinned SHA-256 digest. An existing cache is reused. Use a new trusted checkout for releases. The build discovers MSVC via vswhere, treats compiler warnings as errors, runs InfVerif /w and generates an ARM64 catalog with Inf2Cat. Build sequentially because both targets produce the same probe.

| Path | Contents |
| --- | --- |
| `out/arm64` | Unsigned speaker SYS, INF and CAT |
| `out/mic-arm64` | Unsigned companion SYS, INF and CAT |
| `out/Loopback.exe` | Native user-mode diagnostics |

The [workflow](../.github/workflows/build.yml) uses a Windows ARM64 runner with read-only repository access. It never signs or installs drivers. Tests check machine type, native subsystem, PE hardening flags, section permissions, package contents and detector behavior. Flags alone cannot establish memory safety.

## Optional private lab signing

Run `./scripts/New-TestPackage.ps1` after building or supply `-InputRoot` pointing at the extracted unsigned release directory. The script creates a 30-day non-exportable RSA signing key in the current user's personal store. It signs the drivers, regenerates catalogs, signs them, checks both CMS signatures and exports the public certificate. It deletes the temporary key in a finally block. If the process is interrupted, inspect the personal store for a residual SparkBridge Lab ONLY entry.

The resulting `out/lab-…` folder is separate from the unsigned build. The signer changes on every run. Lab signatures are not timestamped. The script does not enroll certificates, change boot options or load code into the kernel. Continue with [lab validation](Lab.md).
