
/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Stopwatch and Countdown Timer using STM32 NUCLEO-F446RE
 ******************************************************************************
 * Features:
 * - 16x2 I2C LCD using PCF8574
 * - Stopwatch mode
 * - 1-minute countdown timer mode
 * - Six push buttons with software debouncing
 * - Active buzzer feedback
 * - Blue LED for RUNNING
 * - Red LED for STOPPED
 *
 * Hardware:
 * LCD SCL       - D15 / PB8
 * LCD SDA       - D14 / PB9
 * Pink button   - PA10
 * Yellow button - PB3
 * Red button 1  - PB5
 * Red button 2  - PB4
 * Red button 3  - PB10
 * Red button 4  - PA8
 * Buzzer        - PA9
 * Blue LED      - PC7
 * Red LED       - PB6
 ******************************************************************************
 */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* Button debounce structure */
typedef struct {
  GPIO_TypeDef *port;
  uint16_t pin;

  GPIO_PinState raw_state;
  GPIO_PinState stable_state;

  uint32_t last_change;

} ButtonState_t;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* LCD PCF8574 configuration */
#define LCD_ADDRESS (0x27 << 1)

#define LCD_BACKLIGHT 0x08
#define LCD_ENABLE 0x04
#define LCD_RS 0x01

/* Operating modes */
#define MODE_STOPWATCH 0
#define MODE_TIMER 1

/* Timer duration */
#define TIMER_DURATION_MS 60000U

/* Button debounce time */
#define DEBOUNCE_TIME_MS 25U

/* LCD dimensions */
#define LCD_COLUMNS 16

/* LCD refresh interval */
#define LCD_REFRESH_MS 200U

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

/* Current operating mode */
static uint8_t current_mode = MODE_STOPWATCH;

/* Clock running state */
static uint8_t clock_running = 0;

/* Timekeeping variables */
static uint64_t stopwatch_ms = 0;

static uint32_t timer_remaining_ms = TIMER_DURATION_MS;

/* System tick tracking */
static uint32_t last_clock_tick = 0;

static uint32_t last_display_tick = 0;

/* Button instances */
static ButtonState_t pink_button;
static ButtonState_t yellow_button;

static ButtonState_t red_button_1;
static ButtonState_t red_button_2;
static ButtonState_t red_button_3;
static ButtonState_t red_button_4;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/

void SystemClock_Config(void);

static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART2_UART_Init(void);

/* USER CODE BEGIN PFP */

/* LCD functions */
void LCD_Init(void);
void LCD_SendCommand(uint8_t command);
void LCD_SendData(uint8_t data);
void LCD_SetCursor(uint8_t row, uint8_t column);
void LCD_PrintLine(uint8_t row, const char *text);

/* Button functions */
void Button_Init(ButtonState_t *button, GPIO_TypeDef *port, uint16_t pin);

uint8_t Button_Pressed(ButtonState_t *button);

