# Telemetry firmware and flight-computer interface

U5 is an ATmega328P-AU running from the external 8.000 MHz oscillator on XTAL1. An always-on 1 ms Timer1 interrupt schedules a new measurement epoch every 100 ticks. Each epoch triggers all three INA3221 channels and a TMP75B one-shot. After 40 ms, the code checks conversion-ready, reads the sensors and publishes a CRC-protected 30-byte frame. Each external bus latches its own copy when a read starts, so a frame remains coherent if a new sample arrives mid-transfer. The watchdog resets a stuck main loop. Both sensor transfers have bounded clock-stretch waits and the private bus receives a recovery sequence each epoch.

## Build and flash

Use avr-gcc with avr-libc, GNU make, avr-objcopy and an ISP programmer that supports 3.3 V. The included HEX was compiled with avr-gcc 7.3.0. It contains program flash only. From the firmware directory run the following to rebuild.

~~~sh
make -B
~~~

Power the board from J1 and confirm both output rails. Connect the programmer to J5 and reference its logic to pin 2. Disable any programmer target-power output. Release the flight computer's SPI signals while programming. A factory-clocked AVR can use a slow ISP clock initially.

| J5 pin | Function | J5 pin | Function |
|---:|---|---:|---|
| 1 | MISO | 2 | 3.3 V target reference |
| 3 | SCK | 4 | MOSI |
| 5 | RESET_N | 6 | GND |

For a USBasp and AVRDUDE, read the signature (ATmega328P is 1E 95 0F) and current fuse values first. Verify Y1 pin 3 is oscillating at 8 MHz before selecting the external-clock fuse. Adjust the programmer name for your equipment.

~~~sh
avrdude -c usbasp -p m328p -B 10 -U lfuse:r:-:h -U hfuse:r:-:h -U efuse:r:-:h
avrdude -c usbasp -p m328p -B 10 -U flash:w:pdu.hex:i -U flash:v:pdu.hex:i
avrdude -c usbasp -p m328p -B 10 -U hfuse:w:0xD9:m -U efuse:w:0xFD:m -U lfuse:w:0xE0:m
~~~

LFUSE E0 selects an external clock on XTAL1 and disables CKDIV8. HFUSE D9 enables serial programming, retains RESET and starts in the application section. EFUSE FD selects 2.7 V brownout (significant low bits 101). Power-cycle and check the 100 ms timestamp interval. [ATmega328P clock and fuse tables](https://ww1.microchip.com/downloads/en/DeviceDoc/ATmega48A-PA-88A-PA-168A-PA-328-P-DS-DS40002061A.pdf)

## J4 host electrical interface

| Pin | Signal | Use |
|---:|---|---|
| 1 | GND | Host reference |
| 2 | SDA | I²C open drain, local 4.7 kΩ pull-up to 3.3 V |
| 3 | SCL | I²C open drain, local 4.7 kΩ pull-up to 3.3 V |
| 4 | CS_N | SPI select, active low, local 10 kΩ pull-up |
| 5 | SCK | Host clock, idle low |
| 6 | MOSI | Flight computer to PDU |
| 7 | MISO | PDU to flight computer, tri-stated when deselected |
| 8 | GND | Second reference |

Use 3.3 V logic. The host must leave these lines unpowered/high-impedance whenever the PDU is off to avoid GPIO backfeed. Where a host already has I²C pull-ups, calculate their parallel value and check rise time against the harness capacitance; R35 and R36 are accessible. Sensor addresses 0x40 and 0x48 exist only on the private board bus.

**I²C** uses 7-bit target address 0x2A, direct read with no register pointer. Send START, address + read, receive 30 bytes, NACK the final byte, then STOP. The target may stretch SCL while preparing the frame. Reads past the end return FF. A new address-read starts at byte zero. The design rate is up to 100 kHz.

**SPI** uses mode 0, MSB first. Hold CS_N low through one uninterrupted 31-byte transfer. Send A5, ignore that first returned byte, then send 30 zero bytes to receive the frame. Keep CS_N high at least 100 µs between transactions. At the specified 4 kHz maximum continuous SCK, the 125 µs half-cycle permits the AVR to load each reply even with both buses active. The flight computer supplies the clock on both interfaces. Poll at 10 Hz and use the sequence field to reject duplicate or identify skipped samples.

## Wire format v1

All multibyte fields, including CRC, use little-endian byte order. The sensor ICs' own registers use big-endian transfers on the private bus.

| Byte offset | Type | Field |
|---:|---|---|
| 0–1 | two bytes | ASCII PD, 50 44 hex |
| 2 / 3 | u8 / u8 | Protocol version 1 / frame length 30 |
| 4–5 | u16 | Flags |
| 6–9 | u32 | Epoch sequence. First measurement is 1. |
| 10–13 | u32 | Milliseconds since reset when the epoch was triggered |
| 14–17 | u16, i16 | Protected input bus mV, array-path mA |
| 18–21 | u16, i16 | 5 V bus mV, current mA |
| 22–25 | u16, i16 | 3.3 V bus mV, current mA |
| 26–27 | i16 | Local PCB temperature in 0.01 °C |
| 28–29 | u16 | CRC-16/CCITT-FALSE of bytes 0–27, poly 1021 hex, init FFFF, no reflection or final XOR |

Flag bits 0 and 1 indicate valid electrical and temperature data respectively. Bits 2 and 3 flag a sampled 5 V or 3.3 V value outside the nominal ±2% window. Bit 4 reports a missed scheduling deadline. Bit 5 identifies the initial boot frame. Invalid groups use FFFF for voltage and 8000 hex for signed values. Inspect validity before applying limits. A sensor fault does not prevent the other sensor group from being published. Values can repeat when the physical measurement is steady. Sequence and timestamps wrap modulo 2³². A boot frame and restarted sequence indicate reset.

## Read and test

On a Linux flight-computer prototype install smbus2 for I²C or spidev for SPI. Use the applicable bus and chip select. Some SPI controllers impose a minimum SCK; verify the measured rate against the 4 kHz limit.

~~~sh
python3 tools/read_telemetry.py --i2c 1 --count 100
python3 tools/read_telemetry.py --spi 0.0 --count 100
python3 tools/read_telemetry.py --hex 5044011e03002a00000068100000e02e36018813a401e00c56018ffd273e
~~~

The supplied test vector decodes to sample 42 at 4200 ms. The three readings are 12000 mV/310 mA, 5000 mV/420 mA and 3296 mV/342 mA, with temperature −6.25 °C and both validity bits set. It is synthetic test data. The 10-bit onboard AVR ADC is unused. Host-native tests exercise fixed-point conversion and the end-to-end frame codec. Hardware timing and simultaneous bus service are covered by the bring-up procedure.
