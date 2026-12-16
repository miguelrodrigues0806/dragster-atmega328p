
#include <stdint.h>

#include "pid_direcao.h"
#include "sensores.h"

// Fator de escala da aritmética de ponto fixo
#define ESCALA             1000L

#define AMOSTRAS_CURVA    2

#define PRETO 1

#define PWM_CURVA          55000L


// Período de amostragem: 10 ms
#define PID_TS_MS          10L //0,01 s

// Ganhos do PID multiplicados pelo fator 1000
#define KP                 10000L   // 10
#define KI                 0L
#define KD                 0L

// Limites em milésimos de PWM
#define CORRECAO_MAX       40000L   // 40/255
#define PWM_MIN            0L
#define PWM_MAX            255000L  // 255/255

// Limite do termo integral: 2,0
#define INTEGRAL_MAX       2000L

// Número de amostras para confirmar que a linha
// foi recuperada
#define AMOSTRAS_RETORNO  3

// Tempo máximo de execução de uma curva:
// 200 x 10 ms = 2 segundos
#define TEMPO_MAX_CURVA   200

// Referências de velocidade em milésimos de PWM
int32_t pwm_base_esq = 114750L;	// 114,75/255 -> aprox. 45% do duty-cycle
int32_t pwm_ref_esq = 140250L;
int32_t pwm_base_dir = 102000L;	// 102/255 -> aprox. 40% do duty-cycle
int32_t pwm_ref_dir = 102000L;
int32_t correcao_pwm = 0L;

// Variáveis internas do PID
static int32_t erro_anterior = 0L;
static int32_t integral = 0L;

// Estado da curva
static uint8_t curva_ativa = 0;

// Direção da curva:
// -1 = esquerda
// +1 = direita
static int8_t direcao_curva = 0;

// Contadores
static uint8_t contador_extremo = 0;
static uint8_t contador_retorno = 0;

static uint16_t tempo_curva = 0;

// Limita um valor entre um mínimo e um máximo
static int32_t Limitar(int64_t valor, int32_t minimo, int32_t maximo)
{
	if (valor > maximo)
	return maximo;

	if (valor < minimo)
	return minimo;

	return (int32_t)valor;
}


// Inicialização do PID de direção
void PID_Direcao_Init(void)
{
	erro_anterior = 0L;
	integral = 0L;

	correcao_pwm = 0L;

	pwm_ref_esq = pwm_base_esq;
	pwm_ref_dir = pwm_base_dir;

	curva_ativa = 0;
	direcao_curva = 0;

	contador_extremo = 0;
	contador_retorno = 0;

	tempo_curva = 0;
}


// Atualização do PID de direção
void PID_Direcao_Update(void)
{
	int32_t erro;
	int64_t derivada;

	int64_t termo_P;
	int64_t termo_I;
	int64_t termo_D;
	int64_t correcao;

	// FUNÇÃO DE TESTE
	// --------------------------------------------------
	// DETEÇÃO DE CURVAS APERTADAS
	// --------------------------------------------------

	if (!curva_ativa)
	{
		if (erro_linha == -2 || erro_linha == 2)
		{
			if (contador_extremo < AMOSTRAS_CURVA)
			{
				contador_extremo++;
			}
		}
		else
		{
			contador_extremo = 0;
		}

		// Confirmar curva apertada
		if (contador_extremo >= AMOSTRAS_CURVA)
		{
			curva_ativa = 1;

			direcao_curva = (erro_linha > 0) ? 1 : -1;

			contador_retorno = 0;
			tempo_curva = 0;

			integral = 0;
			erro_anterior = 0;
		}
	}

	// --------------------------------------------------
	// MODO DE EXECUÇÃO DA CURVA
	// --------------------------------------------------

	if (curva_ativa)
	{
		tempo_curva++;

		// Curva para a direita
		if (direcao_curva > 0)
		{
			pwm_ref_esq = PWM_CURVA;
			pwm_ref_dir = 0;
		}

		// Curva para a esquerda
		else
		{
			pwm_ref_esq = 0;
			pwm_ref_dir = PWM_CURVA;
		}

		correcao_pwm = 0;

		// Verificar se o sensor central voltou
		// a detetar a linha, fora de uma interseção
		if ((sensor_cent == PRETO) &&
		(estado_linha != INTERSEC))
		{
			if (contador_retorno < AMOSTRAS_RETORNO)
			{
				contador_retorno++;
			}
		}
		else
		{
			contador_retorno = 0;
		}

		// Confirmar recuperação da linha
		if (contador_retorno >= AMOSTRAS_RETORNO)
		{
			curva_ativa = 0;

			contador_extremo = 0;
			contador_retorno = 0;
			tempo_curva = 0;

			integral = 0;
			erro_anterior = erro_linha;

			pwm_ref_esq = pwm_base_esq;
			pwm_ref_dir = pwm_base_dir;

			return;
		}

		// Tempo máximo de execução da curva
		if (tempo_curva >= TEMPO_MAX_CURVA)
		{
			curva_ativa = 0;

			pwm_ref_esq = 0;
			pwm_ref_dir = 0;

			contador_extremo = 0;
			contador_retorno = 0;
			tempo_curva = 0;

			integral = 0;
			erro_anterior = 0;

			return;
		}

		return;
	}
	//FIM TESTE



	// Verificar se a linha foi perdida ou se existe
	// um padrão inválido nos sensores
	if ((estado_linha == LINHA_PERDIDA) ||
	(estado_linha == PADRAO_INVALIDO))
	{
		integral = 0L;
		erro_anterior = 0L;

		correcao_pwm = 0L;

		pwm_ref_esq = 0L;
		pwm_ref_dir = 0L;

		return;
	}

	// Tratamento de interseções
	if (estado_linha == INTERSEC)
	{
		integral = 0L;
		erro_anterior = 0L;

		correcao_pwm = 0L;

		pwm_ref_esq = pwm_base_esq;
		pwm_ref_dir = pwm_base_dir;

		return;
	}

	// Obter erro dos sensores
	erro = (int32_t)erro_linha;

	// Componente proporcional
	termo_P = (int64_t)KP * erro;

	// Componente integral
	// Integral = integral + erro * período em segundos
	// Como usamos fator 1000:
	// erro * 10 ms corresponde a erro * 10
	integral += erro * PID_TS_MS;

	integral = Limitar(
	integral,
	-INTEGRAL_MAX,
	INTEGRAL_MAX
	);

	termo_I = ((int64_t)KI * integral) / ESCALA;

	// Componente derivativa
	// Derivada = (erro atual - erro anterior) / Ts
	// Ts = 10 ms
	// Resultado representado com fator 1000
	derivada = ((int64_t)(erro - erro_anterior)
	* 1000000L) / PID_TS_MS;

	termo_D = ((int64_t)KD * derivada) / ESCALA;

	// Soma das três componentes
	correcao = termo_P + termo_I + termo_D;

	// Limitar correção de direção
	correcao = Limitar(
	correcao,
	-CORRECAO_MAX,
	CORRECAO_MAX
	);

	correcao_pwm = (int32_t)correcao;

	// Atualizar referências dos motores
	// Correção positiva: virar à direita
	pwm_ref_esq = pwm_base_esq + correcao_pwm;
	pwm_ref_dir = pwm_base_dir - correcao_pwm;

	// Limitar referências de velocidade
	pwm_ref_esq = Limitar(pwm_ref_esq, PWM_MIN, PWM_MAX);
	pwm_ref_dir = Limitar(pwm_ref_dir, PWM_MIN, PWM_MAX);

	// Guardar erro para a próxima execução
	erro_anterior = erro;
}
