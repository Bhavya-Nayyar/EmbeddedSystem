#define F_CPU 16000000UL

#include "avr/io.h"
#include "avr/interrupt.h"
#include "util/atomic.h"
#include "util/delay.h"
#include "stdint.h"
#include "stdio.h"
#include "lib/hd44780pcf8574.h"

#define LCD_ADDR        0x27
#define BLUE_LED        PD2
#define RED_LED         PD4
#define PINK_BUTTON     PD7
#define YELLOW_BUTTON   PB0
#define RED_BUTTON_1    PB2
#define RED_BUTTON_2    PD6
#define RED_BUTTON_3    PD5
#define RED_BUTTON_4    PD3
#define BUZZER          PB1
#define DEBOUNCE_TIME   30UL
#define TIMER_PRESET    60000UL
#define STOPWATCH_MODE  0
#define TIMER_MODE      1
#define DEFAULT_SCREEN  0
#define ACTIVE_SCREEN   1

volatile uint32_t system_ms = 0;
volatile uint32_t stopwatch_ms = 0;
volatile uint32_t timer_ms = TIMER_PRESET;
volatile uint8_t running = 0;
volatile uint8_t mode = STOPWATCH_MODE;

typedef struct {
    uint8_t raw_state;
    uint8_t stable_state;
    uint32_t change_time;
} Button;

Button pink, yellow, red1, red2, red3, red4;

uint8_t buzzer_active = 0;
uint8_t buzzer_state = 0;
uint8_t buzzer_count = 0;
uint32_t buzzer_time = 0;
uint8_t screen_mode = DEFAULT_SCREEN;
uint8_t default_page = 0;
uint32_t default_page_time = 0;
uint8_t lcd_needs_update = 1;
uint32_t last_displayed_second = 0;
uint8_t last_displayed_state = 255;
uint8_t last_displayed_mode = 255;

static void timer1_init(void) {
    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;
    OCR1A = 249;
    TIFR1 = (1 << OCF1A);
    TCCR1B |= (1 << WGM12);
    TIMSK1 |= (1 << OCIE1A);
    TCCR1B |= (1 << CS11) | (1 << CS10);

    sei();
}

ISR(TIMER1_COMPA_vect) {
    system_ms++;

    if (running) {
        if (mode == STOPWATCH_MODE) {
            stopwatch_ms++;
        } else {
            if (timer_ms > 0)
                timer_ms--;

            if (timer_ms == 0)
                running = 0;
        }
    }
}

static uint32_t get_system_time(void) {
    uint32_t time;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        time = system_ms;
    }

    return time;
}

static void button_init(Button *button, uint8_t state) {
    button->raw_state = state;
    button->stable_state = state;
    button->change_time = 0;
}

static uint8_t button_update(Button *button, uint8_t current_state, uint32_t now) {
    if (current_state != button->raw_state) {
        button->raw_state = current_state;
        button->change_time = now;
    }

    if ((button->raw_state != button->stable_state) && ((uint32_t)(now - button->change_time) >= DEBOUNCE_TIME)) {
        button->stable_state = button->raw_state;

        if (button->stable_state == 0)
            return 1;
    }

    return 0;
}

static void buzzer_start(uint8_t times) {
    buzzer_count = times;
    buzzer_active = 1;
    buzzer_state = 1;

    buzzer_time = get_system_time();

    PORTB |= (1 << BUZZER);
}


static void buzzer_update(void) {
    if (!buzzer_active)
        return;

    uint32_t now = get_system_time();

    if ((uint32_t)(now - buzzer_time) >= 100) {
        buzzer_time = now;

        if (buzzer_state) {
            PORTB &= ~(1 << BUZZER);

            buzzer_state = 0;
            buzzer_count--;

            if (buzzer_count == 0)
                buzzer_active = 0;
        } else {
            PORTB |= (1 << BUZZER);
            buzzer_state = 1;
        }
    }
}

static void update_leds(void) {
    uint8_t state;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        state = running;
    }

    if (state) {
        PORTD |= (1 << BLUE_LED);
        PORTD &= ~(1 << RED_LED);
    } else {
        PORTD &= ~(1 << BLUE_LED);
        PORTD |= (1 << RED_LED);
    }
}

static void select_stopwatch(void) { 
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        running = 0;
        mode = STOPWATCH_MODE;
    }

    screen_mode = ACTIVE_SCREEN;

    buzzer_start(1);
    lcd_needs_update = 1;
}

static void select_timer(void) {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        running = 0;
        mode = TIMER_MODE;
        timer_ms = TIMER_PRESET;
    }

    screen_mode = ACTIVE_SCREEN;

    buzzer_start(2);
    lcd_needs_update = 1;
}

static void start_operation(void) {   
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        if (mode == TIMER_MODE && timer_ms == 0)
            timer_ms = TIMER_PRESET;

        running = 1;
    }

    screen_mode = ACTIVE_SCREEN;

    buzzer_start(1);
    lcd_needs_update = 1;
}

static void stop_operation(void) {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        running = 0;
    }

    buzzer_start(2);
    lcd_needs_update = 1;
}

static void reset_operation(void) {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        running = 0;

        if (mode == STOPWATCH_MODE)
            stopwatch_ms = 0;
        else
            timer_ms = TIMER_PRESET;
    }

    buzzer_start(3);
    lcd_needs_update = 1;
}

static void return_default(void) {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        running = 0;
    }

    screen_mode = DEFAULT_SCREEN;
    default_page = 0;

    default_page_time = get_system_time();

    buzzer_start(1);

    lcd_needs_update = 1;
}

