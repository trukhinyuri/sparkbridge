// SPDX-License-Identifier: MS-PL
#pragma once

// One nonpaged FIFO per adapter. Fixed 48 kHz stereo PCM32.
// The portable core also runs in the offline test suite.
struct VoiceFifo {
    static constexpr unsigned capacity = 48 * 8 * 60;
    unsigned char data[capacity];
    unsigned head, used;

    void reset() {
        head = used = 0;
#ifdef SPARKBRIDGE_MIC
        RtlSecureZeroMemory(data, sizeof(data));
#else
        memset(data, 0, sizeof(data));
#endif
    }

    void push(const unsigned char* src, unsigned n) {
        if (n > capacity) {
            src += n - capacity;
            n = capacity;
        }
        if (used > capacity - n) {
            head = (head + used + n - capacity) % capacity;
            used = capacity - n;
        }
        const unsigned tail = (head + used) % capacity;
        const unsigned first = n < capacity - tail ? n : capacity - tail;
        memcpy(data + tail, src, first);
        memcpy(data, src + first, n - first);
        used += n;
    }

    void pop(unsigned char* dst, unsigned n) {
        const unsigned take = used < n ? used : n;
        const unsigned first = take < capacity - head ? take : capacity - head;
        memcpy(dst, data + head, first);
        memcpy(dst + first, data, take - first);
        memset(dst + take, 0, n - take);
        head = (head + take) % capacity;
        used -= take;
    }
};

#ifdef SPARKBRIDGE_MIC
struct VoicePipe {
    KSPIN_LOCK lock;
    VoiceFifo fifo;
    const void* owner[2];

    void init() {
        KeInitializeSpinLock(&lock);
        owner[0] = owner[1] = nullptr;
        fifo.reset();
    }

    void state(const void* stream, bool capture, bool running) {
        KIRQL old;
        KeAcquireSpinLock(&lock, &old);
        auto& slot = owner[capture ? 1 : 0];
        if ((running && !slot) || (!running && slot == stream)) {
            slot = running ? stream : nullptr;
            fifo.reset();
        }
        KeReleaseSpinLock(&lock, old);
    }

    // Called with the stream position lock held. No callbacks or allocation.
    void transfer(const void* stream, bool capture, BYTE* dma, ULONG size,
                  ULONG start, ULONG bytes) {
        if (!dma || !size || !bytes || start >= size) return;
        if (bytes > size) {
            start = (ULONG)(((ULONGLONG)start + bytes) % size);
            bytes = size;
        }
        const ULONG first = min(bytes, size - start);
        if (capture) {
            RtlZeroMemory(dma + start, first);
            if (bytes > first) RtlZeroMemory(dma, bytes - first);
        }
        if ((start | bytes | size) & 7) return;
        // Bound the amount copied under the lock after scheduling stalls.
        if (bytes > VoiceFifo::capacity) {
            start = (ULONG)(((ULONGLONG)start + bytes - VoiceFifo::capacity) % size);
            bytes = VoiceFifo::capacity;
        }
        const ULONG part = min(bytes, size - start);
        KIRQL old;
        KeAcquireSpinLock(&lock, &old);
        if (owner[0] && owner[1] && owner[capture ? 1 : 0] == stream) {
            if (capture) {
                fifo.pop(dma + start, part);
                if (bytes > part) fifo.pop(dma, bytes - part);
            } else {
                fifo.push(dma + start, part);
                if (bytes > part) fifo.push(dma, bytes - part);
            }
        }
        KeReleaseSpinLock(&lock, old);
    }
};
#endif
