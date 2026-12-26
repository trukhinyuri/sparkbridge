// SPDX-License-Identifier: MS-PL
#pragma once
// Keep the first eight mono formats in order for SYSVAD speech mode indices.
#define BRIDGE_PCM(ch, rate, bits, mask) \
    { { sizeof(KSDATAFORMAT_WAVEFORMATEXTENSIBLE), 0, 0, 0, \
        STATICGUIDOF(KSDATAFORMAT_TYPE_AUDIO), STATICGUIDOF(KSDATAFORMAT_SUBTYPE_PCM), \
        STATICGUIDOF(KSDATAFORMAT_SPECIFIER_WAVEFORMATEX) }, \
      { { WAVE_FORMAT_EXTENSIBLE, ch, rate, rate * ch * (bits / 8), ch * (bits / 8), bits, \
          sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX) }, \
        bits, mask, STATICGUIDOF(KSDATAFORMAT_SUBTYPE_PCM) } }
#define BRIDGE_RATES(ch, mask) \
    BRIDGE_PCM(ch, 8000, 16, mask), BRIDGE_PCM(ch, 11025, 16, mask), \
    BRIDGE_PCM(ch, 16000, 16, mask), BRIDGE_PCM(ch, 22050, 16, mask), \
    BRIDGE_PCM(ch, 24000, 16, mask), BRIDGE_PCM(ch, 32000, 16, mask), \
    BRIDGE_PCM(ch, 44100, 16, mask), BRIDGE_PCM(ch, 48000, 16, mask), \
    BRIDGE_PCM(ch, 48000, 32, mask)
static KSDATAFORMAT_WAVEFORMATEXTENSIBLE BridgeMicFormats[] = {
    BRIDGE_RATES(1, KSAUDIO_SPEAKER_MONO),
    BRIDGE_RATES(2, KSAUDIO_SPEAKER_STEREO)
};
#undef BRIDGE_RATES
#undef BRIDGE_PCM
constexpr ULONG BridgeMicDefault = ARRAYSIZE(BridgeMicFormats) - 1; // Stereo PCM32, 48 kHz
