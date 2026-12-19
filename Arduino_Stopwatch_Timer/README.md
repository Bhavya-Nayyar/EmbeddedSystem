# Project Structure -

```
Arduino_Stopwatch_Timer
|
|__docs/
|      |
|      |__photos/
|      |
|      |__video/
|       
|__lib/
|
|__Makefile
|
|__README.md
|
|__arduino_stopwatch_17_12_26.c
```

# A.	Project Overview –

## 1.	Project Title –: 
      Stopwatch and Timer

## 2.	Problem Statement –: 
      To implement a stopwatch and countdown timer on the ATmega328P (Arduino Uno R3), controlled by six push buttons, with the elapsed or remaining time shown on a 16x2 I2C LCD, the run/stop state shown on two LEDs, and        every user action confirmed by a buzzer.

## 3.	Problem Definition –: 
      To configure GPIO, the Timer1 peripheral and an I2C LCD through bare metal code without Arduino’s abstraction, and to debounce six independent push buttons in software against a 1 ms hardware timer tick, without           using blocking delay loops for timekeeping.

## 4.	Use Cases –: 
      A kitchen or lab countdown timer, a stopwatch for exercise or experiments, and a presentation or exam timer that signals time-up with an audible alert.

## 5.	Requirements –: 

      i)	Functional – Provide a stopwatch mode (counts up) and a timer mode (counts down from a fixed 60 s preset); start, stop and reset the active mode; switch between modes and return to a default screen; show the           mode and elapsed/remaining time as HH:MM:SS on the LCD, with “DONE” shown when the timer reaches zero; light the blue LED while running and the red LED while stopped; and beep 1, 2 or 3 times to confirm start, stop        and reset respectively.
      
      ii)	Non-Functional – Debounce all six buttons (30 ms) without blocking the main loop, derive all timekeeping from a 1 ms Timer1 interrupt rather than delay loops, redraw the LCD only when the displayed second, run         state or mode actually changes, and keep the buzzer feedback non-blocking so it never stalls button polling.
      
      iii)	Constraints – No Arduino library, bare metal register-level code, creating a Makefile, use of an external HD44780 + PCF8574 LCD library.

## 6.	Scope –:

      i)	Implemented – Interrupt-driven 1 ms system tick, interrupt-based stopwatch/timer counting, debounced 6-button input, a non-blocking buzzer feedback sequence, two-LED run/stop indication, a rotating 3-page              default help screen and a live time/mode LCD view.
      
      ii)	Incomplete – No UART or other serial output of the time; no EEPROM save of elapsed or remaining time across a power loss; the 60 s timer preset is fixed at compile time with no in-use adjustment; and the LCD is        fully cleared and redrawn on every update rather than only the changed characters, which causes a brief blank flash each second.
      
      iii)	Future work – Adjustable timer presets (set via a button combination or a potentiometer), EEPROM persistence of the last elapsed/remaining time, partial LCD updates instead of a full clear on every refresh, an       audible tick each second, and a low-power idle mode when the display returns to the default screen.

---

# B.	Hardware Documentation – 

## 1.	Wiring and Pin Mapping –:  

|Component |	Interface	| Pin Number |
|----------|------------|-------------|
|Blue LED (running indicator)|	GPIO output	|D2 / PD2|
|Red LED (stopped indicator)	 |GPIO output|	D4 / PD4|
|Pink button (select stopwatch)	|GPIO input (pull-up)|	D7 / PD7|
|Yellow button (select timer)	|GPIO input (pull-up)|	D8 / PB0|
|Red button 1 (start)|	GPIO input (pull-up)	|D10 / PB2|
|Red button 2 (stop)	|GPIO input (pull-up)	|D6 / PD6|
|Red button 3 (reset)|	GPIO input (pull-up)|	D5 / PD5|
|Red button 4 (return to default)|	GPIO input (pull-up)	|D3 / PD3|
|Buzzer	|GPIO output	|D9 / PB1|
|16x2 LCD (PCF8574)	|I2C (TWI)	|A4 (SDA) / A5 (SCL)|

<img width="1200" height="1600" alt="WhatsApp Image 2026-12-19 at 09 58 12" src="https://github.com/user-attachments/assets/b1bcff50-cf23-4fa3-9cf2-facc2bf47584" />

