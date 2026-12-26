# Architecture

[Overview](../README.md) · [Validation record](Validation.md) · [Lab guide](Lab.md)

## Why two adapters

In the tested SteamVR release the Link client discovered playback and microphone devices with the advertised names below. A speaker alone passed Windows loopback but the Link audio thread repeatedly retried initialization. This is an observation about one client release. The discovery algorithm is undocumented.

| Windows label | PnP service | Direction | Behavior |
| --- | --- | --- | --- |
| Speakers (Steam Streaming Speakers) | SparkBridge | Render | Game mix for Windows software loopback |
| Microphone (Steam Streaming Microphone) | SparkBridgeMic | Capture | Receives queued voice or silence on underrun |
| Speakers (Steam Streaming Microphone) | SparkBridgeMic | Render | Writes incoming voice into an adapter-local FIFO |

Selecting the microphone sink for game playback can leak the game mix to voice applications. The adapter provider is SparkBridge Project. Independent hardware IDs keep the packages separate from vendor drivers. No Steam files are patched or redistributed.

## Code map

- [minipairs.h](../src/minipairs.h) registers wave and topology pairs. The `SPARKBRIDGE_MIC` build selects both sides of the companion. Both targets use PortCls and WaveRT with KMDF 1.33.
- [minwavert.cpp](../src/EndpointsCommon/minwavert.cpp) gates stream creation by pin and direction. The game target admits only the system render stream. There is no hardware offload or hardware loopback pin.
- [minwavertstream.cpp](../src/EndpointsCommon/minwavertstream.cpp) advances the virtual DMA position. Capture buffers start cleared. [VoicePipe.h](../src/VoicePipe.h) transfers elapsed frames between the two DMA rings. See [queue and privacy semantics](Voice.md).
- [MicFormats.h](../src/EndpointsCommon/MicFormats.h) defines a shared PCM table. Default and communications modes select stereo, 48 kHz, 32-bit PCM. Windows exposes a shared floating-point mix. Steam controls the network codec.
- [Loopback.cpp](../tests/Loopback.cpp) selects one active endpoint by friendly name and parent PnP service. Its SWD mapping is Windows-specific. Ambiguous matches stop playback.

## Privacy boundary

The driver contains no networking or recording service. Windows supplies [WASAPI loopback](https://learn.microsoft.com/en-us/windows/win32/coreaudio/loopback-recording). Other applications routed to these speakers may be audible in the remote mix. The probe correlates samples in memory against a 997 Hz reference. It does not write audio to disk or change volume. Redact PIDs and device information before sharing logs.
