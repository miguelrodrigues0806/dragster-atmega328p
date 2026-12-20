#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <timer1.h>
#include "encoders.h"
#include "pinout.h"


#define PULSOS_VOLTA   40 //Resolu��o dos Encoders -> 20 ranhuras por disco

static uint8_t estado_anterior; //A vari�vel static permite com que o valor dessa vari�vel n�o se altere ao serem chamadas interrup��es

volatile uint16_t pulsos_left = 0; //Vari�vel que guarda a quantidade de pulsos contabilizados no enc_left 
volatile uint16_t pulsos_right = 0; //Vari�vel que guarda a quantidade de pulsos contabilizados no enc_right

volatile uint16_t rpm_left = 0; ////Vari�vel que guarda o valor do RPM no enc_left
volatile uint16_t rpm_right = 0; ////Vari�vel que guarda o valor do RPM no enc_right


// Inicializa��o dos encoders
void encoders_init(void)
{
	// PC3 e PC4 como entradas
	DDRC &= ~((1 << PIN_ENC_LEFT) |
	(1 << PIN_ENC_RIGHT));

	// Pull-ups internos habilitados
	PORTC |= (1 << PIN_ENC_LEFT) |
	(1 << PIN_ENC_RIGHT);
	
	// Habilita grupo PCINT1 -> Grupo que ativa interrup��es na varia��o de estado dos pinos aos quais os Encoders pertecem
	PCICR |= (1 << PCIE1);
	
	// Garante que o estado inicial dos pinos dos encoders sejam lidos corretamente
	estado_anterior = PINC & ((1 << PIN_ENC_LEFT) | (1 << PIN_ENC_RIGHT)); 
	
	// Habilita PCINT11 e PCINT12 -> Habilitando que ocorra interrup��o quando ocorrer varia��o de estado dos pinos/encoders
	PCMSK1 |= (1 << PCINT11) |
	(1 << PCINT12);

	// Limpa flag pendente
	PCIFR = (1 << PCIF1);
	
}


// Interrup��o dos dois encoders
ISR(PCINT1_vect)
{
	uint8_t estado_atual = PINC  & ((1 << PIN_ENC_LEFT) | (1 << PIN_ENC_RIGHT));	//Verifica��o/Leitura do estado atual de todos os pinos do PORTC;

	uint8_t alteracoes =
	estado_atual ^ estado_anterior;	//Se ocorrer uma varia��o nos pinos PC3/4, esses fica~r�o com um valor l�gico alto devido � utiliza��o do XOR

	// Encoder esquerdo
	if (alteracoes & (1 << PIN_ENC_LEFT)) // Verifica��o se o toggle foi feito pelo PC3
	{
		pulsos_left++; //Incremento do n�mero de pulsos detectados pelo encoder
	}

	// Encoder direito
	if (alteracoes & (1 << PIN_ENC_RIGHT)) // Verifica��o se o toggle foi feito pelo PC4
	{
		pulsos_right++; //Incremento do n�mero de pulsos detectados pelo encoder
	}

	estado_anterior = estado_atual; // Com as altera��es realizadas, atualiza-se o estado_anterior dos pinos como sendo o lido nessa rotina
}


// Calcula RPM a cada 20 ms -> Resolu��o de 75 RPM por pulso
void encoders_calcula_rpm(void)
{
	uint16_t pulsos_A;
	uint16_t pulsos_B;

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) //Esta fun��o permite com que o valor lido n�o seja incrementado no meio da c�pia para a outra vari�vel
	{								  //As interrup��es s�o desativadas durante a c�pia e re-start dos contadores e depois s�o reativadas
									  //Tende a ser utilizada com vari�veis de 16 bits ou mais, pois o MCU l� de 8-8 bits, o que poderia gerar erros com interrup��es.
		//cópia atómica
		pulsos_A = pulsos_left;
		pulsos_B = pulsos_right;
		
		//Re-start dos contadores
		pulsos_left = 0;
		pulsos_right = 0;
		
		
		
	}

	// RPM = (pulsos * 60) / (PPR * T)
	// Para PPR = 40 pulsos/volta e T = 20 ms = 0,02 s
	// RPM = pulsos * 75

	rpm_left = pulsos_A * 75;
	rpm_right = pulsos_B * 75;
}


uint16_t encoder_get_rpm_left(void)
{
	uint16_t valor;

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) //Utilizado para n�o gerar imprecis�es ao copiar vari�veis de 2 bytes
	{
		valor = rpm_left;
	}

	return valor;
}


uint16_t encoder_get_rpm_right(void)
{
	uint16_t valor;

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		valor = rpm_right;
	}

	return valor;
}
