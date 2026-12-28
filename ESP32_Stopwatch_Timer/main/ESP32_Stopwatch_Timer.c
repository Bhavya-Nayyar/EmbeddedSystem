#include "stdio.h"
#include "stdint.h"
#include "stdbool.h"
#include "string.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "hd44780.h"

#define LCD_SDA_PIN GPIO_NUM_25
#define LCD_SCL_PIN GPIO_NUM_26
#define LCD_ADDR 0x27
#define BLUE_LED_PIN GPIO_NUM_4
#define RED_LED_PIN GPIO_NUM_5
#define BUZZER_PIN GPIO_NUM_18
#define PINK_BUTTON_PIN GPIO_NUM_19
#define YELLOW_BUTTON_PIN GPIO_NUM_21
#define RED_BUTTON_1_PIN GPIO_NUM_22
#define RED_BUTTON_2_PIN GPIO_NUM_27
#define RED_BUTTON_3_PIN GPIO_NUM_33
#define RED_BUTTON_4_PIN GPIO_NUM_32
#define BLOCK_CHAR 0
#define TIMER_DURATION_MS 60000
#define DEFAULT_MODE 0
#define STOPWATCH_MODE 1
#define TIMER_MODE 2

static uint8_t current_mode = DEFAULT_MODE;

static i2c_master_bus_handle_t i2c_bus;
static i2c_master_dev_handle_t lcd_i2c_device;

static hd44780_t lcd = {
    .write_cb = NULL,
    .font = HD44780_FONT_5X8,
    .lines = 2,
    .pins = {
        .rs = 0,
        .e = 2,
        .d4 = 4,
        .d5 = 5,
        .d6 = 6,
        .d7 = 7,
        .bl = 3
    }
};

static bool running = false;
static int64_t start_time_us = 0;
static uint64_t elapsed_ms = 0;
static uint64_t remaining_ms = TIMER_DURATION_MS;
static bool pink_previous = false;
static bool yellow_previous = false;
static bool red1_previous = false;
static bool red2_previous = false;
static bool red3_previous = false;
static bool red4_previous = false;

static esp_err_t lcd_i2c_write(const hd44780_t *lcd_ptr,uint8_t data) {
    (void)lcd_ptr;

    return i2c_master_transmit(lcd_i2c_device, &data, 1, 1000);
}

static void i2c_init(void) {
    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = LCD_SDA_PIN,
        .scl_io_num = LCD_SCL_PIN,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true
    };

    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &i2c_bus)); 

    i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = LCD_ADDR,
        .scl_speed_hz = 100000
    };

    ESP_ERROR_CHECK(i2c_master_bus_add_device(i2c_bus, &device_config, &lcd_i2c_device)); 

    lcd.write_cb = lcd_i2c_write;
}

static void lcd_init_all(void) {
    ESP_ERROR_CHECK(hd44780_init(&lcd));

    ESP_ERROR_CHECK(hd44780_control(&lcd, true, false, false)); 

    ESP_ERROR_CHECK(hd44780_switch_backlight(&lcd, true));

    ESP_ERROR_CHECK(hd44780_clear(&lcd));
}

static void gpio_init_all(void) {
    gpio_config_t output_config = {
        .pin_bit_mask =
            (1ULL << BLUE_LED_PIN) |
            (1ULL << RED_LED_PIN) |
            (1ULL << BUZZER_PIN),

        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&output_config)); 

    gpio_config_t input_config = {
        .pin_bit_mask =
            (1ULL << PINK_BUTTON_PIN) |
            (1ULL << YELLOW_BUTTON_PIN) |
            (1ULL << RED_BUTTON_1_PIN) |
            (1ULL << RED_BUTTON_2_PIN) |
            (1ULL << RED_BUTTON_3_PIN) |
            (1ULL << RED_BUTTON_4_PIN),

        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&input_config));

    gpio_set_level(BLUE_LED_PIN, 0);
    gpio_set_level(RED_LED_PIN, 1);
    gpio_set_level(BUZZER_PIN, 0);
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

static bool button_pressed(gpio_num_t pin, bool *previous_state) {
    bool pressed = (gpio_get_level(pin) == 0);

    if (pressed && !(*previous_state)) {
        vTaskDelay(pdMS_TO_TICKS(25));

        if (gpio_get_level(pin) == 0) {
            *previous_state = true;

            return true;
        }
    }

    if (!pressed) {
        *previous_state = false;
    }

    return false;
}

static void update_leds(void) {
    gpio_set_level(BLUE_LED_PIN, running ? 1 : 0);
    gpio_set_level(RED_LED_PIN, running ? 0 : 1);
}

static void default_screen(void) {
    ESP_ERROR_CHECK(hd44780_clear(&lcd));
    ESP_ERROR_CHECK(hd44780_gotoxy(&lcd, 0, 0));
    ESP_ERROR_CHECK(hd44780_puts(&lcd, "Stopwatch Timer"));
    ESP_ERROR_CHECK(hd44780_gotoxy(&lcd, 0, 1));
    ESP_ERROR_CHECK(hd44780_puts(&lcd, "Select a mode"));
}

