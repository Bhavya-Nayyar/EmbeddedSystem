#define F_CPU 16000000UL

#include "stdio.h"
#include "avr/io.h"
#include "util/delay.h"

#define RED_LED PB0
#define BLUE_LED PD7
#define GREEN_LED PD6

int main() {
    DDRB |= (1 << RED_LED);
    DDRD |= (1 << BLUE_LED);
    DDRD |= (1 << GREEN_LED);

    while(1) {
        PORTB ^= (1 << RED_LED);
        _delay_ms(500);

        PORTD ^= (1 << BLUE_LED);
        _delay_ms(1000);

        PORTD ^= (1 << GREEN_LED);
        _delay_ms(1500);
    }

    return 0;
}