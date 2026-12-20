#include <avr/io.h>
#include <util/atomic.h>
#include "timer1.h"

void timer1_init(void){
    TCCR1A = 0;                 // Modo Normal
    TCCR1B = 0;                 // Desliga o timer temporariamente
    TCNT1 = 0;                  // Reset counter
    TIMSK1 = 0;                 // Desativa interrupções do Timer1
    TCCR1B = (1 << CS11);       // Prescaler 8
}

uint16_t timer1_sonar_ticks(void){
    uint16_t ticks;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
        ticks = TCNT1;
    }
    return ticks;
}