/* Application functions */
void Beep(void);
void Update_Clock(void);
void Update_Display(void);
void Update_LEDs(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* =========================================================
   LCD DRIVER - PCF8574 I2C

   PCF8574 mapping:

   P0 = RS
   P1 = RW
   P2 = EN
   P3 = Backlight
   P4 = D4
   P5 = D5
   P6 = D6
   P7 = D7

   LCD operating mode:
   4-bit, 2-line, 5x8 font.
   ========================================================= */

/* Send one byte to PCF8574 */
static void LCD_ExpanderWrite(uint8_t data) {
  data |= LCD_BACKLIGHT;

  if (HAL_I2C_Master_Transmit(&hi2c1, LCD_ADDRESS, &data, 1, 100) != HAL_OK) {
    Error_Handler();
  }
}

/* Generate LCD Enable pulse */
static void LCD_PulseEnable(uint8_t data) {
  LCD_ExpanderWrite(data | LCD_ENABLE);

  LCD_ExpanderWrite(data & (uint8_t)(~LCD_ENABLE));
}

/* Send four bits to LCD */
static void LCD_Write4Bits(uint8_t value) {
  LCD_ExpanderWrite(value);

  LCD_PulseEnable(value);
}

/* Send one complete byte to LCD */
static void LCD_Send(uint8_t value, uint8_t mode) {
  uint8_t high;
  uint8_t low;

  high = (value & 0xF0) | mode;

  low = ((value << 4) & 0xF0) | mode;

  LCD_Write4Bits(high);

  LCD_Write4Bits(low);
}

/* Send LCD command */
void LCD_SendCommand(uint8_t command) {
  LCD_Send(command, 0);

  /* Clear display and return home require longer execution time */
  if (command == 0x01 || command == 0x02) {
    HAL_Delay(2);
  }
}

/* Send LCD character */
void LCD_SendData(uint8_t data) { LCD_Send(data, LCD_RS); }

/* Initialize LCD */
void LCD_Init(void) {
  HAL_Delay(50);

  /* Initialize LCD in 8-bit startup sequence */
  LCD_Write4Bits(0x30);
  HAL_Delay(5);

  LCD_Write4Bits(0x30);
  HAL_Delay(1);

  LCD_Write4Bits(0x30);
  HAL_Delay(1);

  /* Switch to 4-bit interface */
  LCD_Write4Bits(0x20);
  HAL_Delay(1);

  /* Configure LCD */
  LCD_SendCommand(0x28); /* 4-bit, 2-line mode */

  LCD_SendCommand(0x0C); /* Display ON, cursor OFF */

  LCD_SendCommand(0x06); /* Increment cursor */

  LCD_SendCommand(0x01); /* Clear display */

  HAL_Delay(2);
}

/* Set LCD cursor position */
void LCD_SetCursor(uint8_t row, uint8_t column) {
  uint8_t address;

  if (column >= LCD_COLUMNS) {
    column = LCD_COLUMNS - 1;
  }

  address = (row == 0) ? 0x80 : 0xC0;

  address += column;

  LCD_SendCommand(address);
}

/* Display exactly 16 characters on selected LCD row */
void LCD_PrintLine(uint8_t row, const char *text) {
  uint8_t i = 0;

  LCD_SetCursor(row, 0);

  /* Print available characters */
  while (i < LCD_COLUMNS && text[i] != '\0') {
    LCD_SendData((uint8_t)text[i]);

    i++;
  }

  /* Clear remaining positions */
  while (i < LCD_COLUMNS) {
    LCD_SendData(' ');

    i++;
  }
}

/* =========================================================
   BUTTON DEBOUNCING

   All buttons are active LOW.

   Released = HIGH
   Pressed  = LOW

   A button press is detected only once per press.
   ========================================================= */

/* Initialize button */
void Button_Init(ButtonState_t *button, GPIO_TypeDef *port, uint16_t pin) {
  button->port = port;

  button->pin = pin;

  /* Read actual initial GPIO state */
  button->raw_state = HAL_GPIO_ReadPin(port, pin);

  button->stable_state = button->raw_state;

  button->last_change = HAL_GetTick();
}

/* Detect debounced button press */
uint8_t Button_Pressed(ButtonState_t *button) {
  GPIO_PinState current;

  uint32_t now;

  current = HAL_GPIO_ReadPin(button->port, button->pin);

  now = HAL_GetTick();

  /* Detect raw state change */
  if (current != button->raw_state) {
    button->raw_state = current;

    button->last_change = now;
  }

  /* Wait until signal is stable */
  if ((now - button->last_change) >= DEBOUNCE_TIME_MS) {
    if (button->stable_state != button->raw_state) {
      button->stable_state = button->raw_state;

      /* Generate event only when button is pressed */
      if (button->stable_state == GPIO_PIN_RESET) {
        return 1;
      }
    }
  }

  return 0;
}

/* =========================================================
   BUZZER

   Active HIGH buzzer.

   Short 40 ms beep on every button press.
   ========================================================= */

void Beep(void) {
  HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_SET);

  HAL_Delay(40);

  HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
}

/* =========================================================
   LED INDICATION

   Blue LED = Clock running
   Red LED  = Clock stopped
   ========================================================= */

void Update_LEDs(void) {
  if (clock_running) {
    HAL_GPIO_WritePin(BLUE_LED_GPIO_Port, BLUE_LED_Pin, GPIO_PIN_SET);

    HAL_GPIO_WritePin(RED_LED_GPIO_Port, RED_LED_Pin, GPIO_PIN_RESET);
  } else {
    HAL_GPIO_WritePin(BLUE_LED_GPIO_Port, BLUE_LED_Pin, GPIO_PIN_RESET);

    HAL_GPIO_WritePin(RED_LED_GPIO_Port, RED_LED_Pin, GPIO_PIN_SET);
  }
}

