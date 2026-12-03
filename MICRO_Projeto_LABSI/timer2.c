#include <avr/io.h>
#include <avr/interrupt.h>
#include "pinout.h"
#include "timer2.h"

static volatile uint8_t contador_500ms = 0, contador_10ms = 0, contador_20ms= 0, contador_50ms = 0, contador_100ms = 0;

static volatile uint8_t flag_1s = 0, flag_10ms = 0, flag_20ms = 0, flag_50ms = 0, flag_100ms =0;

void timer2_inic(void){
	
	//PORTB -> PB1 sa?da led 1Hz
	DDRB |= (1<<PIN_LED_1HZ);
	PORTB &=~(1<<PIN_LED_1HZ);
	
	//Cristal de 12MHz
	//gerar uma base de tempo de T_ISR= 0,667ms
	//f_ISR = 1500Hz
	//1500 interrupcoes corresponde a 1s
	//750 interrupcoes corresponde a 500ms perfeito para o led de 1Hz
	//500ms ligado e 500ms desligado
	
	TCCR2A =(1<<WGM21); //Modo CTC
	TCCR2B =(1<<CS22); //Prescaler de 64
	TCNT2 = 0;
	OCR2A = 124;
	TIMSK2 = (1<<OCIE2A); //Autorização de geração da interrupção do Timer 2
}

uint8_t timer2_1s(void){
	if(flag_1s == 1){
		flag_1s = 0;
		return 1;
	}
	return 0;
}

uint8_t timer2_10ms(void){
	if(flag_10ms == 1){
		flag_10ms = 0;
		return 1;
	}
	return 0;
}

uint8_t timer2_20ms(void){
	if(flag_20ms == 1){
		flag_20ms = 0;
		return 1;
	}
	return 0;
}

uint8_t timer2_50ms(void){
	if(flag_50ms == 1){
		flag_50ms = 0;
		return 1;
	}
	return 0;
}

uint8_t timer2_100ms(void){
	if(flag_100ms == 1){
		flag_100ms = 0;
		return 1;
	}
	return 0;
}

ISR(TIMER2_COMPA_vect){
	static uint16_t contador_led = 0;
	contador_led ++;
	contador_10ms ++;
	if(contador_led >= LED_OFF){
		PORTB^=(1<<PIN_LED_1HZ);
		contador_500ms ++;
		
		contador_led = 0;
	}
	
	if(contador_500ms == 2){
		flag_1s =1;
		contador_500ms = 0;
	}
	
	if(contador_10ms == 15){
		flag_10ms = 1;
		contador_10ms = 0;
		contador_20ms ++;
		contador_50ms ++;
		contador_100ms ++;
	}
	
	if(contador_20ms == 2){
		flag_20ms = 1;
		contador_20ms = 0;
	}
	
	if(contador_50ms == 5){
		flag_50ms = 1;
		contador_50ms = 0;
	}
	
	if(contador_100ms == 10){
		flag_100ms = 1;
		contador_100ms = 0;
	}
	
}
