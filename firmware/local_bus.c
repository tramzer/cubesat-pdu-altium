#include <avr/io.h>
#include <util/delay.h>
#include "local_bus.h"
/* PC0 and PC1 form a private open-drain bus. PORT latches stay at zero. */
#define SD _BV(PC0)
#define SC _BV(PC1)
static void low(uint8_t mask) { DDRC |= mask; }
static void release(uint8_t mask) { DDRC &= (uint8_t)~mask; }
static void half(void) { _delay_us(4); }
static bool high_clock(void) {
    release(SC);
    for (uint8_t i=0; i<100; ++i) {
        if (PINC & SC) { half(); return true; }
        _delay_us(2);
    }
    return false;
}
static void stop(void) {
    low(SD); half(); (void)high_clock(); release(SD); half();
}
void local_recover(void) {
    PORTC &= (uint8_t)~(SC|SD);
    release(SD|SC);
    for (uint8_t i=0; i<9 && !(PINC & SD); ++i) {
        low(SC); half(); if (!high_clock()) break;
    }
    stop();
}
static bool start(void) {
    release(SD); half();
    if (!high_clock() || !(PINC & SD)) return false;
    low(SD); half(); low(SC); return true;
}
static bool send(uint8_t value) {
    for (uint8_t bit=0; bit<8; ++bit, value<<=1) {
        if (value & 0x80) release(SD); else low(SD);
        half(); if (!high_clock()) return false; low(SC);
    }
    release(SD); half(); if (!high_clock()) return false;
    bool ack = !(PINC & SD); low(SC); return ack;
}
static bool get(uint8_t *value, bool ack) {
    uint8_t byte=0; release(SD);
    for (uint8_t bit=0; bit<8; ++bit) {
        half(); if (!high_clock()) return false;
        byte=(uint8_t)((byte<<1) | !!(PINC & SD)); low(SC);
    }
    if (ack) low(SD); else release(SD);
    half(); if (!high_clock()) return false;
    low(SC); release(SD); *value=byte; return true;
}
static bool select_reg(uint8_t addr,uint8_t reg) {
    return start() && send((uint8_t)(addr<<1)) && send(reg);
}
bool sensor_write(uint8_t addr,uint8_t reg,uint16_t val,uint8_t bytes) {
    bool ok=select_reg(addr,reg);
    if (ok && bytes==2) ok=send((uint8_t)(val>>8));
    if (ok) ok=send((uint8_t)val);
    stop(); return ok;
}
bool sensor_read16(uint8_t addr,uint8_t reg,uint16_t *value) {
    uint8_t hi=0,lo=0;
    bool ok=select_reg(addr,reg) && start() && send((uint8_t)((addr<<1)|1)) &&
            get(&hi,true) && get(&lo,false);
    stop();
    if (ok) *value=((uint16_t)hi<<8)|lo;
    return ok;
}
