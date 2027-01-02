#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "pinout.h"
#include "timer1.h"
#include "timer2.h"
#include "sonar.h"
#include "sensores.h"
#include "usart.h"
#include "encoders.h"
#include "motores.h"
#include "pid_direcao.h"


uint8_t sistema_ativo = 0;
uint8_t contador_led = 0;

uint16_t RPM_left = 0;
uint16_t RPM_right= 0;
uint16_t sonar_distance = 0;
uint8_t obstaculo = 0;   // 1 = há obstáculo e os motores ficam parados
uint8_t obstaculo_ant = 0;
uint8_t ciclos_kick = 0;

uint8_t modo_manual = 0; // 0=AUTO PID, 1=Manual (F/T/E/D)
char cmd_bt[24];

int main(void)
{
	char msg[100];
	DDRD &=~(1<<PIN_BTN_START);
	PORTD |= (1<<PIN_BTN_START);
	PORTB |= (1<<PIN_LED_1HZ);
	
	timer1_sonar_inic();
	timer2_inic();
	usart_inic();
	encoders_init();
	sonar_init();
	ADC_Init();
	motores_init();
	PID_Direcao_Init();
	PID_Direcao_Teste_RETA();

	// Motores configurados para avançar no pid_direcao
	
	sei();
	
	while (1)
	{
		// Aquisição dos sensores e controlo de direção a cada 10 ms
		if (timer2_10ms())
		{
			if(sistema_ativo ==0){
				motores_set_pwm(0,0);
			}
			else{
				if (obstaculo && modo_manual == 0)
				{
					motores_set_pwm(0,0);
					PID_Direcao_Init();
					obstaculo_ant = 1;
					ciclos_kick = 0;
				}
				
				else if(!modo_manual){
					if (obstaculo_ant == 1)
					{
						obstaculo_ant = 0;
						ciclos_kick = 10; //10*10ms = 100ms de impulso
					}
					
					if(ciclos_kick > 0){
						ciclos_kick --;
						motores_set_entradas(0,1,0,1); //garantir sentido frente
						motores_set_pwm(135,128); //30 acima do PWM da reta
						
					}
					
					else{
						// Ler os três sensores e classificar preto/branco
						Sensores_Read();

						// Calcular o erro e identificar o estado da linha
						Calcular_Erro_Linha();

						// Calcular a correção de direção
						PID_Direcao_Update();

						// Aplicar os duty-cycles aos motores - 500L permite ajustar ao valor inteiro mais próximo
						motores_set_pwm((uint8_t)(pwm_ref_esq),(uint8_t)(pwm_ref_dir));
						
					}
					
					
				}
			}
			
			
		}

		if(usart_ler_comando(cmd_bt, sizeof(cmd_bt)))
		{
			usart_print("ECO: ");
			usart_print(cmd_bt);
			usart_print("\r\n");
			
			if(cmd_bt[0] == 'S')
			{
				sistema_ativo = 1;
				modo_manual = 0;
				motores_set_entradas(0, 1, 0, 1);
				PID_Direcao_Init();
			}
			else if(cmd_bt[0] == 'P')
			{
				sistema_ativo = 0;
				modo_manual = 0;
				motores_set_pwm(0,0);
			}
			else if(cmd_bt[0] == 'A')
			{
				modo_manual = 0;
				motores_set_entradas(0, 1, 0, 1);
				PID_Direcao_Init();
			}
			else if(cmd_bt[0] == 'F' && obstaculo == 0)
			{
				modo_manual = 1;
				sistema_ativo = 1;
				motores_set_entradas(0,1,0,1);
				motores_set_pwm(80 + pid_vel_base, 73 + pid_vel_base);
			}
			else if(cmd_bt[0] == 'T')
			{
				modo_manual = 1;
				sistema_ativo = 1;
				motores_set_entradas(1,0,1,0);
				motores_set_pwm(80 + pid_vel_base, 73 + pid_vel_base);
			}
			else if(cmd_bt[0] == 'E' && obstaculo == 0)
			{
				modo_manual = 1;
				sistema_ativo = 1;
				motores_set_entradas(0,1,1,0);
				motores_set_pwm(80 + pid_vel_base, 73 + pid_vel_base);
			}
			else if(cmd_bt[0] == 'D' && obstaculo == 0)
			{
				modo_manual = 1;
				sistema_ativo = 1;
				motores_set_entradas(1,0,0,1);
				motores_set_pwm(80 + pid_vel_base, 73 + pid_vel_base);
			}
			
			else if((cmd_bt[0] == 'F' || cmd_bt[0] == 'E' || cmd_bt[0]== 'D') && obstaculo == 1){
				modo_manual = 1;
				sistema_ativo = 1;
				motores_set_pwm(0,0);
			}
			else if(cmd_bt[0] == 'V'){
				pid_vel_base = atoi(&cmd_bt[1]);
			}
			else if( cmd_bt[0] == 'K' && cmd_bt[1] == 'P'){
				pid_kp = atol(&cmd_bt[2]);
			}
			else if( cmd_bt[0] == 'K' && cmd_bt[1] == 'I'){
				pid_ki = atol(&cmd_bt[2]);
			}
			else if( cmd_bt[0] == 'K' && cmd_bt[1] == 'D'){
				pid_kd = atol(&cmd_bt[2]);
			}
		}
		if(timer2_20ms()){
			
		}
		
		
		if(timer2_100ms()){
			if (!sistema_ativo)
			{
				PORTB|= (1<<PIN_LED_1HZ);
				
				if(!(PIND & (1<<PIN_BTN_START))){
					
					sistema_ativo = 1;
					contador_led = 0;
				}
				
			}
			else{
				if (sistema_ativo)
				{
					contador_led++;
					if(contador_led >=5){
						PORTB^=(1<<PIN_LED_1HZ);
						contador_led = 0;
					}
				}
				
			}
			
			encoders_calcula_rpm();

			RPM_left = encoder_get_rpm_left();
			RPM_right = encoder_get_rpm_right();
			sonar_trigger();                                // dispara; a resposta chega nos próximos ms
			sonar_distance = sonar_distance_cm();           // lê a última medida concluída
			obstaculo = Atualiza_Obstaculo(obstaculo, sonar_distance);
			
			
			
			snprintf(msg, sizeof(msg), "ADC(%u,%u,%u) PWM(%d,%d)\r\n",adc_esq, adc_cent, adc_dir,  pwm_ref_esq, pwm_ref_dir);
			usart_print(msg);
			//snprintf(msg, sizeof(msg), "Encoders (Right: %u | Left: %u)\r\n", RPM_right, RPM_left);
			//snprintf(msg, sizeof(msg), "RPM (R:%u | L:%u) | PWM (R:%d | L:%d)\r\n",
			//RPM_right, RPM_left, pwm_ref_dir, pwm_ref_esq);
			//usart_print(msg);
			
		}
	}
}

