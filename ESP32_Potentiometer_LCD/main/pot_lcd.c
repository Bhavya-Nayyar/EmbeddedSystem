#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_err.h"

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_adc/adc_oneshot.h"

#include "hd44780.h"

#define POT_CHANNEL ADC_CHANNEL_4 

#define LCD_SDA_PIN GPIO_NUM_25
#define LCD_SCL_PIN GPIO_NUM_26
#define LCD_ADDR 0x27

#define RED_LED_PIN GPIO_NUM_4
#define BLUE_LED_PIN GPIO_NUM_18
#define GREEN_LED_PIN GPIO_NUM_19

#define BUZZER_PIN GPIO_NUM_21

#define PINK_BUTTON GPIO_NUM_22
#define YELLOW_BUTTON GPIO_NUM_23

#define RED_LIMIT 200
#define BLUE_LIMIT 450
#define GREEN_LIMIT 700

#define DEFAULT_MODE 0
#define THRESHOLD_MODE 1
#define ADC_MODE 2

#define ADC_MAX_VALUE 4095
#define ADC_SCALE 700

#define BLOCK_CHAR 0

    static uint8_t display_mode = DEFAULT_MODE;

static i2c_master_bus_handle_t i2c_bus;
static i2c_master_dev_handle_t lcd_i2c_device;

static adc_oneshot_unit_handle_t adc_handle;

static hd44780_t lcd = {
    .write_cb = NULL,
    .font = HD44780_FONT_5X8,
    .lines = 2,
    .pins = {.rs = 0, .e = 2, .d4 = 4, .d5 = 5, .d6 = 6, .d7 = 7, .bl = 3}};

static esp_err_t lcd_i2c_write(const hd44780_t *lcd_ptr, uint8_t data) {
  (void)lcd_ptr;

  return i2c_master_transmit(lcd_i2c_device, &data, 1, 1000);
}

static void i2c_init(void) {
  i2c_master_bus_config_t bus_config = {.i2c_port = I2C_NUM_0,
                                        .sda_io_num = LCD_SDA_PIN,
                                        .scl_io_num = LCD_SCL_PIN,
                                        .clk_source = I2C_CLK_SRC_DEFAULT,
                                        .glitch_ignore_cnt = 7,
                                        .flags.enable_internal_pullup = true};

  ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &i2c_bus));

  i2c_device_config_t device_config = {.dev_addr_length = I2C_ADDR_BIT_LEN_7,
                                       .device_address = LCD_ADDR,
                                       .scl_speed_hz = 100000};

  ESP_ERROR_CHECK(
      i2c_master_bus_add_device(i2c_bus, &device_config, &lcd_i2c_device));

  lcd.write_cb = lcd_i2c_write;
}

static void lcd_init(void) {
  ESP_ERROR_CHECK(hd44780_init(&lcd));

  ESP_ERROR_CHECK(hd44780_control(&lcd, true, false, false));

  ESP_ERROR_CHECK(hd44780_switch_backlight(&lcd, true));

  static const uint8_t block[8] = {0x1F, 0x1F, 0x1F, 0x1F,
                                   0x1F, 0x1F, 0x1F, 0x1F};

  ESP_ERROR_CHECK(hd44780_upload_character(&lcd, BLOCK_CHAR, block));

  ESP_ERROR_CHECK(hd44780_clear(&lcd));
}

static void lcd_default_view(void) {
  ESP_ERROR_CHECK(hd44780_clear(&lcd));

  ESP_ERROR_CHECK(hd44780_gotoxy(&lcd, 0, 0));
  ESP_ERROR_CHECK(hd44780_puts(&lcd, "Potentiometer"));

  ESP_ERROR_CHECK(hd44780_gotoxy(&lcd, 0, 1));
  ESP_ERROR_CHECK(hd44780_puts(&lcd, "ADC Monitor"));
}

static void lcd_threshold_view(void) {
  ESP_ERROR_CHECK(hd44780_clear(&lcd));

  ESP_ERROR_CHECK(hd44780_gotoxy(&lcd, 0, 0));
  ESP_ERROR_CHECK(hd44780_puts(&lcd, "Red=200 Blue=450"));

  ESP_ERROR_CHECK(hd44780_gotoxy(&lcd, 0, 1));
  ESP_ERROR_CHECK(hd44780_puts(&lcd, "   Green=700"));
}

static void lcd_adc_view(uint16_t pot) {
  static uint16_t previous_pot = 1024;

  if ((pot > previous_pot + 2) || (pot + 2 < previous_pot)) {
    char adc_text[17];

    snprintf(adc_text, sizeof(adc_text), "ADC: %3u", pot);

    ESP_ERROR_CHECK(hd44780_gotoxy(&lcd, 0, 0));
    ESP_ERROR_CHECK(hd44780_puts(&lcd, adc_text));

    previous_pot = pot;
  }

  ESP_ERROR_CHECK(hd44780_gotoxy(&lcd, 2, 1));

  ESP_ERROR_CHECK(hd44780_putc(&lcd, (pot >= RED_LIMIT) ? BLOCK_CHAR : ' '));

  ESP_ERROR_CHECK(hd44780_gotoxy(&lcd, 7, 1));

  ESP_ERROR_CHECK(hd44780_putc(&lcd, (pot >= BLUE_LIMIT) ? BLOCK_CHAR : ' '));

  ESP_ERROR_CHECK(hd44780_gotoxy(&lcd, 12, 1));

  ESP_ERROR_CHECK(hd44780_putc(&lcd, (pot >= GREEN_LIMIT) ? BLOCK_CHAR : ' '));
}

