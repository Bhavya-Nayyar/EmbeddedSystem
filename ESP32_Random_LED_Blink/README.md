<img width="853" height="460" alt="ESP32_LED_Blinking_Terminal" src="https://github.com/user-attachments/assets/3e9c1d98-26e2-4e91-a928-fd1818702a9a" /># Project Structure -

```
  ESP32_Random_LED_Blink
  |--docs
  |--    |--photos/
  |--    |--video/
  |--main/
  |--    |--CMakeLists.txt
  |--    |--Random_LED_Blink.c
  |--.gitignore
  |--CMakeLists.txt
```

---

# A.	Project Overview – 

## 1.	Project Title –:
      Random LED Blinking

## 2.	Problem Statement –:
      To blink 3 different LEDs randomly through the ESP32 microcontroller.

## 3.	Problem Definition –:
      To control the sequence of LED blinking through ESP-IDF code.

## 4.	Use Cases –:
      Generating random patterns in games.

## 5.	Requirements –

      i)	Functional – Toggle the GPIO pins of the microcontroller.
      
      ii)	Non-Functional – To control the delay of each LED’s blinking.
      
      iii)	Constraints – Using only ESP-IDF.

## 6.	Scope -:  

      i)	Implemented – Successfully demonstrated Multi-LED blinking.
      ii)	Incomplete – Using polling-based CPU-blocking vTaskDelay function.
      iii)	Future work – Adding interrupt-driven blinking after detecting a signal from a sensor, adding button-based blinking, controlling the pace and sequence of blinking.

---

# B.	Hardware Documentation – 

## 1.	Wiring and Pin Mapping –: 

    | Component	 |    Interface	 |   Pin Number  |
    |------------|---------------|--------------| 
    | Red LED	   |   GPIO	       |   4          |
    | Blue LED	 |     GPIO	     |     5        |
    | Green LED  |     GPIO	     |     18        |


<img width="1200" height="1600" alt="WhatsApp Image 2026-12-10 at 11 02 22" src="https://github.com/user-attachments/assets/90436ed6-951d-42ab-b96f-5bb7cee96302" />


The input voltage of the ESP32 is 5V via the USB, which is stepped down to 3.3V by the board.

## 2.	Block Diagram –: 


 <img width="402" height="272" alt="ESP32_Random_LED_Blink" src="https://github.com/user-attachments/assets/df084e9b-c194-456b-9c6b-a4dd00aecba7" />

---

# C.	Software Documentation – 

## 1.	Language – C

## 2.	Architecture –:


<img width="397" height="932" alt="ESP32_Random_LED_Blinking_Software_Architecture" src="https://github.com/user-attachments/assets/34e159e8-0a90-4830-b48e-d952ea2bb076" />


      The code uses 4 libraries – 
      i)	stdio for input & output
      ii)	FreeRTOS to enable the RTOS’ functioning
      iii)	freertos task to handle the delay function
      iv)	gpio driver to handle microcontroller’s input and output.
      
      Three constants are defined for the 3 pin numbers of the LEDs.
      
      We create a random function to generate random numbers between 1 and 3.
      
      The code execution starts from the app_main function. 
      
      We set the direction of the three 3 pins as output.
      
      An infinite while loop is used. We set the level of the GPIO pin connected to the respective LEDs as high if the respective random number is generated as a choice.


## 3.	Terminal – 

 <img width="853" height="460" alt="ESP32_LED_Blinking_Terminal" src="https://github.com/user-attachments/assets/56348609-a208-4db7-a129-ceb8e12af5d3" />

---

# D.	Compiler and Toolchain –

      1.	Compiler – GCC
      2.	Toolchain – ESP-IDF
      3.	CMake

---

# E.	Build and Run – 

      To build, flash and monitor the project, run the command – idf.py -p COM4 flash monitor.
      (Replace the COM number with your ESP’s port number).

---

# F.	 References – 

      1.	Espressif’s Official Documentation
      2.	ESP32 Datasheet
      3.	Google







