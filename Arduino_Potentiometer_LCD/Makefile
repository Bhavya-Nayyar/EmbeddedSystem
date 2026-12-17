MCU = atmega328p
F_CPU = 16000000UL
PORT = COM6
BAUD = 115200

TARGET = arduino_potentiometer_14_12_26

CC = avr-gcc
OBJCOPY = avr-objcopy
AVRDUDE = avrdude

CFLAGS = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -Os -Wall -Wextra

SRC = $(TARGET).c \
      lib/hd44780pcf8574.c \
      lib/twi.c

all:
	$(CC) $(CFLAGS) -Ilib $(SRC) -o $(TARGET).elf
	$(OBJCOPY) -O ihex -R .eeprom $(TARGET).elf $(TARGET).hex

flash: all
	$(AVRDUDE) -p m328p -c arduino -P $(PORT) -b $(BAUD) -U flash:w:$(TARGET).hex:i

clean:
	rm -f $(TARGET).elf $(TARGET).hex

.PHONY: all flash clean
