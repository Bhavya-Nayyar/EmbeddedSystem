#define F_CPU 16000000UL

#include "avr/io.h"
#include "util/delay.h"
#include "stdint.h"
#include "lib/hd44780pcf8574.h"

#define RED_LED       PD2
#define BLUE_LED      PD4
#define GREEN_LED     PD7

#define PINK_BTN      PD3
#define YELLOW_BTN    PD5

#define LCD_ADDR      PCF8574_ADDRESS

#define RED_LIMIT     200
#define BLUE_LIMIT    450
#define GREEN_LIMIT   700

#define BLOCK_CHAR    0xFF

#define DEFAULT_MODE    0
#define THRESHOLD_MODE  1
#define ADC_MODE        2

#define BUZZER_PIN      PB1

static uint8_t display_mode = DEFAULT_MODE;

static void uart_init(void) {
    UBRR0H = 0;
    UBRR0L = 103;
    UCSR0B = (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

static void uart_tx(char c) {
    while (!(UCSR0A & (1 << UDRE0)));
    UDR0 = (uint8_t)c;
} 

static void uart_print_u16(uint16_t val) { 
    char buf[5];
    uint8_t i = 0;

    if (val == 0) {
        uart_tx('0');
        return;
    }

    while (val > 0) {
        buf[i++] = '0' + (val % 10);
        val /= 10;
    }

    while (i > 0) {
        uart_tx(buf[--i]);
    }
}

static void adc_init(void) {
    ADMUX = (1 << REFS0);

    DIDR0 = (1 << ADC0D);

    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
}

static uint16_t adc_read(uint8_t channel) {
    ADMUX = (ADMUX & 0xF0) | (channel & 0x0F);

    ADCSRA |= (1 << ADSC);

    while (ADCSRA & (1 << ADSC));

    return ADC;
}

static uint16_t adc_read_average(uint8_t channel) { 
    uint32_t sum = 0;

    for (uint8_t i = 0; i < 16; i++) {
        sum += adc_read(channel);
        _delay_ms(2);
    }

    return (uint16_t)(sum / 16);
}

static void lcd_default_view(void) {
    HD44780_PCF8574_DisplayClear(LCD_ADDR);
    HD44780_PCF8574_PositionXY(LCD_ADDR, 0, 0);
    HD44780_PCF8574_DrawString(LCD_ADDR, "Potentiometer");
    HD44780_PCF8574_PositionXY(LCD_ADDR, 0, 1);
    HD44780_PCF8574_DrawString(LCD_ADDR, "ADC Monitor");
}


static void lcd_threshold_view(void) {
    HD44780_PCF8574_DisplayClear(LCD_ADDR);
    HD44780_PCF8574_PositionXY(LCD_ADDR, 0, 0);
    HD44780_PCF8574_DrawString(LCD_ADDR, "Red=200 Blue=450");
    HD44780_PCF8574_PositionXY(LCD_ADDR, 0, 1);
    HD44780_PCF8574_DrawString(LCD_ADDR, "   Green=700");
}

static void lcd_adc_view(uint16_t pot) {
    static uint16_t previous_pot = 1024;

    if (pot > previous_pot + 2 || pot + 2 < previous_pot)
    {
        char adc_text[] = "ADC: 000";

        adc_text[5] = '0' + (pot / 100);
        adc_text[6] = '0' + ((pot / 10) % 10);
        adc_text[7] = '0' + (pot % 10);

        HD44780_PCF8574_PositionXY(LCD_ADDR, 0, 0);
        HD44780_PCF8574_DrawString(LCD_ADDR, adc_text);

        previous_pot = pot;
    }

    HD44780_PCF8574_PositionXY(LCD_ADDR, 2, 1);

    if (pot >= RED_LIMIT) {
        HD44780_PCF8574_DrawChar(LCD_ADDR, BLOCK_CHAR);
    }
    else {
        HD44780_PCF8574_DrawChar(LCD_ADDR, ' ');
    }

    HD44780_PCF8574_PositionXY(LCD_ADDR, 7, 1);

    if (pot >= BLUE_LIMIT){
        HD44780_PCF8574_DrawChar(LCD_ADDR, BLOCK_CHAR);
    }
    else {
        HD44780_PCF8574_DrawChar(LCD_ADDR, ' ');
    }    

    HD44780_PCF8574_PositionXY(LCD_ADDR, 12, 1);

    if (pot >= GREEN_LIMIT) {
        HD44780_PCF8574_DrawChar(LCD_ADDR, BLOCK_CHAR);
    }
    else {
        HD44780_PCF8574_DrawChar(LCD_ADDR, ' ');
    }
}

static void check_buttons(void) {
    if (!(PIND & (1 << PINK_BTN))) {
        _delay_ms(30);

        if (!(PIND & (1 << PINK_BTN))) {
            display_mode = THRESHOLD_MODE;

            while (!(PIND & (1 << PINK_BTN)));
            _delay_ms(30);
        }
    }

    if (!(PIND & (1 << YELLOW_BTN))) {
        _delay_ms(30);

        if (!(PIND & (1 << YELLOW_BTN))) {
            display_mode = ADC_MODE;

            while (!(PIND & (1 << YELLOW_BTN)));
            _delay_ms(30);
        }
    }
}

static void buzzer_beep(uint8_t times) {
    for (uint8_t i = 0; i < times; i++) {
        PORTB |= (1 << BUZZER_PIN);
        _delay_ms(100);

        PORTB &= ~(1 << BUZZER_PIN);

        if (i < times - 1) {
            _delay_ms(100);
        }
    }
}

int main(void) { 
    uart_init();
    adc_init();

    DDRD |= (1 << RED_LED) | (1 << BLUE_LED) | (1 << GREEN_LED);

    DDRD &= ~((1 << PINK_BTN) | (1 << YELLOW_BTN));
    PORTD |= (1 << PINK_BTN) | (1 << YELLOW_BTN);

    DDRB |= (1 << BUZZER_PIN);
    PORTB &= ~(1 << BUZZER_PIN);

    HD44780_PCF8574_Init(LCD_ADDR);
    HD44780_PCF8574_DisplayClear(LCD_ADDR);
    HD44780_PCF8574_DisplayOn(LCD_ADDR);

    lcd_default_view();

    uint8_t previous_mode = 255;

    uint16_t previous_pot = 0;

    while (1) {
        uint16_t pot = adc_read_average(0);
        pot = (pot * 700UL) / 1023;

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
                                    HD44780_PCF8574_DisplayClear(LCD_ADDR);
                                    break;
            }

            previous_mode = display_mode;
        }

        if (display_mode == ADC_MODE) {
            lcd_adc_view(pot);
        }

        PORTD &= ~((1 << RED_LED) | (1 << BLUE_LED) | (1 << GREEN_LED));

        if (pot >= RED_LIMIT) {
            PORTD |= (1 << RED_LED);
        }

        if (pot >= BLUE_LIMIT) {
            PORTD |= (1 << BLUE_LED);
        }

        if (pot >= GREEN_LIMIT) {
            PORTD |= (1 << GREEN_LED);
        }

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

        uart_print_u16(pot);
        uart_tx('\r');
        uart_tx('\n');

        _delay_ms(100);
    }

    return 0;
}