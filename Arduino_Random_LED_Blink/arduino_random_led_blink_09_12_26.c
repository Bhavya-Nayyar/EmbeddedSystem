#define F_CPU 16000000UL

#include "stdio.h"
#include "avr/io.h"
#include "util/delay.h"
#include "time.h"

#define RED_LED PB0
#define BLUE_LED PD7
#define GREEN_LED PD6

int choice = 0;

int randomChoice() {
    choice = (rand() % 3) + 1;

    return choice;
}

int main() {
    DDRB |= (1 << RED_LED);
    DDRD |= (1 << BLUE_LED);
    DDRD |= (1 << GREEN_LED);

    srand(time(NULL));

    int led_num = 0;

    while(1) {
        led_num = randomChoice();

        if(led_num == 1) {
            PORTB ^= (1 << RED_LED);
            PORTD &= ~(1 << BLUE_LED);
            PORTD &= ~(1 << GREEN_LED);
            _delay_ms(500);        
        } 
        else if(led_num == 2) {
            PORTD ^= (1 << BLUE_LED);
            PORTB &= ~(1 << RED_LED);
            PORTD &= ~(1 << GREEN_LED);
            _delay_ms(500);
        } 
        else {
            PORTD ^= (1 << GREEN_LED);
            PORTB &= ~(1 << RED_LED);
            PORTD &= ~(1 << BLUE_LED);
            _delay_ms(500);
        }
    }

    return 0;
}