#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>
#include <stdio.h>
#include "pinout.h"
#include "timer1.h"
#include "timer2.h"
#include "sonar.h"
#include "sensores.h"
#include "usart.h"
#include "encoders.h"
#include "motores.h"
#include "pid_direcao.h"


uint16_t RPM_left = 0;
uint16_t RPM_right= 0;
uint16_t sonar_distance = 0;

int main(void)
{
	char msg[100];
	
	timer1_init();
    timer2_inic();
	usart_inic();
	encoders_init();
	sonar_init();
	ADC_Init();
	motores_init();
	PID_Direcao_Init();

	//Configurar motores para avançar
	motores_set_entradas(0, 1, 0, 1);
	sei();
	
    while (1) 
    {
		// Aquisição dos sensores e controlo de direção a cada 10 ms
        if (timer2_10ms())
        {
            // Ler os três sensores e classificar preto/branco
            Sensores_Read();

            // Calcular o erro e identificar o estado da linha
            Calcular_Erro_Linha();

            // Calcular a correção de direção
            PID_Direcao_Update();

            // Aplicar os duty-cycles aos motores - 500L permite ajustar ao valor inteiro mais próximo
            motores_set_pwm(
                (uint8_t)((pwm_ref_esq + 500L) / 1000L),
                (uint8_t)((pwm_ref_dir + 500L) / 1000L)
            );
		}


		if(timer2_20ms()){
			encoders_calcula_rpm();

			RPM_left = encoder_get_rpm_left();
			RPM_right = encoder_get_rpm_right();
			
		}
		
		
		if(timer2_100ms()){
			//sonar_trigger();
			//sonar_distance = sonar_distance_cm();
			//snprintf(msg, sizeof(msg), "SONAR: %u | Encoders (Right: %u | Left: %u) | Sensores (Left: %u |Center: %u | Right: %u)\r\n", sonar_distance, RPM_right, RPM_left, adc_esq, adc_cent, adc_dir);
			//snprintf(msg,sizeof(msg),"SONAR Distance: %u\r\n",sonar_distance);
			snprintf(msg, sizeof(msg), "Encoders (Right: %u | Left: %u)\r\n", RPM_right, RPM_left);
			usart_print(msg);
			
		}
    }
}

