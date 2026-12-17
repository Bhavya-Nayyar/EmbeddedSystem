# Project Structure

```
Arduino_Potentiometer_LCD
|--docs/
|--    |--photos/
|--    |--video/
|--lib/
|--Makefile
|--arduino_potentiometer_14_12_26.c

```

# A.	Project Overview –

## 1.	Project Title –:
      Potentiometer ADC Monitor

## 2.	Problem Statement –:
      To read the analog voltage of a potentiometer using the ADC of the ATmega328P (Arduino Uno R3) and indicate its level through 3 LEDs, a buzzer, a 16x2 I2C LCD and serial output.

## 3.	Problem Definition –:
      To configure the ADC, UART, GPIO and I2C LCD through bare metal code without Arduino’s abstraction, and to switch between display views using two push buttons.

## 4.	Use Cases –:
      Analog level monitoring with threshold alerts, such as a volume level indicator, a sensor threshold alarm or a knob-controlled game input.

## 5.	Requirements –: 

      i)	Functional – Sample the potentiometer on ADC0, show the value on the LCD, switch the LEDs on at 200, 450 and 700, beep 1, 2 or 3 times when each threshold is crossed upwards, and send the value over UART at 9600 baud.
      
      ii)	Non-Functional – Reduce noise by averaging 16 samples, debounce the buttons (30 ms), refresh the LCD number only when it changes by more than 2 counts, and keep a 100 ms loop period.
      
      iii)	Constraints – No Arduino library, Bare metal code, Creating a Makefile, use of an external HD44780 + PCF8574 LCD library.

## 6.	Scope –:

      i)	Implemented – ADC sampling with averaging, three threshold LEDs, threshold buzzer alerts, UART output and a button-controlled 16x2 LCD with default, threshold and ADC views.
      
      ii)	Incomplete – Using polling-based CPU-blocking delays (ADC averaging, debounce, button release wait and buzzer beeps); the LCD number is not redrawn when returning to ADC view if the value has not changed.
      
      iii)	Future work – Adding timer/interrupt-driven sampling, a non-blocking buzzer, a button to return to the default view, and showing the raw 0–1023 ADC value instead of the 0–700 scaled value.

---

# B.	Hardware Documentation – 

## 1.	Wiring and Pin Mapping –: 

| Component	| Interface	| Pin Number |
|-----------|-----------|------------|
| Red LED	  | GPIO output |	D2 / PD2  |
| Blue LED	| GPIO output	| D4 / PD4  |
| Green LED	| GPIO output	| D7 / PD7 |
| Pink button |	GPIO input (pull-up) |	D3 / PD3 |
| Yellow button |	GPIO input (pull-up) |	D5 / PD5 |
| Buzzer	| GPIO output |	D9 / PB1 |
| Potentiometer	| ADC	| A0 / PC0 |
| 16x2 LCD (PCF8574) |	I2C (TWI) |	A4 (SDA) / A5 (SCL) |
| Serial monitor |	UART TX	| D1 / PD1 |


 <img width="1200" height="1600" alt="WhatsApp Image 2026-12-14 at 08 51 32" src="https://github.com/user-attachments/assets/360a32f1-4a21-48f2-93b1-4d1f9b1eb7c5" />

    The input voltage is 5V DC via the USB port. The potentiometer is connected between 5V and GND with its wiper on A0, so the ADC reference is AVcc (5V). The two push buttons connect their pins to GND and use the internal pull-up resistors, so a pressed button reads low. Each LED is connected through a current-limiting resistor. The LCD is a 16x2 HD44780 display with a PCF8574 I2C backpack, and the buzzer is switched directly by PB1.

## 2.	Block Diagram –: 

 
 <img width="528" height="243" alt="Arduino Potentiometer LCD Block Diagram 2" src="https://github.com/user-attachments/assets/07051f44-84f2-4b3d-a869-bde2e6837977" />

---

# C.	 Software Documentation – 

## 1.	Language – C

## 2.	Architecture –: 


<img width="374" height="704" alt="Arduino Potentiometer LCD Software Architecture 2" src="https://github.com/user-attachments/assets/d52e58c8-80c1-4e6d-a0cd-1b2587121ef6" />
 
      We use 4 libraries – 
      i)	avr/io – For bare metal avr register access
      ii)	util/delay – For delay function
      iii)	stdint – For fixed-width integer types
      iv)	lib/hd44780pcf8574 – For driving the HD44780 LCD through the PCF8574 I2C expander
      
      We define constants for the CPU clock (16 MHz), LED, button and buzzer pins, the three thresholds (200, 450 and 700), the display modes and the LCD block character.
      
      We initialise the UART at 9600 baud (transmit only, 8 data bits, no parity, 1 stop bit) and write helper functions to send a character and to print a 16-bit number.
      
      We initialise the ADC with the AVcc reference, the digital input buffer of ADC0 disabled and a prescaler of 128, and write functions to read a channel and to average 16 readings taken 2 ms apart.
      
      We write three LCD views: a default title view, a threshold view and an ADC view that shows the value and a block for every threshold that has been reached.
      
      We enter the main function, make the LED pins and the buzzer pin outputs, make the two button pins inputs with pull-ups, initialise the LCD and show the default view.
      
      Then we enter a while loop that reads the averaged ADC value and scales it from 0–1023 to 0–700.
      
      We check the buttons with a 30 ms debounce: the pink button selects the threshold view and the yellow button selects the ADC view. The LCD is redrawn only when the mode changes.
      
      The LEDs are cleared and then turned on cumulatively at 200 (red), 450 (blue) and 700 (green). The buzzer beeps 1, 2 or 3 times only when the value rises across the corresponding threshold.
      
      Finally we send the value over UART followed by a carriage return and a new line, and wait 100 ms before the next iteration.
      
      The infinite loop never exits, so the return 0 at the end of main is never reached.

---

# D.	 Compiler and Toolchain – 

      1.	GCC Compiler (avr-gcc)
      2.	Makefile (with avrdude for uploading)

---

# E.	Build and Run – 

      To build the project from the Makefile, run the command – make.
      To upload the code on the microcontroller, run the command – make upload.
      To delete the generated hex and bin files, run the command – make clean.

---

# F.	 References – 

      1.	Arduino Uno R3 Pinout
      2.	ATmega328P Datasheet (ADC, USART and I/O ports chapters)
      3.	HD44780 LCD Controller Datasheet
      4.	PCF8574 I/O Expander Datasheet
