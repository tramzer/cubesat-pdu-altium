#include <assert.h>
#include <stdio.h>
#include "frame.h"
int main(void) {
    assert(crc16((const uint8_t *)"123456789",9)==0x29b1);
    assert(current_ma(0x0008)==2 && current_ma(0xfff8)==-2);
    assert(current_ma(0x8000)==-8192 && current_ma(0x7ff8)==8190);
    assert(voltage_mv(0x138f)==5000 && voltage_mv(0x2ee0)==12000);
    assert(temperature_centi(0xfff0)==-6 && temperature_centi(0x1900)==2500);
    assert(temperature_centi(0x0020)==13 && temperature_centi(0xffe0)==-13);
    Reading r={.sample=42,.time_ms=4200,.flags=MON_VALID|TEMP_VALID,
        .mv={12000,5000,3296},.ma={310,420,342},.centi_c=-625};
    uint8_t frame[FRAME_BYTES];pack_frame(&r,frame);
    for (unsigned i=0;i<FRAME_BYTES;i++) printf("%02x",frame[i]);
    puts(""); return 0;
}
