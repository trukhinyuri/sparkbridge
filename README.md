# SparkBridge Audio

[![ARM64 build](https://github.com/trukhinyuri/sparkbridge/actions/workflows/build.yml/badge.svg)](https://github.com/trukhinyuri/sparkbridge/actions/workflows/build.yml)
[![Release](https://img.shields.io/github/v/release/trukhinyuri/sparkbridge?include_prereleases&label=preview)](https://github.com/trukhinyuri/sparkbridge/releases)
[![License](https://img.shields.io/badge/license-MS--PL-blue)](LICENSE)

**Native Windows on Arm audio drivers for Steam Link VR.** SparkBridge gives SteamVR a virtual stereo output and the two microphone endpoints it expects when connecting a headset.

A Quest 3 user confirmed **Half-Life: Alyx audio in the headset** on Windows 11 ARM64 with SteamVR 2.19.7. This result covers one configuration and one listening session. Version 0.2 adds an experimental [microphone return path](docs/Voice.md). See the validation record for the exact scope of testing.

> [!WARNING]
> Developer preview for recoverable test systems. The kernel drivers have no Microsoft production signature. Use a provisioned driver lab. The project does not change boot policy or install trust anchors.

[Download builds](https://github.com/trukhinyuri/sparkbridge/releases) · [Lab guide](docs/Lab.md) · [Architecture](docs/Design.md) · [Validation](docs/Validation.md) · [Build from source](docs/Build.md)

## What happens when you connect

```mermaid
flowchart LR
    A["Half-Life: Alyx"] --> B["SparkBridge speakers"]
    B -->|"WASAPI loopback"| C["SteamVR / Steam Link"]
    C -->|"Game audio"| D["Quest 3"]
    D -->|"Headset microphone"| C
    C -->|"Voice render"| E["SparkBridgeMic FIFO"]
    E -->|"Capture"| F["Windows voice app"]
```

The first prototype passed local playback tests while the headset remained silent. SteamVR's logs showed that its audio client also looked for a microphone and a playback endpoint on that adapter. Adding both and aligning their default formats allowed the game session to work. [Read the debugging sequence](docs/Validation.md).

| Component | Version | Role |
| --- | --- | --- |
| SparkBridge | 0.1.0.0 | Stereo game output for software loopback |
| SparkBridgeMic | 0.2.0.0 | Shared-mode voice bridge from Link to Windows capture |
| Loopback.exe | Included | ARM64 probe for routing, active sessions and signal detection |

## Start here

**Privacy change in 0.2** — Applications with microphone access may hear the remote voice stream. Anything sent to the microphone render endpoint can enter that stream. Do not route game audio there.

1. For an offline check, unpack a [release](https://github.com/trukhinyuri/sparkbridge/releases), verify its checksum and run `.\Loopback.exe --self-test`. No driver installation is required for this check.
2. For hardware validation, read the [lab guide](docs/Lab.md) before installing either adapter. Keep the original playback settings and a recovery path.
3. To contribute, follow [the build instructions](docs/Build.md) and [contribution guide](CONTRIBUTING.md). Useful next tests include reconnects, suspend/resume and extended playback.

## Project

Maintained by [Yuri Trukhin](https://github.com/trukhinyuri). Derived from [Microsoft SYSVAD](NOTICE.md) under the [Microsoft Public License](LICENSE). Steam, SteamVR, Half-Life and Quest are trademarks of their respective owners. This project is independent of Valve, Meta, NVIDIA and Microsoft.
