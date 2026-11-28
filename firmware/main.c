#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/wdt.h>
#include <util/atomic.h>
#include <util/twi.h>
#include <string.h>
#include "frame.h"
#include "local_bus.h"

#define INA 0x40u
#define TMP 0x48u
#define HOST 0x2au
#define NONE 0xffu
static volatile uint32_t milliseconds;
static uint8_t published[2][FRAME_BYTES], twi_image[FRAME_BYTES], spi_image[FRAME_BYTES];
static volatile uint8_t active;
static uint8_t twi_pos, spi_pos=NONE;

void reset_watchdog(void) __attribute__((naked,used,section(".init3")));
void reset_watchdog(void) { MCUSR=0; wdt_disable(); }
ISR(TIMER1_COMPA_vect) { ++milliseconds; }
static uint32_t now(void) {
    uint32_t v; ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { v=milliseconds; } return v;
}
static void publish(const Reading *r) {
    uint8_t spare=active^1u;
    pack_frame(r,published[spare]);
    __asm__ volatile("" ::: "memory");
    active=spare; /* single-byte atomic pointer flip; each bus latches an independent copy */
}
#define TWI_GO (_BV(TWINT)|_BV(TWEN)|_BV(TWIE)|_BV(TWEA))
ISR(TWI_vect) {
    switch (TW_STATUS) {
    case TW_ST_SLA_ACK:
    case TW_ST_ARB_LOST_SLA_ACK:
        memcpy(twi_image,published[active],FRAME_BYTES);
        twi_pos=0;
        /* fall through */
    case TW_ST_DATA_ACK:
        TWDR=(twi_pos<FRAME_BYTES) ? twi_image[twi_pos++] : 0xff;
        break;
    case TW_BUS_ERROR:
        TWCR=TWI_GO|_BV(TWSTO);
        return;
    default: break; /* Receiver writes are discarded, STOP and NACK end a read. */
    }
    TWCR=TWI_GO;
}
ISR(PCINT0_vect) {
    /* Both SS edges delimit a new transaction. Host provides at least 100 us setup. */
    spi_pos=NONE;
    SPDR=0;
}
ISR(SPI_STC_vect) {
    uint8_t rx=SPDR;
    if (PINB & _BV(PB2)) { spi_pos=NONE; return; }
    if (spi_pos==NONE) {
        if (rx!=0xa5) { SPDR=0xff; return; }
        memcpy(spi_image,published[active],FRAME_BYTES);
        spi_pos=0;
    }
    SPDR=(spi_pos<FRAME_BYTES) ? spi_image[spi_pos++] : 0xff;
}
static Reading empty_reading(uint32_t seq,uint32_t timestamp,uint16_t flags) {
    Reading r={.sample=seq,.time_ms=timestamp,.flags=flags,
        .mv={BAD_V,BAD_V,BAD_V},.ma={BAD_I,BAD_I,BAD_I},.centi_c=BAD_I};
    return r;
}
static bool read_monitor(Reading *r) {
    uint16_t flag, sh[3], bus[3];
    if (!sensor_read16(INA,0x0f,&flag) || !(flag&1u)) return false;
    for (uint8_t i=0;i<3;++i)
        if (!sensor_read16(INA,(uint8_t)(1+2*i),&sh[i]) ||
            !sensor_read16(INA,(uint8_t)(2+2*i),&bus[i])) return false;
    for (uint8_t i=0;i<3;++i) { r->ma[i]=current_ma(sh[i]); r->mv[i]=voltage_mv(bus[i]); }
    if (r->mv[1]<4900 || r->mv[1]>5100) r->flags|=RAIL5_BAD;
    if (r->mv[2]<3234 || r->mv[2]>3366) r->flags|=RAIL33_BAD;
    return true;
}
int main(void) {
    CLKPR=_BV(CLKPCE); CLKPR=0;
    Reading r=empty_reading(0,0,BOOT_FRAME); publish(&r);
    TCCR1B=_BV(WGM12)|_BV(CS11)|_BV(CS10); OCR1A=124; TIMSK1=_BV(OCIE1A);
    TWAR=(uint8_t)(HOST<<1); TWCR=TWI_GO;
    DDRB|=_BV(PB4); SPDR=0; SPCR=_BV(SPE)|_BV(SPIE);
    PCMSK0=_BV(PCINT2); PCIFR=_BV(PCIF0); PCICR=_BV(PCIE0);
    sei(); wdt_enable(WDTO_1S); local_recover();
    uint32_t next=100, sequence=0, read_at=0;
    bool waiting=false, mon_trigger=false, tmp_trigger=false;
    for (;;) {
        wdt_reset();
        uint32_t t=now();
        if ((int32_t)(t-next)>=0) {
            uint32_t missed=(t-next)/100u;
            sequence+=1u+missed;
            r=empty_reading(sequence,t,(missed || waiting) ? OVERRUN : 0);
            next+=100u*(1u+missed);
            local_recover();
            /* All three channels, one average, 1.1 ms bus/shunt, triggered mode. */
            mon_trigger=sensor_write(INA,0x00,0x7123,2);
            /* Set shutdown explicitly so replacement/browned-out sensors can rejoin. */
            tmp_trigger=sensor_write(TMP,0x01,0x01,1) && sensor_write(TMP,0x01,0x81,1);
            read_at=now()+40u; waiting=true; /* TMP75B one-shot maximum is 35 ms. */
        }
        if (waiting && (int32_t)(now()-read_at)>=0) {
            uint16_t raw;
            if (mon_trigger && read_monitor(&r)) r.flags|=MON_VALID;
            if (tmp_trigger && sensor_read16(TMP,0,&raw)) {
                r.centi_c=temperature_centi(raw); r.flags|=TEMP_VALID;
            }
            publish(&r); waiting=false;
        }
    }
}
