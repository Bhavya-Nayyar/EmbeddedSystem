MCU = atmega328p
F_CPU = 16000000UL
PORT = COM6
BAUD = 115200

all:
	avr-gcc -Os -DF_CPU=$(F_CPU) -mmcu=$(MCU) arduino_led_blink_07_12_26.c -o arduino_led_blink_07_12_26.elf
	avr-objcopy -O ihex -R .eeprom arduino_led_blink_07_12_26.elf arduino_led_blink_07_12_26.hex

upload:
	avrdude -F -V -c arduino -p $(MCU) -P $(PORT) -b $(BAUD) -U flash:w:arduino_led_blink_07_12_26.hex:i

clean:
	rm -f arduino_led_blink_07_12_26.elf arduino_led_blink_07_12_26.hex
