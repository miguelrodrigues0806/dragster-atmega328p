#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>
#include <stdio.h>
#include "pinout.h"
#include "motores.h"
#include "timer2.h"
#include "sonar.h"
#include "CNY70.h"
#include "usart.h"
#include "encoders.h"


uint16_t RPM_left = 0;
uint16_t RPM_right= 0;
uint16_t sonar_distance = 0;
uint16_t ADC_Left = 0;
uint16_t ADC_Center = 0;
uint16_t ADC_Right = 0;

int main(void)
{
	char msg[100];
	
    timer2_inic();
	usart_inic();
	encoders_init();
	sonar_init();
	sensores_init();



	sei();
	
    while (1) 
    {
		
		if(timer2_1s()){
	
		}
		
		if(timer2_20ms()){
			encoders_calcula_rpm();
			
			
			
		}
		
		if(timer2_100ms()){
			sonar_trigger();
			sonar_distance = sonar_distance_cm();
			
			ADC_Left = leitura_sensor(ADC_CNY_LEFT);
			ADC_Center = leitura_sensor(ADC_CNY_CENTER);
			ADC_Right = leitura_sensor(ADC_CNY_RIGHT);
			
			snprintf(msg, sizeof(msg), "SONAR: %u | Encoders (Right: %u | Left: %u) | Sensores (Left: %u |Center: %u | Right: %u)\r\n", sonar_distance, RPM_right, RPM_left,ADC_Left,ADC_Center,ADC_Right);
			//snprintf(msg,sizeof(msg),"SONAR Distance: %u\r\n",sonar_distance);
			usart_print(msg);
			
		}
		
		RPM_left = encoder_get_rpm_left();
		RPM_right = encoder_get_rpm_right();

		
		
    }
}

