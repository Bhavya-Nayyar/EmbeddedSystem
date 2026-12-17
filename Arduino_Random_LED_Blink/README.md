# Project Structure -
```
  Arduino_Random_LED_Blink
  |--docs/
  |--    |-- photos/
  |--    |-- video/
  |--Makefile
  |--arduino_random_led_blink_09_12_26.c
```

---

# A.	Project Overview –

## 1.	Project Title –: 
      Random LED Blinking

## 2.	Problem Statement -: 
      To blink 3 different LEDs randomly via the Arduino Uno R3 microcontroller.

## 3.	Problem Definition -:
      To control the sequence of blinking through bare metal code without Arduino’s abstraction.

## 4.	Use Cases –:
      To generate randomised patterns in a game.

## 5.	Requirements –: 

      i)	Functional – Toggle the GPIO pins of the microcontroller.
      
      ii)	Non-Functional – To control the delay of each LED’s blinking.
      
      iii)	Constraints – No Arduino library, Bare metal code, Creating a Makefile.

## 6.	Scope –:

      i)	Implemented – Successfully demonstrated the Random LED blinking.
      
      ii)	Incomplete – Using polling-based CPU-blocking delay function.
      
      iii)	Future work – Adding interrupt-driven blinking, button-controlled blinking, using custom-built random function instead of srand() and rand().

---

# B.	Hardware Documentation – 

## 1.	Wiring and Pin Mapping –: 

   | Component 	 |    Interface	 | Pin Number |
   | ------------|---------------|------------|
   |   Red LED	 |      GPIO	   |   D8 / PB0  |
   |   Blue LED	 |      GPIO	    |  D7 / P07  |
   |   Green LED  |	       GPIO	   |   D6 / PD6 |
   
 
<img width="1200" height="1600" alt="WhatsApp Image 2026-12-10 at 07 28 21" src="https://github.com/user-attachments/assets/b9d99761-ff65-40a4-905f-b808680a7db3" />

 	 
The input voltage is 5V DC via the USB port. The resistor used is 220 ohms resistor. The LEDs used have a forward between 1.8V and 3.3V.

## 2.	Block Diagram – 


<img width="482" height="307" alt="Random LED Blinking Arduino Block Diagram" src="https://github.com/user-attachments/assets/3b813a84-cf06-48f1-92d7-b656388dd385" />

---          

# C.	 Software Documentation – 

## 1.	Language – C

## 2.	Architecture –: 

<img width="397" height="932" alt="Arduino Random LED Blinking Software Architecture" src="https://github.com/user-attachments/assets/6953dec6-2c47-4e1d-a97f-63d60e1a208e" />

      We use 4 libraries – 
      i)	stdio – For input & output
      ii)	avr/io – For bare metal avr code
      iii)	util/delay – For delay function
      iv)	time – For srand and rand functions.
      
      We define constants for LED pin number and CPU clock cycle.
      
      We create a random function to generate a random number between 1 and 3.
      
      We then enter the main function and make the data direction registers as output for all 3 LEDs.
      
      Then we seed the srand function with time.
      
      Then we enter a while loop and select the 3 LEDs based on the random number and make the voltage of those pins connected to the LEDs as high or low.
      
      We return 0 if the code executes successfully.

---

# D.	 Compiler and Toolchain – 

      1.	GCC Compiler
      2.	Makefile

---

# E.	Build and Run – 

      To build the project from the Makefile, run the command – make.
      To upload the code on the microcontroller, run the command – make upload.
      To delete the generated hex and bin files, run the command – make clean.

---

# F.	 References – 

      1.	Arduino Uno R3 Pinout
      2.	ATmega328P Datasheet
      3.	Google