/* =========================================================
   STOPWATCH AND COUNTDOWN TIMEKEEPING

   HAL_GetTick() provides a millisecond system tick.

   Stopwatch:
   Counts upwards.

   Timer:
   Counts downwards from 60 seconds.

   Both support pause and resume.
   ========================================================= */

void Update_Clock(void) {
  uint32_t now;

  uint32_t elapsed;

  now = HAL_GetTick();

  elapsed = now - last_clock_tick;

  last_clock_tick = now;

  /* Do nothing when clock is stopped */
  if (!clock_running) {
    return;
  }

  /* Stopwatch mode */
  if (current_mode == MODE_STOPWATCH) {
    stopwatch_ms += elapsed;
  }

  /* Countdown timer mode */
  else {
    if (elapsed >= timer_remaining_ms) {
      timer_remaining_ms = 0;

      clock_running = 0;

      Update_LEDs();
    } else {
      timer_remaining_ms -= elapsed;
    }
  }
}

/* =========================================================
   LCD DISPLAY UPDATE

   Row 1: Operating mode
   Row 2: Time and running status

   Stopwatch:
   STOPWATCH
   00:00 STOP

   Timer:
   TIMER COUNTDOWN
   01:00 STOP
   ========================================================= */

void Update_Display(void) {
  char line1[17];

  char line2[17];

  char time_text[6];

  uint32_t seconds;

  uint32_t minutes;

  /* Initialize display buffers */
  memset(line1, ' ', LCD_COLUMNS);

  memset(line2, ' ', LCD_COLUMNS);

  line1[LCD_COLUMNS] = '\0';

  line2[LCD_COLUMNS] = '\0';

  /* Stopwatch display */
  if (current_mode == MODE_STOPWATCH) {
    seconds = (uint32_t)(stopwatch_ms / 1000);

    minutes = (seconds / 60) % 100;

    seconds %= 60;

    memcpy(line1, "STOPWATCH", 9);

    snprintf(time_text, sizeof(time_text), "%02lu:%02lu",
             (unsigned long)minutes, (unsigned long)seconds);

    memcpy(line2, time_text, 5);

    if (clock_running) {
      memcpy(&line2[6], "RUN", 3);
    } else {
      memcpy(&line2[6], "STOP", 4);
    }
  }

  /* Countdown timer display */
  else {
    memcpy(line1, "TIMER COUNTDOWN", 15);

    if (timer_remaining_ms == 0) {
      memcpy(line2, "00:00 FINISHED", 14);
    } else {
      seconds = (timer_remaining_ms + 999) / 1000;

      minutes = seconds / 60;

      seconds %= 60;

      snprintf(time_text, sizeof(time_text), "%02lu:%02lu",
               (unsigned long)minutes, (unsigned long)seconds);

      memcpy(line2, time_text, 5);

      if (clock_running) {
        memcpy(&line2[6], "RUN", 3);
      } else {
        memcpy(&line2[6], "STOP", 4);
      }
    }
  }

  /* Update LCD */
  LCD_PrintLine(0, line1);

  LCD_PrintLine(1, line2);
}

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration------------------------------------------------------*/

  /* Reset peripherals, initialize Flash and Systick */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize configured peripherals */
  MX_GPIO_Init();

  MX_I2C1_Init();

  MX_USART2_UART_Init();

  /* USER CODE BEGIN 2 */

  /* Initialize LCD */
  LCD_Init();

  /* Initialize buttons */

  Button_Init(&pink_button, PINK_BUTTON_GPIO_Port, PINK_BUTTON_Pin); 

  Button_Init(&yellow_button, YELLOW_BUTTON_GPIO_Port, YELLOW_BUTTON_Pin);

  Button_Init(&red_button_1, RED_BUTTON_1_GPIO_Port, RED_BUTTON_1_Pin);

  Button_Init(&red_button_2, RED_BUTTON_2_GPIO_Port, RED_BUTTON_2_Pin);

  Button_Init(&red_button_3, RED_BUTTON_3_GPIO_Port, RED_BUTTON_3_Pin);

  Button_Init(&red_button_4, RED_BUTTON_4_GPIO_Port, RED_BUTTON_4_Pin);

  /* Initialize application state */

  current_mode = MODE_STOPWATCH;

  clock_running = 0;

  stopwatch_ms = 0;

  timer_remaining_ms = TIMER_DURATION_MS;

  last_clock_tick = HAL_GetTick();

  last_display_tick = HAL_GetTick();

  /* Initial LED state */
  Update_LEDs();

  /* Display default stopwatch screen */
  Update_Display();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  while (1) {
    /* Update stopwatch or countdown */
    Update_Clock();

    /* -------------------------------------------------
       PINK BUTTON: SELECT STOPWATCH MODE
       ------------------------------------------------- */

    if (Button_Pressed(&pink_button)) {
      Beep();

      clock_running = 0;

      current_mode = MODE_STOPWATCH;

      last_clock_tick = HAL_GetTick();

      Update_LEDs();

      Update_Display();
    }

    /* -------------------------------------------------
       YELLOW BUTTON: SELECT COUNTDOWN TIMER MODE
       ------------------------------------------------- */

    if (Button_Pressed(&yellow_button)) {
      Beep();

      clock_running = 0;

      current_mode = MODE_TIMER;

      last_clock_tick = HAL_GetTick();

      Update_LEDs();

      Update_Display();
    }

    /* -------------------------------------------------
       RED BUTTON 1: START / RESUME
       ------------------------------------------------- */

    if (Button_Pressed(&red_button_1)) {
      Beep();

      /* Restart countdown if it has finished */
      if (current_mode == MODE_TIMER && timer_remaining_ms == 0) {
        timer_remaining_ms = TIMER_DURATION_MS;
      }

      clock_running = 1;

      last_clock_tick = HAL_GetTick();

      Update_LEDs();

      Update_Display();
    }

    /* -------------------------------------------------
       RED BUTTON 2: STOP / PAUSE
       ------------------------------------------------- */

    if (Button_Pressed(&red_button_2)) {
      Beep();

      clock_running = 0;

      last_clock_tick = HAL_GetTick();

      Update_LEDs();

      Update_Display();
    }

    /* -------------------------------------------------
       RED BUTTON 3: RESET
       ------------------------------------------------- */

    if (Button_Pressed(&red_button_3)) {
      Beep();

      clock_running = 0;

      if (current_mode == MODE_STOPWATCH) {
        stopwatch_ms = 0;
      } else {
        timer_remaining_ms = TIMER_DURATION_MS;
      }

      last_clock_tick = HAL_GetTick();

      Update_LEDs();

      Update_Display();
    }

    /* -------------------------------------------------
       RED BUTTON 4: RETURN TO DEFAULT SCREEN
       ------------------------------------------------- */

    if (Button_Pressed(&red_button_4)) {
      Beep();

      clock_running = 0;

      current_mode = MODE_STOPWATCH;

      last_clock_tick = HAL_GetTick();

      Update_LEDs();

      Update_Display();
    }

    /* -------------------------------------------------
       PERIODIC LCD REFRESH

       Refresh every 200 ms.
       ------------------------------------------------- */

    if ((HAL_GetTick() - last_display_tick) >= LCD_REFRESH_MS) {
      last_display_tick = HAL_GetTick();

      Update_Display();
    }
  }

  /* USER CODE END WHILE */

  /* USER CODE BEGIN 3 */

  /* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};

  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();

  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;

  RCC_OscInitStruct.HSIState = RCC_HSI_ON;

  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;

  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;

  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;

  RCC_OscInitStruct.PLL.PLLM = 16;

  RCC_OscInitStruct.PLL.PLLN = 336;

  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;

  RCC_OscInitStruct.PLL.PLLQ = 2;

  RCC_OscInitStruct.PLL.PLLR = 2;

  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;

  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;

  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;

  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;

  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) {
    Error_Handler();
  }
}

/**
 * @brief I2C1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_I2C1_Init(void) {
  hi2c1.Instance = I2C1;

  hi2c1.Init.ClockSpeed = 100000;

  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;

  hi2c1.Init.OwnAddress1 = 0;

  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;

  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;

  hi2c1.Init.OwnAddress2 = 0;

  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;

  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

  if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
    Error_Handler();
  }
}

/**
 * @brief USART2 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART2_UART_Init(void) {
  huart2.Instance = USART2;

  huart2.Init.BaudRate = 115200;

  huart2.Init.WordLength = UART_WORDLENGTH_8B;

  huart2.Init.StopBits = UART_STOPBITS_1;

  huart2.Init.Parity = UART_PARITY_NONE;

  huart2.Init.Mode = UART_MODE_TX_RX;

  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;

  huart2.Init.OverSampling = UART_OVERSAMPLING_16;

  if (HAL_UART_Init(&huart2) != HAL_OK) {
    Error_Handler();
  }
}

/**
 * @brief GPIO Initialization Function
 * @retval None
 */
