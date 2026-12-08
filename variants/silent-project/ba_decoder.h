#ifndef BA_DECODER_H
#define BA_DECODER_H

#include <stdint.h>

namespace ba {

class Decoder {
    uint32_t low = 0;
    uint32_t high = 65535;
    uint32_t code = 0;
    uint32_t bitOffset = 2048;

    unsigned bit(const uint8_t *video) {
        const uint32_t pos = bitOffset++;
        return (video[pos >> 3] >> (7 - (pos & 7))) & 1u;
    }

    unsigned change(const uint8_t *video, unsigned context) {
        const uint32_t split = low + (((high - low + 1) * video[context]) >> 8);
        const unsigned changed = code >= split;
        if (changed) low = split;
        else high = split - 1;
        for (;;) {
            uint32_t base = 0;
            if (low >= 32768) base = 32768;
            else if (high >= 32768) {
                if (low >= 16384 && high < 49152) base = 16384;
                else break;
            }
            low = (low - base) << 1;
            high = ((high - base) << 1) | 1;
            code = ((code - base) << 1) | bit(video);
        }
        return changed;
    }

public:
    void reset(const uint8_t *video) {
        low = code = 0;
        high = 65535;
        bitOffset = 2048;
        for (unsigned i = 0; i < 16; ++i) code = (code << 1) | bit(video);
    }

    static unsigned pixel(const uint8_t *frame, unsigned p) {
        return (frame[p >> 3] >> (p & 7)) & 1u;
    }

    void decode(const uint8_t *video, uint8_t *frame, const uint8_t *old, int width, int height) {
        const int stride = width + 2;
        for (int y = 1; y <= height; ++y) {
            for (int x = 1, p = y * stride + 1; x <= width; ++x, ++p) {
                const unsigned base = pixel(old, p);
                const unsigned neighbors = pixel(frame, p - 1) | (pixel(frame, p - stride) << 1) |
                    (pixel(frame, p - stride - 1) << 2) | (pixel(frame, p - stride + 1) << 3) |
                    (pixel(old, p - 1) << 4) | (pixel(old, p + 1) << 5) |
                    (pixel(old, p - stride) << 6) | (pixel(old, p + stride) << 7);
                const unsigned shift = p & 7;
                const unsigned value = change(video, neighbors ^ (255 * base)) ^ base;
                frame[p >> 3] = (frame[p >> 3] & ~(1u << shift)) | (value << shift);
            }
        }
    }
};

} // namespace ba
#endif
