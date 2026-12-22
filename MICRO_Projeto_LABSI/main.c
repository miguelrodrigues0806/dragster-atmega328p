#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>
#include <stdio.h>
#include "pinout.h"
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

// ---------------- SONAR: PARAR PERANTE OBSTÁCULOS ----------------
#define DIST_VALIDA_MIN   2     // cm: abaixo disto o HC-SR04 não mede com fiabilidade (0 = sem medida)
#define DIST_PARAR        10    // cm: obstáculo mais perto do que isto -> parar
#define DIST_RETOMAR      13    // cm: só volta a andar acima disto (evita pára-arranca)
#define DEBUG_SERIE       0     // 1 = envia sensores, erro, PWM e distância pela porta série

static uint8_t obstaculo = 0;   // 1 = há obstáculo e os motores ficam parados

// Decide se há obstáculo, a partir da distância medida e do estado atual
static uint8_t Atualiza_Obstaculo(uint8_t atual, uint16_t dist)
{
	if (dist < DIST_VALIDA_MIN) return atual;   // sem medida válida: não muda nada
	if (dist < DIST_PARAR)      return 1;       // demasiado perto: pára
	if (dist >= DIST_RETOMAR)   return 0;       // livre: pode andar
	return atual;                               // zona intermédia: mantém o estado
}

int main(void)
{
#if DEBUG_SERIE
	char msg[100];
#endif
	
    timer2_inic();
	usart_inic();
	encoders_init();
	sonar_init();
	ADC_Init();
	motores_init();
	PID_Direcao_Init();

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

            // Decidir o PWM de cada roda
            PID_Direcao_Update();

            // Com obstáculo, os motores ficam parados; senão seguem o controlo
            if (obstaculo)
                motores_comando(0, 0);
            else
                motores_comando(pwm_ref_esq, pwm_ref_dir);
		}


		if(timer2_20ms()){
			encoders_calcula_rpm();

			RPM_left = encoder_get_rpm_left();
			RPM_right = encoder_get_rpm_right();
			
		}
		
		
		if(timer2_100ms()){
			sonar_trigger();                                // dispara; a resposta chega nos próximos ms
			sonar_distance = sonar_distance_cm();           // lê a última medida concluída
			obstaculo = Atualiza_Obstaculo(obstaculo, sonar_distance);

#if DEBUG_SERIE
			// S = sensores (esq,cent,dir) | e = erro | PWM = pedido esq/dir | D = distância (cm)
			snprintf(msg, sizeof(msg), "S:%u%u%u e:%d PWM:%d/%d D:%u\r\n",
			         sensor_esq, sensor_cent, sensor_dir, (int)erro_linha,
			         (int)pwm_ref_esq, (int)pwm_ref_dir, sonar_distance);
			usart_print(msg);
#endif
		}
    }
}