static void MX_GPIO_Init(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* Enable GPIO clocks */

  __HAL_RCC_GPIOC_CLK_ENABLE();

  __HAL_RCC_GPIOH_CLK_ENABLE();

  __HAL_RCC_GPIOA_CLK_ENABLE();

  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* Set initial output levels */

  HAL_GPIO_WritePin(BLUE_LED_GPIO_Port, BLUE_LED_Pin, GPIO_PIN_RESET);

  HAL_GPIO_WritePin(RED_LED_GPIO_Port, RED_LED_Pin, GPIO_PIN_RESET);

  HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);

  /* -----------------------------------------------------
     RED BUTTON 3
     ----------------------------------------------------- */

  GPIO_InitStruct.Pin = RED_BUTTON_3_Pin;

  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;

  GPIO_InitStruct.Pull = GPIO_PULLUP;

  HAL_GPIO_Init(RED_BUTTON_3_GPIO_Port, &GPIO_InitStruct);

  /* -----------------------------------------------------
     BLUE LED
     ----------------------------------------------------- */

  GPIO_InitStruct.Pin = BLUE_LED_Pin;

  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;

  GPIO_InitStruct.Pull = GPIO_NOPULL;

  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

  HAL_GPIO_Init(BLUE_LED_GPIO_Port, &GPIO_InitStruct);

  /* -----------------------------------------------------
     RED BUTTON 4 AND PINK BUTTON
     ----------------------------------------------------- */

  GPIO_InitStruct.Pin = RED_BUTTON_4_Pin | PINK_BUTTON_Pin;

  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;

  GPIO_InitStruct.Pull = GPIO_PULLUP;

  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* -----------------------------------------------------
     BUZZER
     ----------------------------------------------------- */

  GPIO_InitStruct.Pin = BUZZER_Pin;

  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;

  GPIO_InitStruct.Pull = GPIO_NOPULL;

  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

  HAL_GPIO_Init(BUZZER_GPIO_Port, &GPIO_InitStruct);

  /* -----------------------------------------------------
     YELLOW BUTTON AND RED BUTTONS 1 AND 2
     ----------------------------------------------------- */

  GPIO_InitStruct.Pin = YELLOW_BUTTON_Pin | RED_BUTTON_2_Pin | RED_BUTTON_1_Pin;

  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;

  GPIO_InitStruct.Pull = GPIO_PULLUP;

  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* -----------------------------------------------------
     RED LED
     ----------------------------------------------------- */

  GPIO_InitStruct.Pin = RED_LED_Pin;

  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;

  GPIO_InitStruct.Pull = GPIO_NOPULL;

  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

  HAL_GPIO_Init(RED_LED_GPIO_Port, &GPIO_InitStruct);
}

/* USER CODE BEGIN 4 */

/* Additional application functions can be added here. */

/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
  /* USER CODE BEGIN Error_Handler_Debug */

  __disable_irq();

  while (1) {
  }

  /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT

/**
 * @brief  Reports the name of the source file and the source line number
 * @param  file: pointer to the source file name
 * @param  line: assert_param error line number
 * @retval None
 */
void assert_failed(uint8_t *file, uint32_t line) {
  /* USER CODE BEGIN 6 */

  /* User can add implementation to report file and line */

  /* USER CODE END 6 */
}

#endif /* USE_FULL_ASSERT */
