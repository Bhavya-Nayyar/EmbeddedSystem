# Project Structure -

```
  ESP32_Stopwatch_Timer
  |--docs
  |--    |--photos/
  |--    |--video/
  |--main/
  |--    |--CMakeLists.txt
  |--    |--idf_component.yml
  |--    |--ESP32_Stopwatch_Timer.c
  |--managed_components/
  |--.gitignore
  |--CMakeLists.txt
  |--dependencies.lock
```

# A.	Project Overview – 

## 1.	Project Title –:
      Multi-Mode Stopwatch & Timer

## 2.	Problem Statement –:
      Implement a button-controlled stopwatch and countdown timer with a 16x2 LCD display, through the ESP32 microcontroller.

## 3.	Problem Definition –:
      Control mode selection, start/stop/reset operations and the live display of elapsed or remaining time through ESP-IDF code, using non-blocking timing and an I2C-driven LCD.

## 4.	Use Cases –:
      Lab/workshop timing, workout interval counting, cooking or experiment timers, and demonstrating accurate, non-blocking timekeeping on embedded hardware.

## 5.	Requirements –:

      i)	Functional – Read 6 debounced push buttons, drive 2 status LEDs and a buzzer, and display live MM:SS values on a 16x2 I2C LCD.
      
      ii)	Non-Functional – Timing must stay accurate using esp_timer_get_time() rather than counting loop iterations, and button presses must be debounced for 25 ms to avoid false triggers.
      
      iii)	Constraints – Using only ESP-IDF, FreeRTOS and the i2c_master driver (no Arduino libraries); the LCD is limited to 16 characters per line.

## 6.	Scope -: 

      i)	Implemented – Mode selection (stopwatch/timer), start/stop/reset control, live MM:SS display, LED status indication and buzzer feedback on button presses.
      ii)	Incomplete – Timer duration is fixed at compile time (60 s), and all buttons are read by polling (100 ms loop) rather than by interrupts.
      iii)	Future work – Making the timer duration configurable via the buttons, moving button reads to GPIO interrupts, adding an audible countdown alert in the final seconds, and persisting the last-used mode in NVS across reboots.

---

# B.	Hardware Documentation – 

## 1.	Wiring and Pin Mapping – 

| Component	   |  Interface	 |   Pin Number |
|-------------|-------------|--------------|
| LCD SDA (HD44780, I2C, 0x27) | I2C | GPIO 25 |
| LCD SCL (HD44780, I2C, 0x27) | I2C | GPIO 26 |
| Blue LED (running indicator) | GPIO (output) | GPIO 4 |
| Red LED (idle indicator) | GPIO (output) | GPIO 5 |
| Buzzer | GPIO (output) | GPIO 18 |
| Pink button (select Stopwatch mode) | GPIO (input, pull-up) | GPIO 19 |
| Yellow button (select Timer mode) | GPIO (input, pull-up) | GPIO 21 |
| Red button 1 (Start) | GPIO (input, pull-up) | GPIO 22 |
| Red button 2 (Stop) | GPIO (input, pull-up) | GPIO 27 |
| Red button 3 (Reset) | GPIO (input, pull-up) | GPIO 33 |
| Red button 4 (Exit to default screen) | GPIO (input, pull-up) | GPIO 32 |


<img width="1200" height="1600" alt="WhatsApp Image 2026-12-21 at 10 28 55" src="https://github.com/user-attachments/assets/495836ae-be0e-413e-8824-340fcf979e02" />


The input voltage of the ESP32 is 5V via the USB, which is stepped down to 3.3V by the board. The LCD communicates over I2C (address 0x27; some clone backpacks use 0x3F) and relies on the board's internal pull-ups on the SDA/SCL lines. All six buttons use internally pulled-up inputs, so each reads LOW when pressed.

## 2.	Block Diagram –: 


<img width="576" height="131" alt="ESP32_Stopwatch_Timer" src="https://github.com/user-attachments/assets/2c4dee76-6a63-4aad-ac13-b82739454f1e" />


---

# C.	Software Documentation – 

## 1.	Language – C

## 2.	Architecture –:


<img width="434" height="768" alt="ESP32_Stopwatch_Timer" src="https://github.com/user-attachments/assets/0d8dbbed-bb31-40c8-9dda-aee9e3c64f39" />


      
      The code uses these libraries and components -
      i)	stdio, stdint, stdbool and string for input/output, fixed-width types, booleans and string formatting (snprintf)
      ii)	FreeRTOS (task) to enable the RTOS, and vTaskDelay for the main loop's timing
      iii)	esp_timer for microsecond-resolution, non-blocking elapsed-time measurement via esp_timer_get_time()
      iv)	gpio driver for the LEDs, buzzer and buttons
      v)	i2c_master driver for the LCD bus
      vi)	hd44780 component for the LCD
      
      Pin numbers, the LCD I2C address and the three operating modes (default, stopwatch, timer) are defined as constants, alongside static state variables for the current mode, the running flag, the start timestamp, the elapsed time, the remaining time, and each button's previous debounced state.
      
      The code execution starts from the app_main function.
      
      Initialisation order: GPIO (LEDs and buzzer as outputs, the six buttons as inputs with internal pull-ups via gpio_init_all), then the I2C bus and LCD registration (i2c_init), and finally the LCD driver with its backlight and the default "Select a mode" screen (lcd_init_all).
      
      The infinite while loop repeatedly calls check_buttons(), which debounces each button (button_pressed(), a 25 ms confirmation delay) and dispatches to select_mode(), start_operation(), stop_operation(), reset_operation(), or back to the default screen, each action confirmed with a short buzzer beep. The loop then calls stopwatch_display() or timer_display(), which derive the elapsed or remaining milliseconds from esp_timer_get_time() and the running flag, format them as MM:SS, and write them to the LCD, before a 100 ms vTaskDelay.
      In timer mode, the loop also auto-stops the countdown and switches the status LEDs back to idle once the remaining time reaches zero, showing "TIMER FINISHED".

## 3.	Terminal –

<img width="633" height="402" alt="ESP32_Stopwatch_Timer" src="https://github.com/user-attachments/assets/2beec88c-a533-4153-a3a1-e0acfab21bac" />

 
---

# D.	Compiler and Toolchain –

      1.	Compiler – GCC
      2.	Toolchain – ESP-IDF (plus the hd44780 managed component for the LCD driver)
      3.	CMake

---

# E.	Build and Run – 

      To build, flash and monitor the project, run the command – idf.py -p COM4 flash monitor.
      (Replace the COM number with your ESP's port number). Make sure the hd44780 component is present in the project's components/managed_components folder before the first build.

---

# F.	 References – 

      1.	Espressif's Official Documentation
      2.	ESP32 Datasheet and HD44780 LCD Controller Datasheet
      3.	Google
