// Core Audio 'd5pd' v1 wire value: byte 0 version (0 = inactive), byte 1 state
// sequence, bytes 2..5 LX/LY/RX/RY, byte 6 face+hat, byte 7 shoulders/menu/clicks.
// Only a complete normal BT input report can become controller state.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
static inline bool ds5_pad_snapshot(const uint8_t *r, size_t n, uint8_t sequence, uint8_t out[8]) {
    if (!r || n != 78 || r[0] != 0x31 || (r[1] & 3) != 1 || (r[9] & 15) > 8) return false;
    // An extended snapshot marks a physical PS press in the high bit.
    // Reports with PS released retain the original eight-byte representation.
    out[0] = (r[11] & 1) ? 0x81 : 1; out[1] = sequence;
    for (int i = 0; i < 4; ++i) out[2+i] = r[2+i];
    out[6] = r[9]; out[7] = r[10];
    return true;
}
