# make            build snowflake.hex
# make flash      program over UPDI (default: a USB-serial adapter with a resistor or diode, "SerialUPDI")
# If your avr-gcc does not know the ATtiny1616, point DFP at an unpacked Microchip ATtiny_DFP pack.
CC      = avr-gcc
MCU     = attiny1616
DFP    ?=
PORT   ?= /dev/ttyUSB0
CFLAGS  = -mmcu=$(MCU) -Os -std=gnu11 -Wall -Wextra -ffunction-sections -fdata-sections $(if $(DFP),-B $(DFP)/gcc/dev/$(MCU) -I $(DFP)/include)
SRC     = main.c scan.c anim.c
snowflake.hex: snowflake.elf
	avr-objcopy -O ihex -R .eeprom -R .fuse $< $@
snowflake.elf: $(SRC) board.h scan.h anim.h
	$(CC) $(CFLAGS) $(EXTRA) -Wl,--gc-sections $(SRC) -o $@
	avr-size $@
flash: snowflake.hex
	avrdude -c serialupdi -P $(PORT) -p t1616 -U flash:w:$<:i
clean:
	rm -f snowflake.elf snowflake.hex
.PHONY: flash clean
