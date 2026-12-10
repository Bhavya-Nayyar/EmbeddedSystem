# Project Structure

<img width="162" height="162" alt="LED Blinking File Structure" src="https://github.com/user-attachments/assets/74c9b5f0-7748-4487-8239-7f4a5e1f54b3" />


# A.	 Project Overview – 

## 1.	Project Title – Multi-LED Blinking

## 2.	Problem Statement – To blink 3 different LEDs via the Arduino Uno R3 microcontroller.

## 3.	Problem Definition – To control the sequence of blinking through bare metal code without Arduino’s abstraction.

## 4.	Use Cases – Demonstrating the health of the equipments.

## 5.	Requirements –

i)	Functional – Toggle the GPIO pins of the microcontroller.

ii)	Non-Functional – To control the delay of each LED’s blinking.

iii)	Constraints – No Arduino library, Bare metal code, Creating a Makefile.

## 6.	Scope -  

i)	Implemented – Successfully demonstrated Multi-LED blinking.

ii)	Incomplete – Using polling-based CPU-blocking delay function.

iii)	Future work – Adding interrupt-driven blinking, button-controlled blinking, varying blinking sequence & speed, controlling blinking via a reading from an external sensor.

------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

# B.	 Hardware Documentation – 

## 1.	Wiring and Pin Mapping – 

   | Component	  | Interface	   | Pin Number |
   |--------------|--------------|----------- |
   |  Red LED	    |    GPIO	     |  D8 / PB0  | 
   |  Blue LED	  |    GPIO	     |  D7 / PD7  | 
   |  Green LED   |    GPIO	     |  D6 / PD6  |
   
 
 <img width="1200" height="1600" alt="WhatsApp Image 2026-12-08 at 08 08 58" src="https://github.com/user-attachments/assets/c9a41167-0786-4174-a6bc-22d1563ce1a0" />

 
The input voltage is 5V DC via the USB port. The resistor used is 220 ohms resistor. The LEDs used have a forward between 1.8V and 3.3V.


## 2.	Block Diagram – 

<img width="609" height="411" alt="LED Blinking Block Diagram" src="https://github.com/user-attachments/assets/5fed21ac-ae23-4263-93bd-4c8120f1b291" />

------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

# C.	 Software Documentation – 

## 1.	Language – C

## 2.	Architecture – 

 <img width="742" height="922" alt="LED Blinking Software Architecture" src="https://github.com/user-attachments/assets/426cc510-f034-4e44-a274-322d8bb14158" />


The code uses 3 libraries – 
i)	stdio – For input & output
ii)	avr/io – For bare metal C code 
iii)	util/delay – For delay function

Four constants are defined using the #define keyword. One for the CPU clock frequency and other three for the pin number to which the 3 LEDs are connected to the Arduino Uno.

The code starts from the int main function. 

We define the direction of the GPIO (General Purpose Input/Output) pins from the Data Direction Register or DDRx.

Then we enter an infinite while loop. Inside the loop, we change toggle the data written inside the port data register, which changes the physical voltage level in the microcontroller’s pins. We then add a delay function to control the duration for which we toggle the LEDs.

The main function returns a 0 if the code runs successfully.


## 3.	Terminal – 

<img width="805" height="358" alt="LED Blinking Terminal" src="https://github.com/user-attachments/assets/8f73d61e-8b72-4096-aeeb-17ff6f3434c3" />

------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

# D.	 Compiler and Toolchain –

## 1.	Compiler – GCC
## 2.	Makefile

------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

# E.	 Build and Run – 

To build the project from the Makefile, run the command – make.
To upload the code on the microcontroller, run the command – make upload.
To delete the generated hex and bin files, run the command – make clean.

------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

# F.	 References – 

## 1.	Arduino Uno R3 Pinout
## 2.	ATmega328P Datasheet
## 3.	Google