static void check_buttons(void) {
    uint32_t now = get_system_time();

    uint8_t pink_state = (PIND & (1 << PD7)) != 0;

    uint8_t yellow_state = (PINB & (1 << PB0)) != 0;

    uint8_t red1_state = (PINB & (1 << PB2)) != 0;

    uint8_t red2_state = (PIND & (1 << PD6)) != 0;

    uint8_t red3_state = (PIND & (1 << PD5)) != 0;

    uint8_t red4_state = (PIND & (1 << PD3)) != 0;

    if (button_update(&pink, pink_state, now))
        select_stopwatch();

    if (button_update(&yellow, yellow_state, now))
        select_timer();

    if (button_update(&red1, red1_state, now))
        start_operation();

    if (button_update(&red2, red2_state, now))
        stop_operation();

    if (button_update(&red3, red3_state, now))
        reset_operation();

    if (button_update(&red4, red4_state, now))
        return_default();
}

static void lcd_default_view(void) {
    HD44780_PCF8574_DisplayClear(LCD_ADDR);
    HD44780_PCF8574_PositionXY(LCD_ADDR, 0, 0);

    switch (default_page) {
        case 0:

            HD44780_PCF8574_DrawString(LCD_ADDR, (char *)"Pink=Stopwatch");
            HD44780_PCF8574_PositionXY(LCD_ADDR, 0, 1);
            HD44780_PCF8574_DrawString(LCD_ADDR, (char *)"Yellow=Timer");

            break;

        case 1:

            HD44780_PCF8574_DrawString(LCD_ADDR, (char *)"Red1=Start");
            HD44780_PCF8574_PositionXY(LCD_ADDR, 0, 1);
            HD44780_PCF8574_DrawString(LCD_ADDR, (char *)"Red2=Stop");

            break;

        case 2:

            HD44780_PCF8574_DrawString(LCD_ADDR, (char *)"Red3=Reset");
            HD44780_PCF8574_PositionXY(LCD_ADDR, 0, 1);
            HD44780_PCF8574_DrawString(LCD_ADDR, (char *)"Red4=Default");

            break;
    }
}

static void lcd_update_time(void) {
    char buffer[17];

    uint32_t current_ms;
    uint8_t current_state;
    uint8_t current_mode;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        current_state = running;
        current_mode = mode;

        if (mode == STOPWATCH_MODE)
            current_ms = stopwatch_ms;
        else
            current_ms = timer_ms;
    }

    uint32_t total_seconds = current_ms / 1000UL;
    uint8_t hours = (total_seconds / 3600UL) % 100;
    uint8_t minutes = (total_seconds / 60UL) % 60;
    uint8_t seconds = total_seconds % 60;

    snprintf(buffer, sizeof(buffer), "%02u:%02u:%02u", hours, minutes, seconds);

    HD44780_PCF8574_DisplayClear(LCD_ADDR);
    HD44780_PCF8574_PositionXY(LCD_ADDR, 0, 0);

    if (current_mode == STOPWATCH_MODE) {
        HD44780_PCF8574_DrawString(LCD_ADDR, (char *)"STOPWATCH");
    } else {
        HD44780_PCF8574_DrawString(LCD_ADDR, (char *)"TIMER");
    }

    HD44780_PCF8574_PositionXY(LCD_ADDR, 0, 1);
    HD44780_PCF8574_DrawString(LCD_ADDR, buffer);

    if (current_mode == TIMER_MODE && current_ms == 0 && !current_state) {
        HD44780_PCF8574_PositionXY(LCD_ADDR, 10, 1);
        HD44780_PCF8574_DrawString(LCD_ADDR, (char *)"DONE");
    }
}

int main(void) {
    DDRD |= (1 << PD2) | (1 << PD4);
    DDRD &= ~((1 << PD7) | (1 << PD6) | (1 << PD5) | (1 << PD3));
    DDRB &= ~((1 << PB0) | (1 << PB2));
    PORTD |= (1 << PD7) | (1 << PD6) | (1 << PD5) | (1 << PD3);
    PORTB |= (1 << PB0) | (1 << PB2);
    DDRB |= (1 << PB1);
    PORTB &= ~(1 << PB1);

    button_init(&pink, (PIND & (1 << PD7)) != 0);
    button_init(&yellow, (PINB & (1 << PB0)) != 0);
    button_init(&red1, (PINB & (1 << PB2)) != 0);
    button_init(&red2, (PIND & (1 << PD6)) != 0);
    button_init(&red3, (PIND & (1 << PD5)) != 0);
    button_init(&red4, (PIND & (1 << PD3)) != 0);

    running = 0;
    mode = STOPWATCH_MODE;

    update_leds();

    HD44780_PCF8574_Init(LCD_ADDR);
    HD44780_PCF8574_DisplayOn(LCD_ADDR);

    default_page = 0;
    default_page_time = 0;

    lcd_default_view();

    timer1_init();

    while (1) {
        check_buttons();
        update_leds();
        buzzer_update();

        if (screen_mode == DEFAULT_SCREEN) {
            uint32_t now = get_system_time();

            if ((uint32_t)(now - default_page_time) >= 2000UL) {
                default_page_time = now;
                default_page++;

                if (default_page > 2)
                    default_page = 0;

                lcd_default_view();
            }

            continue;
        }

        uint32_t current_ms;
        uint8_t current_state;
        uint8_t current_mode;

        ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
            current_state = running;
            current_mode = mode;

            if (mode == STOPWATCH_MODE)
                current_ms = stopwatch_ms;
            else
                current_ms = timer_ms;
        }

        uint32_t current_second = current_ms / 1000UL;

        if (lcd_needs_update || current_second != last_displayed_second || current_state != last_displayed_state || current_mode != last_displayed_mode) {
            lcd_update_time();

            last_displayed_second = current_second;
            last_displayed_state = current_state;
            last_displayed_mode = current_mode;
            lcd_needs_update = 0;
        }
    }

    return 0;
}