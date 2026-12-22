#include <stdint.h>

#include "pid_direcao.h"
#include "sensores.h"

/* Controlo de direção do AGV (PID).
   O PWM está em valores normais (0..255) e os tempos em ciclos de 10 ms.

   Cada roda recebe  PWM = PWM_MIN + velocidade,
   onde PWM_MIN é o PWM em que ESSA roda começa a andar e "velocidade" é o
   quanto acima disso ela anda. Assim as duas rodas respondem da mesma forma
   à correção, mesmo que um motor precise de mais PWM do que o outro.

   Os ganhos estão multiplicados por 1000 (ponto fixo): KP = 8000 significa 8,0.
   Isto permite ganhos fracionários (por exemplo KI = 0,02) só com inteiros,
   sem usar float, que é lento e ocupa muita memória no ATmega328. */

// ---------------- AJUSTES (começar por aqui) ----------------

// PWM em que cada roda começa a andar (medir no robô)
#define PWM_MIN_ESQ        50 
#define PWM_MIN_DIR        41  

// Velocidade em reta: PWM acima do mínimo. Quanto menor, mais devagar.
#define VEL_BASE_ESQ       6
#define VEL_BASE_DIR       6

// Ganhos x1000. Unidades: PWM por unidade de erro (erro = -2..+2).
#define ESCALA             1000L
#define KP                 2250L    // 2,25  : reage ao desvio atual
#define KI                 30L      // 0,03 : por cada ciclo de 10 ms com erro acumulado
#define KD                 2000L    // 2  : por cada unidade que o erro varia em 10 ms

#define INTEGRAL_MAX       300L     // limite do erro acumulado (anti-windup)

// A correção é limitada a uma fração da velocidade base. Abaixo de 100% as duas
// rodas continuam a andar em frente (curva suave); a 100% a roda de dentro pára.
#define CORRECAO_MAX_PCT   75       // % da velocidade base
#define VEL_BASE_MIN       ((VEL_BASE_ESQ < VEL_BASE_DIR) ? VEL_BASE_ESQ : VEL_BASE_DIR)
#define CORRECAO_MAX       (VEL_BASE_MIN * CORRECAO_MAX_PCT / 100)

// A correção só pode mudar assim por ciclo de 10 ms (PWM): evita saltos bruscos
#define PASSO_CORRECAO     2

// Linha perdida
#define TOLERANCIA_PERDA   10   // ciclos a manter o último comando (100 ms)
#define TEMPO_BUSCA        200  // ciclos a procurar a linha (2 s), depois pára
#define VEL_BUSCA          20   // velocidade da roda de fora durante a busca

// ------------------------------------------------------------

int16_t pwm_ref_esq = 0;
int16_t pwm_ref_dir = 0;

static int32_t erro_anterior = 0;      // erro do ciclo anterior (termo D)
static int32_t integral = 0;           // soma dos erros (termo I)
static int32_t correcao_atual = 0;     // correção realmente aplicada (com limite de variação)
static int8_t ultimo_lado = 0;        // lado do último erro: -1 esquerda, +1 direita
static uint8_t amostras_perdida = 0;  // ciclos seguidos sem ver a linha

// Converte uma velocidade (acima do mínimo da roda) em PWM.
// Velocidade <= 0 = roda parada.
static int16_t PWM_Roda(int16_t velocidade, uint8_t pwm_min)
{
	if (velocidade <= 0) return 0;
	int16_t pwm = pwm_min + velocidade;
	return (pwm > 255) ? 255 : pwm;
}

static void Definir(int16_t vel_esq, int16_t vel_dir)
{
	pwm_ref_esq = PWM_Roda(vel_esq, PWM_MIN_ESQ);
	pwm_ref_dir = PWM_Roda(vel_dir, PWM_MIN_DIR);
}

void PID_Direcao_Init(void)
{
	erro_anterior = 0;
	integral = 0;
	correcao_atual = 0;
	ultimo_lado = 0;
	amostras_perdida = 0;
	Definir(0, 0);
}

void PID_Direcao_Update(void)
{
	// ---- Sem linha: pode ser uma falha entre sensores, um canto ou o fim ----
	if (estado_linha == LINHA_PERDIDA)
	{
		if (amostras_perdida < 255) amostras_perdida++;

		if (amostras_perdida <= TOLERANCIA_PERDA)
			return;

		integral = 0;                     // a busca recomeça sem o erro acumulado
		correcao_atual = 0;                       // continua como estava (em reta passa o buraco;
			                              // num canto avança até o eixo chegar a ele)

		if (amostras_perdida <= TEMPO_BUSCA && ultimo_lado > 0)
			Definir(VEL_BUSCA, 0);        // procura a linha virando para a direita
		else if (amostras_perdida <= TEMPO_BUSCA && ultimo_lado < 0)
			Definir(0, VEL_BUSCA);        // ... ou para a esquerda
		else
			Definir(0, 0);                // não encontrou: pára
		return;
	}

	// Leitura incoerente (101): ignora e mantém o último comando
	if (estado_linha == PADRAO_INVALIDO)
		return;

	// Voltou a ver a linha
	if (amostras_perdida)
	{
		erro_anterior = erro_linha;       // evita um pico no termo D
		amostras_perdida = 0;
	}

	// Os três sensores em preto: cruzamento ou fita larga -> segue em frente
	if (estado_linha == INTERSEC)
	{
		erro_anterior = 0;
		correcao_atual = 0;
		Definir(VEL_BASE_ESQ, VEL_BASE_DIR);
		return;
	}

	// ---- Seguir a linha ----
	int32_t erro = erro_linha;            // -2..+2, positivo = linha à direita

	if (erro != 0)
		ultimo_lado = (erro > 0) ? 1 : -1;

	// Integral: soma dos erros, limitada para não "encher" (anti-windup)
	integral += erro;
	if (integral >  INTEGRAL_MAX) integral =  INTEGRAL_MAX;
	if (integral < -INTEGRAL_MAX) integral = -INTEGRAL_MAX;

	// Os três termos, ainda x1000
	int32_t termo_P = KP * erro;
	int32_t termo_I = KI * integral;
	int32_t termo_D = KD * (erro - erro_anterior);
	erro_anterior = erro;

	// Soma, volta à escala normal (com arredondamento) e limita
	int32_t soma = termo_P + termo_I + termo_D;
	int32_t alvo = (soma + (soma >= 0 ? ESCALA / 2 : -ESCALA / 2)) / ESCALA;
	if (alvo >  CORRECAO_MAX) alvo =  CORRECAO_MAX;
	if (alvo < -CORRECAO_MAX) alvo = -CORRECAO_MAX;

	// A correção aplicada aproxima-se do alvo no máximo PASSO_CORRECAO por ciclo
	int32_t delta = alvo - correcao_atual;
	if (delta >  PASSO_CORRECAO) delta =  PASSO_CORRECAO;
	if (delta < -PASSO_CORRECAO) delta = -PASSO_CORRECAO;
	correcao_atual += delta;
	int32_t correcao = correcao_atual;

	// Correção positiva: virar à direita (esquerda mais rápida, direita mais lenta)
	Definir(VEL_BASE_ESQ + (int16_t)correcao, VEL_BASE_DIR - (int16_t)correcao);
}