static void stopwatch_display(void) {
    uint64_t current_ms = elapsed_ms;

    if (running) {
        current_ms += (esp_timer_get_time() - start_time_us) / 1000;
    }

    uint64_t total_seconds = current_ms / 1000;
    uint64_t minutes = total_seconds / 60;
    uint64_t seconds = total_seconds % 60;

    char line[17];

    snprintf(line, sizeof(line), "%02u:%02u", (unsigned int)(minutes % 100), (unsigned int)seconds);

    ESP_ERROR_CHECK(hd44780_gotoxy(&lcd, 0, 0));
    ESP_ERROR_CHECK(hd44780_puts(&lcd, "STOPWATCH       "));
    ESP_ERROR_CHECK(hd44780_gotoxy(&lcd, 0, 1));
    ESP_ERROR_CHECK(hd44780_puts(&lcd, line));
    ESP_ERROR_CHECK(hd44780_puts(&lcd, "           "));
}

static void timer_display(void) {
    uint64_t current_ms = remaining_ms;

    if (running) {
        int64_t difference = (esp_timer_get_time() - start_time_us) / 1000; 

        if (difference >= (int64_t)remaining_ms) {
            current_ms = 0;

        } else {
            current_ms -= difference;
        }
    }

    uint64_t total_seconds = current_ms / 1000;
    uint64_t minutes = total_seconds / 60;
    uint64_t seconds = total_seconds % 60;

    char line[17];

    snprintf(line, sizeof(line), "%02u:%02u", (unsigned int)(minutes % 100), (unsigned int)seconds);

    ESP_ERROR_CHECK(hd44780_gotoxy(&lcd, 0, 0));

    if (current_ms == 0 && !running) {
        ESP_ERROR_CHECK(hd44780_puts(&lcd, "TIMER FINISHED  "));

    } else {
        ESP_ERROR_CHECK(hd44780_puts(&lcd, "TIMER           "));
    }

    ESP_ERROR_CHECK(hd44780_gotoxy(&lcd, 0, 1));
    ESP_ERROR_CHECK(hd44780_puts(&lcd, line));
    ESP_ERROR_CHECK(hd44780_puts(&lcd, "           "));
}

static void start_operation(void) {
    if (current_mode == DEFAULT_MODE || running) {  
        return;
    }

    if (current_mode == TIMER_MODE && remaining_ms == 0) {
        return;
    }

    start_time_us = esp_timer_get_time(); 
    running = true;

    update_leds();
}

static void stop_operation(void) { 
    if (!running) { 
        return;
    }

    int64_t now = esp_timer_get_time();

    uint64_t difference = (uint64_t)((now - start_time_us) / 1000);

    if (current_mode == STOPWATCH_MODE) {
        elapsed_ms += difference;

    } else if (current_mode == TIMER_MODE) {
        if (difference >= remaining_ms) {
            remaining_ms = 0;
        } else {
            remaining_ms -= difference;
        }
    }

    running = false;

    update_leds();
}

static void reset_operation(void) { 
    running = false;   

    if (current_mode == STOPWATCH_MODE) {
        elapsed_ms = 0;
    } else if (current_mode == TIMER_MODE) {
        remaining_ms = TIMER_DURATION_MS; 
    }

    update_leds();
}

static void select_mode(uint8_t mode) {
    running = false;

    current_mode = mode;

    if (mode == STOPWATCH_MODE) {
        elapsed_ms = 0;
    } else if (mode == TIMER_MODE) {
        remaining_ms = TIMER_DURATION_MS;
    }

    update_leds();

    ESP_ERROR_CHECK(hd44780_clear(&lcd));

    if (mode == STOPWATCH_MODE) {
        stopwatch_display();
    } else if (mode == TIMER_MODE) {
        timer_display();
    }
}

static void check_buttons(void) {
    if (button_pressed(PINK_BUTTON_PIN, &pink_previous)) {
        buzzer_beep(1);

        select_mode(STOPWATCH_MODE);
    }

    if (button_pressed(YELLOW_BUTTON_PIN, &yellow_previous)) {
        buzzer_beep(2);

        select_mode(TIMER_MODE);
    }

    if (button_pressed(RED_BUTTON_1_PIN, &red1_previous)) {
        buzzer_beep(1);

        start_operation();
    }

    if (button_pressed(RED_BUTTON_2_PIN, &red2_previous)) {
        buzzer_beep(1);

        stop_operation();
    }

    if (button_pressed(RED_BUTTON_3_PIN, &red3_previous)) {
        buzzer_beep(1);

        reset_operation();
    }

    if (button_pressed(RED_BUTTON_4_PIN, &red4_previous)) {
        buzzer_beep(1);

        running = false;
        current_mode = DEFAULT_MODE;

        update_leds();

        default_screen();
    }
}

void app_main(void) {
    gpio_init_all();
    i2c_init();
    lcd_init_all();
    default_screen();
    update_leds();

    while (1) {
        check_buttons();

        if (current_mode == STOPWATCH_MODE) {
            stopwatch_display();
        } else if (current_mode == TIMER_MODE) {
            if (running) {
                int64_t difference =
                    (esp_timer_get_time() - start_time_us) / 1000;

                if (difference >= (int64_t)remaining_ms) {
                    remaining_ms = 0;
                    running = false;

                    update_leds();
                }
            }

            timer_display();
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}