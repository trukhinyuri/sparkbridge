# Changelog

## v0.2.0-alpha.1

- SparkBridgeMic 0.2.0.0 forwards audio written to the microphone render endpoint into the Windows capture endpoint. This changes the privacy boundary of the old silent input.
- Both pins use one 48 kHz stereo PCM32 transport. Use Windows shared mode for client conversion. Exclusive-mode requests for other formats may fail.
- The probe adds a cross-endpoint signal test and a ten-second level-only test. The offline suite exercises the bounded FIFO.
- The game playback interface remains 0.1.0.0. Close SteamVR before upgrading. Existing speaker installations can stay in place.

## v0.1.3-alpha.1

First public developer preview. The release number tracks the bundle. The two driver versions are independent.

- SparkBridge 0.1.0.0 provides a stereo WaveRT game endpoint.
- SparkBridgeMic 0.1.3.0 supplies a silent capture device and render sink with matching stereo defaults.
- Loopback reports endpoint identity, mute state, routing, session PIDs, format and signal detection.
- Native build scripts, negative packaging tests and optional lab signing are included.

One Quest 3 listening session passed with Half-Life: Alyx. See [validation limits](docs/Validation.md).
