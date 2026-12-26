// SPDX-License-Identifier: MS-PL
#pragma once
// A single transport format keeps render and capture frame boundaries identical.
// Shared-mode conversion for applications is handled by the Windows audio engine.
static KSDATAFORMAT_WAVEFORMATEXTENSIBLE BridgeMicFormats[] = {
    { { sizeof(KSDATAFORMAT_WAVEFORMATEXTENSIBLE), 0, 0, 0,
        STATICGUIDOF(KSDATAFORMAT_TYPE_AUDIO), STATICGUIDOF(KSDATAFORMAT_SUBTYPE_PCM),
        STATICGUIDOF(KSDATAFORMAT_SPECIFIER_WAVEFORMATEX) },
      { { WAVE_FORMAT_EXTENSIBLE, 2, 48000, 384000, 8, 32,
          sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX) },
        32, KSAUDIO_SPEAKER_STEREO, STATICGUIDOF(KSDATAFORMAT_SUBTYPE_PCM) } }
};
constexpr ULONG BridgeMicDefault = 0;
