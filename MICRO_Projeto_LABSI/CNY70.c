#include "avr/io.h"
#include "pinout.h"
#include "CNY70.h"
#include "avr/interrupt.h"

typedef struct{
	uint16_t left;
	uint16_t center;
	uint16_t right;
	}sensores_t;

void sensores_init(void){
	DDRC &=~((1<<ADC_CNY_LEFT)|(1<<ADC_CNY_CENTER)|(1<<ADC_CNY_RIGHT)|(1<<ADC_BATTERY));
	PORTC &=~((1<<ADC_CNY_LEFT)|(1<<ADC_CNY_CENTER)|(1<<ADC_CNY_RIGHT)|(1<<ADC_BATTERY));
	
	
	ADMUX=(1<<REFS0);
	ADCSRA =(1<<ADEN)|(1<<ADPS2)|(1<<ADPS1)|(1<<ADPS0); //Prescaler de 128
	DIDR0 |=((1<<ADC0D)|(1<<ADC1D)|(1<<ADC2D)|(1<<ADC5D)); 
}

uint16_t leitura_sensor(uint8_t canal){
	ADMUX = (ADMUX & 0xF0)|(canal & 0x07); // Limpa MUX3:0 e coloca o número do canal
	ADCSRA |=(1<<ADSC);						// Inicia conversão
	while(ADCSRA & (1<<ADSC));				// Espera terminar
	return ADC;								// Devolve resultado (0 a 1023)
}

void leitura_sensores(sensores_t *sensores_t){
	sensores_t->left = leitura_sensor(ADC_CNY_LEFT);
	sensores_t->center = leitura_sensor(ADC_CNY_CENTER);
	sensores_t->right = leitura_sensor(ADC_CNY_RIGHT);
	
}
