
#include <stdint.h>

#include "pid_direcao.h"
#include "sensores.h"

// Fator de escala da aritmética de ponto fixo
#define ESCALA             1000L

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

// Referências de velocidade em milésimos de PWM
int32_t pwm_base = 150000L;     // 150/255 -> aprox. 60% do duty-cycle
int32_t pwm_ref_esq = 150000L;
int32_t pwm_ref_dir = 150000L;
int32_t correcao_pwm = 0L;

// Variáveis internas do PID
static int32_t erro_anterior = 0L;
static int32_t integral = 0L;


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

    pwm_ref_esq = pwm_base;
    pwm_ref_dir = pwm_base;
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

        pwm_ref_esq = pwm_base;
        pwm_ref_dir = pwm_base;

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
    pwm_ref_esq = pwm_base + correcao_pwm;
    pwm_ref_dir = pwm_base - correcao_pwm;

    // Limitar referências de velocidade
    pwm_ref_esq = Limitar(pwm_ref_esq, PWM_MIN, PWM_MAX);
    pwm_ref_dir = Limitar(pwm_ref_dir, PWM_MIN, PWM_MAX);

    // Guardar erro para a próxima execução
    erro_anterior = erro;
}
