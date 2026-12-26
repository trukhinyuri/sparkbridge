# Quest microphone return path

[Lab setup](Lab.md) · [Architecture](Design.md) · [Results](Validation.md)

## Routing and privacy

SparkBridgeMic 0.2 changes the former silent placeholder into a virtual audio cable. Steam Link must deliver the headset microphone to **Speakers (Steam Streaming Microphone)**. In the receiving Windows application choose **Microphone (Steam Streaming Microphone)**. Keep game output on **Speakers (Steam Streaming Speakers)**.

The bridge cannot identify the source of PCM. Any application writing to the microphone render endpoint can inject audio into a call. Treat the capture endpoint as a live microphone. Turn off microphone sharing in the headset when finished. Avoid monitoring capture back into its own render endpoint. The driver does not activate the laptop microphone, access network sockets, store recordings or modify permissions.

## Verification

Close calls, streaming and recording apps first. The synthetic signal is visible to any concurrent consumer. Run from the extracted release directory.

1. Exit SteamVR. Run `./Loopback.exe --self-test` to exercise the detector and queue without opening audio devices.
2. Run `./Loopback.exe --voice-check`. The probe plays a quiet 997 Hz tone into the microphone render endpoint and reads the distinct capture endpoint. Success demonstrates local signal transfer. The older `--mic-sink` command only tests software loopback on the render side.
3. Connect Quest 3, allow Steam Link microphone access on the headset and enable microphone streaming if that option is available. Check that SteamVR has an active session on the microphone render endpoint. Confirm Windows permits desktop microphone access.
4. Run `./Loopback.exe --voice-level`. Stay quiet for two seconds, speak for four, then mute the headset microphone. The probe opens the virtual capture input, emits no tone and prints half-second peak values for ten seconds. It retains no audio file. It exits successfully when at least two intervals exceed 0.003 on the first channel. Look for peaks aligned with speech and a drop on mute. A loud background can trigger detection. This is not speech recognition.
5. Verify intelligibility in a private voice test before joining a call. Repeat after a reconnect. If the synthetic check passes but speech is missing, inspect Link permissions, headset mute, the Windows input choice and SteamVR audio logs. Do not switch to the physical microphone as a substitute for validation.

## Transport

The adapter owns a nonpaged 23,040-byte FIFO, enough for 60 ms at 48,000 stereo frames per second with eight bytes per frame. This is capacity, not measured latency. Each pin permits one system stream. Windows shared mode handles client mixing and conversion. Exclusive clients must accept stereo PCM32 at 48 kHz.

WaveRT position advances drive transfers. The stream position lock precedes the adapter lock. The FIFO never acquires a stream lock or calls a peer. Each transfer splits at the DMA wrap, bounds the copied region, preserves frame alignment and drops the oldest frames on overflow. Underflow reads as zero. Both streams must be running. On a direction change the FIFO is wiped. The stream destructor waits for the timer before dropping the miniport reference.

There is no custom echo cancellation, automatic gain control, clock drift compensation or per-application access control. Test long runs and sleep transitions on a recoverable machine. To revert to silent capture, roll back the companion package using the [lab guide](Lab.md) and the [previous preview](https://github.com/trukhinyuri/sparkbridge/releases/tag/v0.1.3-alpha.1).
