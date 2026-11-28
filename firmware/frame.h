#ifndef PDU_FRAME_H
#define PDU_FRAME_H
#include <stdint.h>
#define FRAME_BYTES 30u
#define MON_VALID  0x0001u
#define TEMP_VALID 0x0002u
#define RAIL5_BAD  0x0004u
#define RAIL33_BAD 0x0008u
#define OVERRUN    0x0010u
#define BOOT_FRAME 0x0020u
#define BAD_I INT16_MIN
#define BAD_V UINT16_MAX
typedef struct {
    uint32_t sample, time_ms;
    uint16_t flags, mv[3];
    int16_t ma[3], centi_c;
} Reading;
uint16_t crc16(const uint8_t *p, uint8_t n);
void pack_frame(const Reading *r, uint8_t *out);
int16_t current_ma(uint16_t raw);
uint16_t voltage_mv(uint16_t raw);
int16_t temperature_centi(uint16_t raw);
#endif