The board is powered at 5V DC via the USB port. All six push buttons connect their pins to GND and use the microcontroller’s internal pull-up resistors, so a pressed button reads low; each is debounced in software with a 30 ms stability window. Both LEDs are connected through current-limiting resistors and reflect the run/stop state rather than any analogue reading. The LCD is a 16x2 HD44780 display driven through a PCF8574 I2C backpack, and the buzzer is switched directly by PB1 under non-blocking timer control. The photograph below is replaced here by an equivalent wiring schematic, since this build was not physically photographed.

## 2.	Block Diagram –: 

 <img width="1210" height="605" alt="Stopwatch_Timer Block Diagram" src="https://github.com/user-attachments/assets/d6c0244f-f5e6-4cdf-8917-9aff49bf8afb" />

---

# C.	 Software Documentation – 

## 1.	Language –: 
      C

## 2.	Architecture –: 

<img width="819" height="2115" alt="Stopwatch_Timer_Software_Architecture" src="https://github.com/user-attachments/assets/21c900b1-ccbb-4071-b6b3-f5bc2a212d06" />

      We use 7 libraries – 
      i)	avr/io – For bare metal AVR register access
      ii)	avr/interrupt – For the ISR() macro and sei()/cli() intrinsics
      iii)	util/atomic – For the ATOMIC_BLOCK macro guarding shared variables
      iv)	util/delay – For short startup delays
      v)	stdint – For fixed-width integer types
      vi)	stdio – For snprintf, used to format the HH:MM:SS string
      vii)	lib/hd44780pcf8574 – For driving the HD44780 LCD through the PCF8574 I2C expander
      
      We define constants for the CPU clock (16 MHz), the LCD I2C address, every LED, button and buzzer pin, the 30 ms debounce time, the 60000 ms (60 s) timer preset and the stopwatch/timer and default/active screen mode       values.
      
      We configure Timer1 in CTC mode with OCR1A = 249 and a /64 prescaler, which fires the compare-match interrupt every 1 ms; the ISR increments a millisecond counter and, while running, counts the stopwatch up or the         timer down and stops it automatically at zero.
      
      We define a Button structure (raw state, debounced stable state, last change time) and a button_update() helper that time-stamps every raw change and only accepts a new stable state once it has held steady for 30          ms, reporting a press on the falling edge. The same structure and helper debounce all six buttons identically.
      
      We write a non-blocking buzzer driver (buzzer_start()/buzzer_update()) that toggles the buzzer pin every 100 ms for a requested number of beeps without blocking the main loop, and two LCD views: a rotating 3-page          default/help view shown when idle, and an active view that prints the current mode and the time as HH:MM:SS, adding “DONE” once an expired timer has stopped.
      
      We enter the main function, make the two LED pins and the buzzer pin outputs, make all six button pins inputs with pull-ups, initialise the button debounce state from the current pin readings, initialise the LCD,          show the default view and start Timer1 (which enables global interrupts).
      
      Then we enter an infinite while loop that, on every pass, checks all six buttons, updates the two LEDs from the current run state and services the non-blocking buzzer sequence.
      
      The pink and yellow buttons select the stopwatch and timer modes respectively (switching to the active screen and resetting the run state); the four red buttons start, stop, reset and return to the default screen.         Each handler sets a flag so the LCD is redrawn only on the next pass rather than from inside the interrupt.
      
      The blue LED is lit and the red LED cleared while a mode is running, and the reverse while it is stopped, so the pair always shows the current run state at a glance. The buzzer beeps once for start or mode                 selection, twice for stop, and three times for reset, with every beep sequence handled without blocking.
      
      On the default screen the three help pages rotate automatically every 2 seconds; on the active screen the LCD is redrawn only when the displayed second, the run state or the mode actually changes, which keeps the          display stable and avoids unnecessary I2C traffic.
      
      The infinite loop never exits, so the return 0 at the end of main is never reached.

---

# D.	 Compiler and Toolchain – 

      1.	GCC Compiler (avr-gcc)
      2.	Makefile (with avrdude for uploading)

---

# E.	Build and Run – 

      To build the project from the Makefile, run the command – make.
      To upload the code on the microcontroller, run the command – make flash.
      To delete the generated hex and bin files, run the command – make clean.

---

# F.	 References – 

      1.	Arduino Uno R3 Pinout
      2.	ATmega328P Datasheet (16-bit Timer1/Counter1 and I/O ports chapters)
      3.	HD44780 LCD Controller Datasheet
      4.	PCF8574 I/O Expander Datasheet


