# Validation record

## Playback baseline, v0.1.3-alpha.1

Windows 11 ARM64 build 28000, NVIDIA RTX Spark, SteamVR 2.19.7, Steam Link over Wi-Fi, Meta Quest 3 and Half-Life: Alyx. Test signing and memory integrity were active. One listener confirmed game audio in the headset. The public archives are clean rebuilds with separate signatures. They have not been installed on the test machine.

| Experiment | Observation | Decision |
| --- | --- | --- |
| Speaker only | Windows loopback passed. SteamVR found the speakers and failed to find a microphone. | Add a separate adapter. |
| Mic 0.1.0 | SteamVR found capture and requested a microphone output. | Add a render sink on the same adapter. |
| Mic 0.1.1 | GetService returned 0x88890004. Reconnecting did not resolve the failure. | Align supported formats. |
| Mic 0.1.2 | Initialize returned 0x88890008. The live mix was mono while the persisted device setting was stereo. | Align default and communications modes. |
| Mic 0.1.3 | Both sides used stereo defaults. The sink passed a 67,200-frame loopback check. SteamVR and Alyx opened active sessions. | The listener confirmed Alyx audio on Quest 3. |

The initial tones were inaudible in the headset despite local detection. Windows endpoint peak readings stayed at zero even during a verified local probe. Neither a meter reading nor a Windows loopback result establishes delivery. Confirm a real game session.

## Release gates

- Passed locally on ARM64 — native compilation, INF and catalog generation, PE checks, rejection of malformed fixtures, offline detector tests.
- Observed once — Alyx audio in Quest. No measured latency or quality score.
- The playback baseline deliberately emitted silence on capture. Voice testing is tracked separately below.
- Pending — repeat connections, long sessions, removal, suspend/resume, memory pressure, Driver Verifier, HLK, certification and production signing.

Review stream lifetime, concurrent teardown, packet sizing, timer cancellation, rollover and protected content before production use. For each new hardware combination record build numbers, package hashes, endpoint formats and original routing. Repeat connection twice, exercise a 30-minute session, then check routing after disconnect and removal. Report glitches separately from video drops.

## Voice preview, v0.2.0-alpha.1

Both targets built on Windows ARM64. The native offline suite exercises FIFO wrap, truncation, overflow, underrun, reset, frame alignment, concurrent-direction gating and DMA wrap using a single-threaded model. It does not simulate kernel scheduling. The 997 Hz cross-endpoint probe failed as expected on the installed 0.1.3.0 silent adapter, while same-endpoint loopback passed.

Hardware validation of the new voice path remains pending. Do not infer headset voice delivery from the earlier game playback result. See [the voice test plan](Voice.md).
