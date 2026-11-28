#include "frame.h"

static void put16(uint8_t *p, uint16_t x) {
    p[0] = (uint8_t)x;
    p[1] = (uint8_t)(x >> 8);
}
static void put32(uint8_t *p, uint32_t x) {
    put16(p, (uint16_t)x);
    put16(p + 2, (uint16_t)(x >> 16));
}
uint16_t crc16(const uint8_t *p, uint8_t n) {
    uint16_t crc = 0xffff;
    while (n--) {
        crc ^= (uint16_t)*p++ << 8;
        for (uint8_t b = 0; b < 8; b++)
            crc = (crc & 0x8000u) ? (uint16_t)((crc << 1) ^ 0x1021u) : (uint16_t)(crc << 1);
    }
    return crc;
}
int16_t current_ma(uint16_t raw) {
    /* Signed shunt code, 40 uV/count over 20 milliohms, 2 mA/count. */
    return (int16_t)(((int16_t)(raw & 0xfff8u) / 8) * 2);
}
uint16_t voltage_mv(uint16_t raw) {
    return raw & 0x7ff8u;  /* 8 mV/count, bits 14 through 3. */
}
int16_t temperature_centi(uint16_t raw) {
    const int32_t code = (int16_t)(raw & 0xfff0u) / 16;
    /* One count is 6.25 centidegrees. Round halves away from zero. */
    return (int16_t)((code * 25 + (code < 0 ? -2 : 2)) / 4);
}
void pack_frame(const Reading *r, uint8_t *out) {
    out[0] = 'P'; out[1] = 'D'; out[2] = 1; out[3] = FRAME_BYTES;
    put16(out + 4, r->flags); put32(out + 6, r->sample); put32(out + 10, r->time_ms);
    for (uint8_t i = 0; i < 3; ++i) {
        put16(out + 14 + i*4, r->mv[i]);
        put16(out + 16 + i*4, (uint16_t)r->ma[i]);
    }
    put16(out + 26, (uint16_t)r->centi_c);
    put16(out + 28, crc16(out, 28));
}
