#include <avr/io.h>
#include "pinout.h"
#include "motores.h"

#define MOTORES_IN_MASK  ((1 << PIN_MOT_IN1) | (1 << PIN_MOT_IN2) | (1 << PIN_MOT_IN3) | (1 << PIN_MOT_IN4))


void motores_init(void) {
	// Configurar pinos de direção do L298N como saída e a nível baixo (parados)
	DDRB |= MOTORES_IN_MASK;
	PORTB &= ~MOTORES_IN_MASK;
	
	//INIC. TIMER 0 -> PWM dos motores
	//Configuração dos pinos do T/C0 como saída PD5(OC0B) e PD6(OC0A)
	DDRD |= (1 << PIN_PWM_ENA) | (1 << PIN_PWM_ENB);
	// Inicialização do PWM a zero
	OCR0A = 0;
	OCR0B = 0;
	// Configurar Timer0 em Fast PWM
	TCCR0A = (1 << COM0A1) | (1 << COM0B1) | (1 << WGM01)  | (1 << WGM00);
	// Prescaler = 8
	TCCR0B = (1 << CS01); //F_PWM = 5,86 kHz
}

void motores_set_entradas(uint8_t in1,
                          uint8_t in2,
                          uint8_t in3,
                          uint8_t in4)
{
    uint8_t estado = 0;

    if (in1) 
		estado |= (1 << PIN_MOT_IN1);
    if (in2)
		estado |= (1 << PIN_MOT_IN2);
    if (in3) 
		estado |= (1 << PIN_MOT_IN3);
    if (in4) 
		estado |= (1 << PIN_MOT_IN4);

    // Atualizar apenas os pinos associados aos motores
    PORTB = (PORTB & ~MOTORES_IN_MASK) | estado;
}


void motores_set_pwm(uint8_t pwm_esq, uint8_t pwm_dir)
{
    OCR0A = pwm_esq;
    OCR0B = pwm_dir;
}