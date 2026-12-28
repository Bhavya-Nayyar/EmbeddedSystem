# Embedded Systems

A collection of embedded systems projects developed using
microcontrollers, sensors, communication interfaces, RTOS concepts,
and firmware development tools.

## Repository Structure

```text
EmbeddedSystem/
│
├── Smart Sensor Hub/
│
├── Firmware_Over_The_Air/
│
├── Fight_The_Timer_Game/
│
├── UART_Driver/
│
├── SPI_Driver/
│
├── I2C_Driver/
│
└── CAN_Bus_/
│
|── Walkie_Talkie/
|
└── Arduino_Multi_LED_Blink_/
|
|── ESP32_Multi_LED_Blink/
|
|──STM32_Multi_LED_Blink/
|
|──Arduino_Random_LED_Blink/
|
|──ESP32_Random_LED_Blink/
|
|──STM32_Random_LED_Blink/
|
|──Arduino_Potentiometer_LCD
|
|──ESP32_Potentiometer_LCD
|
|──STM32_Potentiometer_LCD
|
|──Arduino_Stopwatch_Timer
|
|__ESP32_Stopwatch_Timer
|
|__STM32_Stopwatch_Timer
```

## Projects

### 1. Smart Sensor Hub

      An ESP32-based sensor monitoring system that integrates multiple sensors and peripherals, with Wi-Fi communication, OLED display, data logging, and power management.

---

### 2. Firmware Over-The-Air (FOTA)

      An ESP32-based FOTA system that downloads firmware over HTTP and updates the device using dual OTA partitions.

---

### 3. Fight the Timer

      A bare-metal embedded game built on the ATmega328P that combines timer-based gameplay with physical inputs, sensors, LEDs, a 7-segment display, and a buzzer. The game demonstrates low-level AVR firmware development,
      GPIO control, timer-based timing, button and tilt-sensor input, LDR-based interaction, shift-register-driven display control, and hardware feedback.

---

### 4. STM32 UART Driver

      A register-level UART driver developed for the STM32F446RE. The driver configures the UART peripheral and its GPIO interface directly through STM32 registers and implements interrupt-driven reception with a ring           buffer. The project demonstrates low-level STM32 firmware development, peripheral configuration, interrupt handling, UART communication, and buffered data reception without relying on the STM32
      HAL UART driver.

---

### 5. STM32 SPI Driver

      A register-level SPI driver developed for the STM32F446RE. The driver configures SPI1, GPIO, alternate functions, and chip select directly through CMSIS register definitions without using the STM32 HAL SPI API.
      The project demonstrates SPI peripheral configuration, GPIO alternate-function mapping, polling-based data transmission, and software-controlled chip select.

---

### 6. STM32 I2C Driver

      A register-level I2C master driver developed for the STM32F446RE. The driver configures I2C1, GPIO, alternate functions, and I2C timing directly through CMSIS register definitions without using the STM32 HAL I2C API.
      The project demonstrates I2C peripheral configuration, master transmit and receive operations, 7-bit addressing, START/STOP conditions, ACK/NACK handling, and polling-based communication.

---

### 7. STM32–ESP32 CAN Bus Communication

      A two-node CAN bus demo connecting an STM32F446RE and an ESP32 over a physical CAN bus at 250 kbps. The STM32 side uses HAL-based bxCAN with polling reception, while the ESP32 side uses the newer esp_twai driver           with interrupt-driven reception and automatic bus-off recovery. The project demonstrates CAN peripheral configuration, bit-timing calculation, standard-ID filtering, and cross-vendor CAN interoperability between two       different CAN controller implementations.

---

### 8. Walkie-Talkie

      A walkie-talkie made to communicate between an STM32 and an ESP32.

---

### 9. Arduino Multi LED Blinking

      An Arduino Uno R3 project done using bare metal code to blink 3 different coloured LEDs.

---

### 10. ESP32 Multi LED Blink

      ESP32 project made using ESP-IDF to blink 3 different coloured LEDs.

---

### 11. STM32 Multi LED Blink

      STM32 project made using STM-HAL API to blink 3 different coloured LEDS.

---

### 12. Arduino Random LED Blink

      Arduino Uno R3 project made using bare metal C to blink 3 different coloured LEDs in a random sequence.

---

### 13. ESP32 Random LED Blink

      ESP32 project made using ESP-IDF to blink 3 different coloured LEDs in a random sequence.

---

### 14. STM32 Random LED Blink

      STM32 project made using STM-HAL API to blink 3 different coloured LEDs in a random sequence.

---

### 15. Arduino Potentiometer LCD

      Arduino Uno R3 project made using bare metal C to display potentiometer's ADC values on the I2C LCD module. There are 3 different coloured LEDs turning on or off as the value progresses. And a buzzer beeps once,           twice and thrice as the sequence progresses.

---

### 16. ESP32 Potentiometer LCD

      ESP32 project made using ESP-IDF to display potentiometer's ADC values on the I2C LCD module. There are 3 different coloured LEDs turning on or off as the value progresses. And a buzzer beeps once,           twice         and thrice as the sequence progresses.

---

### 17. STM32 Potentiometer LCD

      STM32 project made using STM-HAL API to display potentiometer's ADC values on the I2C LCD module. There are 3 different coloured LEDs turning on or off as the value progresses. And a buzzer beeps once,                     twice and thrice as the sequence progresses.

---

### 18. Arduino Stopwatch Timer

      Arduino Uno R3 project made using push buttons, active buzzer, 16x2 LCD and LEDs to display and run stopwatch and timer on the LCD screen with start, stop, reset and default screen button features.

---

### 19. ESP32 Stopwatch Timer

      ESP32 project made using ESP-IDF to display stopwatch and timer on 16x2 LCD screen.


---

### 20. STM32 Stopwatch Timer

      STM32 project made using STM-HAL API to display stopwatch and timer on 16x2 LCD screen.

---