static void adc_init(void) {
  adc_oneshot_unit_init_cfg_t unit_config = {.unit_id = ADC_UNIT_1,
                                             .ulp_mode = ADC_ULP_MODE_DISABLE};

  ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_config, &adc_handle));

  adc_oneshot_chan_cfg_t channel_config = {.atten = ADC_ATTEN_DB_12,
                                           .bitwidth = ADC_BITWIDTH_12};

  ESP_ERROR_CHECK(
      adc_oneshot_config_channel(adc_handle, POT_CHANNEL, &channel_config));
}

static uint16_t adc_read(void) {
  int raw = 0;

  ESP_ERROR_CHECK(adc_oneshot_read(adc_handle, POT_CHANNEL, &raw));

  return (uint16_t)raw;
}

static uint16_t adc_read_average(void) {
  uint32_t sum = 0;

  for (uint8_t i = 0; i < 16; i++) {
    sum += adc_read();

    vTaskDelay(pdMS_TO_TICKS(2));
  }

  uint16_t average = (uint16_t)(sum / 16);

  return (uint16_t)(((uint32_t)average * ADC_SCALE) / ADC_MAX_VALUE);
}

static void gpio_init_all(void) {
  gpio_config_t output_config = {
      .pin_bit_mask = (1ULL << RED_LED_PIN) | (1ULL << BLUE_LED_PIN) |
                      (1ULL << GREEN_LED_PIN) | (1ULL << BUZZER_PIN),

      .mode = GPIO_MODE_OUTPUT,
      .pull_up_en = GPIO_PULLUP_DISABLE,
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type = GPIO_INTR_DISABLE};

  ESP_ERROR_CHECK(gpio_config(&output_config));

  gpio_config_t input_config = {.pin_bit_mask = (1ULL << PINK_BUTTON) |
                                                (1ULL << YELLOW_BUTTON),

                                .mode = GPIO_MODE_INPUT,
                                .pull_up_en = GPIO_PULLUP_ENABLE,
                                .pull_down_en = GPIO_PULLDOWN_DISABLE,
                                .intr_type = GPIO_INTR_DISABLE};

  ESP_ERROR_CHECK(gpio_config(&input_config));

  ESP_ERROR_CHECK(gpio_set_level(RED_LED_PIN, 0));
  ESP_ERROR_CHECK(gpio_set_level(BLUE_LED_PIN, 0));
  ESP_ERROR_CHECK(gpio_set_level(GREEN_LED_PIN, 0));
  ESP_ERROR_CHECK(gpio_set_level(BUZZER_PIN, 0));
}

static void check_buttons(void) {
  if (gpio_get_level(PINK_BUTTON) == 0) {
    vTaskDelay(pdMS_TO_TICKS(30));

    if (gpio_get_level(PINK_BUTTON) == 0) {
      display_mode = THRESHOLD_MODE;

      while (gpio_get_level(PINK_BUTTON) == 0) {
        vTaskDelay(pdMS_TO_TICKS(10));
      }

      vTaskDelay(pdMS_TO_TICKS(30));
    }
  }

  if (gpio_get_level(YELLOW_BUTTON) == 0) {
    vTaskDelay(pdMS_TO_TICKS(30));

    if (gpio_get_level(YELLOW_BUTTON) == 0) {
      display_mode = ADC_MODE;

      while (gpio_get_level(YELLOW_BUTTON) == 0) {
        vTaskDelay(pdMS_TO_TICKS(10));
      }

      vTaskDelay(pdMS_TO_TICKS(30));
    }
  }
}

static void buzzer_beep(uint8_t times) {
  for (uint8_t i = 0; i < times; i++) {
    gpio_set_level(BUZZER_PIN, 1);

    vTaskDelay(pdMS_TO_TICKS(100));

    gpio_set_level(BUZZER_PIN, 0);

    if (i < times - 1) {
      vTaskDelay(pdMS_TO_TICKS(100));
    }
  }
}

void app_main(void) {
  gpio_init_all();

  adc_init();

  i2c_init();

  lcd_init();

  lcd_default_view();

  uint8_t previous_mode = DEFAULT_MODE;

  uint16_t previous_pot = 0;

  while (1) {
    uint16_t pot = adc_read_average();

    check_buttons();

    if (display_mode != previous_mode) {
      switch (display_mode) {
      case DEFAULT_MODE:
        lcd_default_view();
        break;

      case THRESHOLD_MODE:
        lcd_threshold_view();
        break;

      case ADC_MODE:
        ESP_ERROR_CHECK(hd44780_clear(&lcd));
        break;
      }

      previous_mode = display_mode;
    }

    if (display_mode == ADC_MODE) {
      lcd_adc_view(pot);
    }

    gpio_set_level(RED_LED_PIN, pot >= RED_LIMIT);

    gpio_set_level(BLUE_LED_PIN, pot >= BLUE_LIMIT);

    gpio_set_level(GREEN_LED_PIN, pot >= GREEN_LIMIT);

    if (previous_pot < RED_LIMIT && pot >= RED_LIMIT) {
      buzzer_beep(1);
    }

    if (previous_pot < BLUE_LIMIT && pot >= BLUE_LIMIT) {
      buzzer_beep(2);
    }

    if (previous_pot < GREEN_LIMIT && pot >= GREEN_LIMIT) {
      buzzer_beep(3);
    }

    previous_pot = pot;

    printf("%u\r\n", (unsigned int)pot);

    vTaskDelay(pdMS_TO_TICKS(100));
  }
}