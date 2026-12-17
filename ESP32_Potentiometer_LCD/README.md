# Project Structure -

```
  ESP32_Potentiometer_LCD
  |--docs
  |--    |--photos/
  |--    |--video/
  |--main/
  |--    |--CMakeLists.txt
  |--    |--idf_component.yml
  |--    |--pot_lcd.c
  |--    |--managed_components/
  |--.gitignore
  |--CMakeLists.txt
  |--dependencies.lock
```

# A.	Project Overview – 

## 1.	Project Title –:
      Potentiometer ADC Monitor

## 2.	Problem Statement –:
      Read a potentiometer on the ESP32 ADC, show the value on a 16x2 LCD, and indicate three thresholds with LEDs and a buzzer.

## 3.	Problem Definition –:
      Sample the ADC, average and scale it, compare it against three thresholds, and drive the LEDs, buzzer, LCD and serial output through ESP-IDF code. Two push buttons change the LCD view.

## 4.	Use Cases –:
      Visual and audible level monitoring (for example, alerting when a knob or sensor value reaches a set range), and a hands-on demo of ADC, GPIO, I2C and FreeRTOS delays.

## 5.	Requirements –:

      i)	Functional – Read the potentiometer on ADC1 channel 4; light the red, blue and green LEDs at 200, 450 and 700; beep the buzzer 1, 2 and 3 times on rising crossings; show the value and threshold markers on the LCD; switch views with the pink and yellow buttons; print the value over serial.
      
      ii)	Non-Functional – Main loop period of about 100 ms, plus about 32 ms of ADC sampling (16 samples x 2 ms). Buttons are debounced for 30 ms. The I2C bus runs at 100 kHz. The LCD redraws the value only when it changes by more than 2 counts.
      
      iii)	Constraints – Using ESP-IDF, plus the hd44780 LCD component.

## 6.	Scope -: 

      i)	Implemented – Potentiometer averaging and scaling, three LED thresholds, buzzer beeps on crossings, three LCD views, button view switching and serial output. Hardware test results are not recorded in this document.
      ii)	Incomplete – Known issue: after switching to ADC view, the value line is not redrawn until the reading changes by more than 2 counts, because the cached previous value is not reset when the LCD is cleared. No button returns to the default view. Input is polled with CPU-blocking vTaskDelay rather than interrupt-driven.
      iii)	Future work – Interrupt-driven button handling (GPIO ISR), a button to return to the default view, configurable thresholds, and a calibrated voltage display instead of the 0-700 scale.

---

# B.	Hardware Documentation – 

## 1.	Wiring and Pin Mapping – 

| Component	   |  Interface	 |   Pin Number |
|-------------|-------------|--------------|
| Red LED	     |      GPIO	 | 4          |
| Blue LED	  |     GPIO	    |    18      |
| Green LED	   |    GPIO	    |    19      |
| Buzzer	    |      GPIO	    |    21      |
| Pink button (threshold view) |	GPIO	  | 22 |
| Yellow button (ADC view) |	GPIO	| 23 |
| Potentiometer	ADC1 channel 4	| GPIO | 32 |
| LCD 16x2 (HD44780, I2C address 0x27) |	I2C (SDA / SCL) |	25 / 26 |

<img width="1200" height="1600" alt="WhatsApp Image 2026-12-16 at 09 54 22" src="https://github.com/user-attachments/assets/3adeb274-ffa1-4974-9537-e31840c43dcd" />


The input voltage of the ESP32 is 5V via the USB, which is stepped down to 3.3V by the board. The ADC is set to 12-bit width and 12 dB attenuation, so raw readings range from 0 to 4095.

## 2.	Block Diagram –: 

<img width="1299" height="848" alt="ESP32_Pot_LCD_Block_Diagram" src="https://github.com/user-attachments/assets/f2052b9d-1ac6-47cc-83b5-870cf1052810" />

---

# C.	Software Documentation – 

## 1.	Language – C

## 2.	Architecture –:

<img width="758" height="1895" alt="ESP32_Pot_LCD_Software_Architecture" src="https://github.com/user-attachments/assets/429ce23e-f815-4beb-9efd-9116d7a58928" />

      
      The code uses these libraries and components -
      i)	stdio for snprintf and printf (serial output)
      ii)	FreeRTOS (task) to enable the RTOS, and vTaskDelay for timing
      iii)	esp_err for ESP_ERROR_CHECK error handling
      iv)	gpio driver for the LED, buzzer and button pins
      v)	i2c_master driver for the LCD bus
      vi)	adc_oneshot driver for the potentiometer
      vii)	hd44780 component for the LCD
      
      Pin numbers and limits are defined as constants: LEDs on GPIO 4, 18 and 19; buzzer on GPIO 21; buttons on GPIO 22 and 23; potentiometer on ADC1 channel 4; LCD at I2C address 0x27 with SDA on GPIO 25 and SCL on GPIO 26.
      
      Thresholds are RED_LIMIT 200, BLUE_LIMIT 450 and GREEN_LIMIT 700, on a 0-700 scale. The adc_read_average function takes 16 raw readings (12-bit, 0-4095) and scales the average with (average x 700) / 4095.
      
      The code execution starts from the app_main function.
      
      Initialisation order: GPIO (LEDs and buzzer as outputs, buttons as inputs with pull-ups), then the ADC unit, the I2C bus and LCD, and finally the default LCD view.
      
      The infinite while loop runs about every 100 ms. Each pass reads the averaged potentiometer value, checks the buttons, switches the LCD view when the mode changes, and sets each LED on when the value reaches its threshold. The buzzer beeps on rising crossings: 1 beep at 200, 2 beeps at 450 and 3 beeps at 700. The value is printed over serial.
      Button handling: holding the pink button selects THRESHOLD mode, and holding the yellow button selects ADC mode. Each press is debounced for 30 ms, and the code waits for the button to be released.
      In ADC mode the LCD shows the live value on the top line. On the bottom line, block markers in columns 2, 7 and 12 appear when the value reaches the red, blue and green thresholds.
      All LCD and I2C calls are wrapped in ESP_ERROR_CHECK, so an I2C or ADC error aborts the program.

## 3.	Terminal – 
 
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
