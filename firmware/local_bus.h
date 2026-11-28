#ifndef PDU_LOCAL_BUS_H
#define PDU_LOCAL_BUS_H
#include <stdint.h>
#include <stdbool.h>
void local_recover(void);
bool sensor_write(uint8_t address, uint8_t reg, uint16_t value, uint8_t length);
bool sensor_read16(uint8_t address, uint8_t reg, uint16_t *value);
#endif
