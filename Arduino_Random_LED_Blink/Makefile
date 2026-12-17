MCU = atmega328p
F_CPU = 16000000UL
PORT = COM6

CC = avr-gcc
OBJCOPY = avr-objcopy
AVRDUDE = avrdude

all:
	$(CC) -mmcu=$(MCU) -DF_CPU=$(F_CPU) -Os -o main.elf main.c
	$(OBJCOPY) -O ihex -R .eeprom main.elf main.hex

flash: all
	$(AVRDUDE) -p m328p -c arduino -P $(PORT) -b 115200 -U flash:w:main.hex:i

clean:
	rm -f main.elf main.hex

.PHONY: all flash clean
