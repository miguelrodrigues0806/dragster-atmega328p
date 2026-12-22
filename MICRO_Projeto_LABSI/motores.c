#include <avr/io.h>
#include <util/atomic.h>
#include "pinout.h"
#include "motores.h"
#include "encoders.h"

// ---------------- AJUSTES DOS MOTORES ----------------
#define PWM_INICIAL         45   // PWM de onde parte a rampa de arranque
#define PASSO_ACELERACAO     4   // subida por ciclo de 10 ms, só durante o arranque
#define PASSO_REFORCO        2   // reforço somado por ciclo se a roda ainda não rodou
#define PASSO_ALIVIO         3   // reforço retirado por ciclo depois de rodar
#define REFORCO_MAX         20   // reforço máximo, somado ao PWM pedido
#define PULSOS_MOVEU         3   // pulsos que provam que a roda arrancou
#define ARRANQUE_MAX        40   // o arranque dura no máximo 400 ms

// Pelo pinout, OCR0A = PD6 = ENB, logo o motor esquerdo está em IN3/IN4.
// Pôr 1 apenas se o motor esquerdo estiver em IN1/IN2 (ver motores_set_pwm).
#define ESQUERDO_EM_IN12    0

typedef struct {
	uint8_t rampa;           // PWM pedido, com a subida limitada no arranque
	uint8_t reforco;         // PWM extra para vencer a inércia
	uint16_t pulsos_ini;     // contagem do encoder no início do arranque
} roda_t;

static roda_t roda_esq, roda_dir;
static uint8_t parado = 1;           // o robô estava parado no ciclo anterior
static uint8_t arranque_ativo = 0;   // a fase de arranque está a decorrer
static uint8_t arranque_tempo = 0;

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
	// Prescaler = 64
	TCCR0B = (1 << CS01) | (1 << CS00); //F_PWM = 732,42Hz (A frequência do motor deve estar entre 500Hz-1kHz)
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
	// Atómico: a ISR do Timer2 também escreve em PORTB (LED)
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		PORTB = (PORTB & ~MOTORES_IN_MASK) | estado;
	}
}


void motores_set_pwm(uint8_t pwm_esq, uint8_t pwm_dir)
{
	OCR0A = pwm_esq;
	OCR0B = pwm_dir;
}


// Devolve o PWM final de uma roda. alvo = módulo do pedido (0..255)
static uint8_t tratar_roda(roda_t *r, uint8_t alvo, uint16_t pulsos)
{
	if (alvo == 0)
	{
		r->rampa = 0;
		r->reforco = 0;
		return 0;
	}

	if (arranque_ativo)
	{
		// Sobe aos poucos para não arrancar com um solavanco
		if (alvo > r->rampa + PASSO_ACELERACAO) r->rampa += PASSO_ACELERACAO;
		else                                    r->rampa = alvo;
	}
	else
	{
		r->rampa = alvo;      // em marcha, o pedido do controlo passa direto
	}

	// O reforço só cresce enquanto ESTA roda ainda não rodou. Assim a roda que
	// arranca primeiro deixa de receber força extra e o robô não vira ao partir.
	uint8_t moveu = (uint16_t)(pulsos - r->pulsos_ini) >= PULSOS_MOVEU;

	if (arranque_ativo && !moveu)
	{
		if (r->reforco + PASSO_REFORCO <= REFORCO_MAX)
			r->reforco += PASSO_REFORCO;      // ainda parada: empurra mais
	}
	else
	{
		// Já rodou, ou o arranque terminou: o reforço desaparece suavemente
		r->reforco = (r->reforco > PASSO_ALIVIO) ? r->reforco - PASSO_ALIVIO : 0;
	}

	uint16_t saida = (uint16_t)r->rampa + r->reforco;
	return (saida > 255) ? 255 : (uint8_t)saida;
}


void motores_comando(int16_t esq, int16_t dir)
{
	uint16_t pulsos_e = encoder_get_total_left();
	uint16_t pulsos_d = encoder_get_total_right();

	// ---- Parado -> em movimento: começa a fase de arranque ----
	if (esq == 0 && dir == 0)
	{
		parado = 1;
		arranque_ativo = 0;
		roda_esq.rampa = roda_esq.reforco = 0;
		roda_dir.rampa = roda_dir.reforco = 0;
		motores_set_pwm(0, 0);
		return;
	}
	if (parado)
	{
		parado = 0;
		arranque_ativo = 1;
		arranque_tempo = 0;
		roda_esq.rampa = roda_dir.rampa = PWM_INICIAL;
		roda_esq.reforco = roda_dir.reforco = 0;
		roda_esq.pulsos_ini = pulsos_e;
		roda_dir.pulsos_ini = pulsos_d;
	}

	uint8_t alvo_e = (uint8_t)((esq < 0) ? -esq : esq);
	uint8_t alvo_d = (uint8_t)((dir < 0) ? -dir : dir);

	uint8_t pwm_e = tratar_roda(&roda_esq, alvo_e, pulsos_e);
	uint8_t pwm_d = tratar_roda(&roda_dir, alvo_d, pulsos_d);

	// ---- O arranque acaba quando as rodas pedidas rodaram, ou ao fim de 400 ms ----
	if (arranque_ativo)
	{
		uint8_t moveu_e = (alvo_e == 0) || ((uint16_t)(pulsos_e - roda_esq.pulsos_ini) >= PULSOS_MOVEU);
		uint8_t moveu_d = (alvo_d == 0) || ((uint16_t)(pulsos_d - roda_dir.pulsos_ini) >= PULSOS_MOVEU);

		if ((moveu_e && moveu_d) || ++arranque_tempo >= ARRANQUE_MAX)
			arranque_ativo = 0;
	}

	// Frente = (0,1); marcha-atrás = (1,0)
	uint8_t e1 = (esq < 0), e2 = !e1;
	uint8_t d1 = (dir < 0), d2 = !d1;

#if ESQUERDO_EM_IN12
	motores_set_entradas(e1, e2, d1, d2);
#else
	motores_set_entradas(d1, d2, e1, e2);
#endif

	motores_set_pwm(pwm_e, pwm_d);
}

