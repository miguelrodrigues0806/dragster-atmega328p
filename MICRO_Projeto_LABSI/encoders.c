#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include "encoders.h"
#include "pinout.h"

static uint8_t estado_anterior = 0;

volatile uint16_t pulsos_left = 0;
volatile uint16_t pulsos_right = 0;

volatile uint16_t rpm_left = 0;
volatile uint16_t rpm_right = 0;

// Inicialização dos encoders (PC3 e PC4 / PCINT11 e PCINT12)
void encoders_init(void)
{
	// PC3 e PC4 como entradas
	DDRC &= ~((1 << PIN_ENC_LEFT) | (1 << PIN_ENC_RIGHT));

	// Pull-ups internos habilitados
	PORTC |= (1 << PIN_ENC_LEFT) | (1 << PIN_ENC_RIGHT);

	// Lê o estado inicial antes de habilitar as interrupções
	estado_anterior = PINC & ((1 << PIN_ENC_LEFT) | (1 << PIN_ENC_RIGHT));

	// Habilita grupo PCINT1 (PCINT8..PCINT14)
	PCICR |= (1 << PCIE1);

	// Habilita interrupção nos pinos PC3 (PCINT11) e PC4 (PCINT12)
	PCMSK1 |= (1 << PCINT11) | (1 << PCINT12);

	// Limpa flag pendente
	PCIFR = (1 << PCIF1);
}

// Interrupção por mudança de estado (ambos os flancos) dos dois encoders
ISR(PCINT1_vect)
{
	uint8_t estado_atual = PINC & ((1 << PIN_ENC_LEFT) | (1 << PIN_ENC_RIGHT));
	uint8_t alteracoes = estado_atual ^ estado_anterior;

	// Encoder esquerdo (PC3)
	if (alteracoes & (1 << PIN_ENC_LEFT))
	{
		pulsos_left++;
	}

	// Encoder direito (PC4)
	if (alteracoes & (1 << PIN_ENC_RIGHT))
	{
		pulsos_right++;
	}

	estado_anterior = estado_atual;
}

// Calcula RPM a cada 50 ms -> Resolução de 30 RPM por pulso (para PPR = 40)
// Nota: se chamares a cada 20 ms, troca '* 30' por '* 75'
void encoders_calcula_rpm(void)
{
	uint16_t pulsos_A;
	uint16_t pulsos_B;

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		pulsos_A = pulsos_left;
		pulsos_B = pulsos_right;

		pulsos_left = 0;
		pulsos_right = 0;
	}

	// RPM = (pulsos * 60) / (PPR * T)
	// PPR = 40 pulsos/volta, T = 50 ms = 0,05 s  =>  60 / (40 * 0,05) = 30
	rpm_left = pulsos_A * 30;
	rpm_right = pulsos_B * 30;
}

uint16_t encoder_get_rpm_left(void)
{
	uint16_t valor;

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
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