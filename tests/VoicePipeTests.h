// SPDX-License-Identifier: MS-PL
#pragma once
// Execute the production transfer algorithm with a single-threaded lock model.
// Kernel synchronization and IRQL require separate driver testing.
namespace VoiceSimulation {
using KIRQL = unsigned;
using KSPIN_LOCK = bool;
inline void KeInitializeSpinLock(bool* p) { *p = false; }
inline void KeAcquireSpinLock(bool* p, KIRQL* old) {
    if (*p) abort();
    *old = 0;
    *p = true;
}
inline void KeReleaseSpinLock(bool* p, KIRQL) {
    if (!*p) abort();
    *p = false;
}
#define SPARKBRIDGE_MIC
#include "../src/VoicePipe.h"
#undef SPARKBRIDGE_MIC

inline bool exercise() {
    VoicePipe pipe{};
    pipe.init();
    BYTE src[64], dst[64];
    for (unsigned i = 0; i < 64; ++i) src[i] = BYTE(i + 1);
    memset(dst, 0xff, sizeof(dst));
    pipe.state(src, false, true);
    pipe.transfer(src, false, src, 64, 0, 16);
    if (pipe.fifo.used) return false;
    pipe.state(dst, true, true);
    pipe.transfer(src, false, src, 64, 56, 32);
    pipe.transfer(dst, true, dst, 64, 48, 40);
    for (unsigned i = 0; i < 64; ++i) {
        const BYTE expected = i < 32 ? src[(56+i)%64] : BYTE(i < 40 ? 0 : 255);
        if (dst[(48+i)%64] != expected) return false;
    }
    pipe.transfer(src, false, src, 64, 0, 64);
    pipe.state(dst, true, false);
    pipe.state(dst, true, true);
    pipe.transfer(dst, true, dst, 64, 0, 64);
    for (BYTE x : dst) if (x) return false;
    pipe.transfer(src, false, src, 64, 0, 80);
    pipe.transfer(dst, true, dst, 64, 0, 64);
    for (unsigned i = 0; i < 64; ++i)
        if (dst[i] != src[(16+i)%64]) return false;
    pipe.transfer(src, false, src, 64, 3, 8);
    return !pipe.fifo.used && !pipe.lock;
}
}
