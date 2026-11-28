MCU = atmega328p
CC = avr-gcc
CFLAGS = -mmcu=$(MCU) -DF_CPU=8000000UL -Os -std=gnu11 -Wall -Wextra -Werror -ffunction-sections -fdata-sections
all: pdu.hex
pdu.elf: main.c frame.c frame.h local_bus.c local_bus.h
	$(CC) $(CFLAGS) -Wl,--gc-sections -o $@ main.c frame.c local_bus.c
pdu.hex: pdu.elf
	avr-objcopy -O ihex -R .eeprom $< $@
	avr-size $<
clean:
	rm -f pdu.elf pdu.hex
.PHONY: all clean
