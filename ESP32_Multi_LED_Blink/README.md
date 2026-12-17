# Project Structure -:
  ```
  ESP32_Multi_LED_Blink
  |
  |--docs/
  |      |--photos
  |      |--video
  |--main/
  |      |--CMakeLists.txt
  |      |--esp32_led_blink_08_12_26.c
  |--CMakeLists.txt
  |--README.md
  ```
  

# A.	 Project Overview – 

## 1.	Project Title –:
      Multi-LED Blinking

## 2.	Problem Statement –:
      To blink 3 different LEDs through the ESP32 microcontroller.

## 3.	Problem Definition –:
      To control the sequence of LED blinking through ESP-IDF code.

## 4.	Use Cases –:
      Demonstrating the health of the equipments.

## 5.	Requirements –:

      i)	Functional – Toggle the GPIO pins of the microcontroller.

      ii)	Non-Functional – To control the delay of each LED’s blinking.

      iii)	Constraints – Using only ESP-IDF.

## 6.	Scope -:  

      i)	Implemented – Successfully demonstrated Multi-LED blinking.
      
      ii)	Incomplete – Using polling-based CPU-blocking vTaskDelay function.
      
      iii)	Future work – Adding interrupt-driven blinking after detecting a signal from a sensor, adding button-based blinking, controlling the pace and sequence of blinking.

---

# B.	 Hardware Documentation – 

## 1.	Wiring and Pin Mapping –: 

  | Component	    | Interface	   | Pin Number |
  |---------------|--------------|------------|
  | Red LED	      |  GPIO	       |   4        |
  | Blue LED	    |  GPIO	       |   5        |
  | Green LED     |  GPIO	       |   18       |
       

<img width="1200" height="1600" alt="WhatsApp Image 2026-12-08 at 16 16 07" src="https://github.com/user-attachments/assets/57b3bc62-f665-4ba9-b9fb-7f897af63bf7" />

The input voltage of the ESP32 is 5V via the USB, which is stepped down to 3.3V by the board.

## 2.	Block Diagram –: 

<img width="402" height="272" alt="ESP32_LED_Blink_Block_Diagram" src="https://github.com/user-attachments/assets/9efa5b84-e428-470d-aadb-b8d4897af780" />

---

# C.	 Software Documentation – 

## 1.	Language –: 
      C

## 2.	Architecture –:

<img width="642" height="972" alt="ESP32_LED_Blinking_Software_Architecture" src="https://github.com/user-attachments/assets/b4e336eb-b3a5-4cca-8123-a1d4349b3008" />


      
      The code uses 4 libraries – 
      i)	stdio for input & output
      ii)	FreeRTOS to enable the RTOS’ functioning
      iii)	freertos task to handle the delay function
      iv)	gpio driver to handle microcontroller’s input and output.
      
      Three constants are defined for the 3 pin numbers of the LEDs.
      
      The code execution starts from the app_main function. 
      
      We set the direction of the three 3 pins as output.
      
      We use a level variable to toggle its value.
      
      An infinite while loop is used. We first toggle the level variable and then set the gpio level to the same value as the level variable. We then use the delay function to delay for 500ms, 1000ms and 1500ms         respectively.
      
      The program returns a 0 if it executes successfully.
      

## 3.	Terminal – 

 <img width="853" height="460" alt="ESP32_LED_Blinking_Terminal" src="https://github.com/user-attachments/assets/b2663031-f305-4237-bc4a-32662b7fee35" />

---

# D.	 Compiler and Toolchain –

      1.	Compiler – GCC
      2.	Toolchain – ESP-IDF
      3.	CMake

---

# E.	 Build and Run – 

      To build, flash and monitor the project, run the command – idf.py -p COM4 flash monitor.
      (Replace the COM number with your ESP’s port number).

---

# F.	 References – 

      1.	Espressif’s Official Documentation
      2.	ESP32 Datasheet
      3.	Google
