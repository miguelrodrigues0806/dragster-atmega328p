#include <stdint.h>

#include "pid_direcao.h"
#include "sensores.h"
#include "motores.h"

/* ============================================================================
   Controlo de Direção do AGV (PID em ponto fixo)
   ----------------------------------------------------------------------------
   - PWM final em valores normais (0..255)
   - Tempo de ciclo esperado: 10 ms (chamado dentro de timer2_10ms)
   - Fórmula base de cada roda: PWM = PWM_MIN + velocidade
   - Ganhos multiplicados por 1000 (ESCALA = 1000L) para evitar float no AVR
   ============================================================================ */

// ---------------------- 1. AJUSTES DE HARDWARE E VELOCIDADE ------------------

// PWM mínimo para vencer o atrito estático de cada motor (valores calibrados)
#define PWM_MIN_ESQ        94
#define PWM_MIN_DIR        71

// Velocidade em reta (PWM acima do mínimo)
#define VEL_BASE_ESQ       31
#define VEL_BASE_DIR       20

// ---------------------- 2. GANHOS DO PID (x1000) -----------------------------

#define ESCALA             1000L
#define KP                 4000L    // 4,00 : reage ao desvio atual
#define KI                 20L      // 0,02 : corrige desvios persistentes (ex: atrito não linear)
#define KD                 7000L    // 7,00 : trava oscilações / reage à rapidez do erro

#define INTEGRAL_MAX       150L     // limite do erro acumulado (anti-windup)

// ---------------------- 3. LIMITES E SUAVIZAÇÃO ------------------------------

// Fração máxima da velocidade base usada para correção (< 100% = curva suave)
#define CORRECAO_MAX_PCT   100
#define VEL_BASE_MIN       ((VEL_BASE_ESQ < VEL_BASE_DIR) ? VEL_BASE_ESQ : VEL_BASE_DIR)
#define CORRECAO_MAX       (VEL_BASE_MIN * CORRECAO_MAX_PCT / 100)

// Variação máxima de correção por ciclo de 10 ms (evita picos na fonte de 1,5 A)
#define PASSO_CORRECAO     10

// ---------------------- 4. TRATAMENTO DE LINHA PERDIDA -----------------------

#define TOLERANCIA_PERDA   5		// 10 ciclos (100 ms) a manter o último comando
#define TEMPO_BUSCA        250		// 250 ciclos (2,5 s) a procurar a linha antes de parar
#define TEMPO_RECUO		   25		// até ao ciclo 25 (250ms a recuar para voltar à fita)
#define VEL_RECUO_ESQ	   -25
#define VEL_RECUO_DIR	   -20	
#define VEL_BUSCA_ESQ      50       // velocidade da roda de fora durante a busca
#define  VEL_BUSCA_DIR     40	


// ---------------------- 5. VARIÁVEIS DO MÓDULO -------------------------------

// Saídas globais (0..255) lidas pelo main.c para enviar a motores_set_pwm()
int16_t pwm_ref_esq = 0;
int16_t pwm_ref_dir = 0;

// Estado interno do controlador
static int32_t erro_anterior    = 0;  // erro do ciclo anterior (termo D)
static int32_t integral         = 0;  // soma dos erros (termo I)
static int32_t correcao_atual   = 0;  // correção aplicada com rampa de suavização
static int8_t  ultimo_lado      = 0;  // -1 esquerda, +1 direita (para saber para onde procurar)
static uint8_t amostras_perdida = 0;  // ciclos consecutivos sem ver a linha

// ---------------------- 6. FUNÇÕES AUXILIARES --------------------------------

// Converte uma velocidade (acima do mínimo) em PWM 0..255
static int16_t PWM_Roda(int16_t velocidade, uint8_t pwm_min)
{
	if(velocidade == 0) return 0;
	
	if(velocidade <0) velocidade = -velocidade; //módulo para o cálculo PWM
	
	if(velocidade<10 && velocidade >0) velocidade = 10;
	
    int16_t pwm = pwm_min + velocidade;
    if (pwm >= 255)
        return 255;

    return pwm;
}

// Atualiza as duas saídas globais de PWM
static void Definir(int16_t vel_esq, int16_t vel_dir)
{
	uint8_t esq_in1 = 0, esq_in2 = 1; //frente por defeito
	uint8_t dir_in3 = 0, dir_in4 = 1; //frente por defeito
	
	if(vel_esq <0){
		esq_in1 = 1;
		esq_in2 = 0; //esquerda para trás
	}
	
	if(vel_dir <0){
		dir_in3 = 1;
		dir_in4 = 0; //direita para trás
	}
	
	motores_set_entradas(esq_in1,esq_in2,dir_in3,dir_in4);
	
    pwm_ref_esq = PWM_Roda(vel_esq, PWM_MIN_ESQ);
    pwm_ref_dir = PWM_Roda(vel_dir, PWM_MIN_DIR);
}

// ---------------------- 7. FUNÇÕES PÚBLICAS ----------------------------------

void PID_Direcao_Init(void)
{
    erro_anterior    = 0;
    integral         = 0;
    correcao_atual   = 0;
    ultimo_lado      = 0;
    amostras_perdida = 0;
    Definir(0, 0);
}

// Função auxiliar para testes de bancada / calibração de reta em malha aberta
void PID_Direcao_Teste_RETA(void)
{
    Definir(VEL_BASE_ESQ, VEL_BASE_DIR);
}

void PID_Direcao_Update(void)
{
    // ---- Caso A: Linha perdida (falha, canto agudo ou fim de pista) ----
    if (estado_linha == LINHA_PERDIDA)
    {
        if (amostras_perdida < 255)
            amostras_perdida++;

        //1. Pequena tolerância: Nos primeiros 100 ms mantém o último comando (ignora pequenas falhas na fita)
        if (amostras_perdida <= TOLERANCIA_PERDA)
            return;

        // Passada a tolerância, limpa o histórico do PID e procura a linha
        integral       = 0;
        correcao_atual = 0;

		//2. Recua um pouco para voltar a detetar a linha que ficou para trás
		if(amostras_perdida <=TEMPO_RECUO){
			Definir(VEL_RECUO_ESQ,VEL_RECUO_DIR);
		}
		
		//3. Se não apanhou a recuar, gira sobre o eixo para o último lado onde viu preto
        if (amostras_perdida <= TEMPO_BUSCA)
		{
			if(ultimo_lado >0){
				Definir(VEL_BUSCA_ESQ,VEL_RECUO_DIR);// procura virando à direita
			}
			else{
				Definir(VEL_RECUO_ESQ,VEL_BUSCA_DIR); // procura virando à esquerda
			}
		}
        else
            Definir(0, 0);                // não encontrou após 2,5 s: pára

        return;
    }

    // ---- Caso B: Leitura incoerente (ex: 101) ----
    if (estado_linha == PADRAO_INVALIDO)
        return;

    // Se acabou de reencontrar a linha, evita pico no termo D
    if (amostras_perdida > 0)
    {
        amostras_perdida = 0;
        integral         = 0;   // garante que não entra com viés antigo
        correcao_atual   = 0;   // começa limpo para não arrastar o comando anterior
        erro_anterior    = erro_linha;
    }

    // ---- Caso C: Cruzamento / fita larga (os 3 sensores a preto) ----
    if (estado_linha == INTERSEC)
    {
        erro_anterior  = 0;
        integral       = 0;   // evita sair do cruzamento com viés acumulado
        correcao_atual = 0;
        Definir(VEL_BASE_ESQ, VEL_BASE_DIR);
        return;
    }

    // ---- Caso D: Seguir a linha normalmente (PID) ----
    int32_t erro = erro_linha;  // -2..+2 (positivo = linha à direita)

    if (erro != 0)
        ultimo_lado = (erro > 0) ? 1 : -1;
	
		
	//Curva Fechada (erro = +-2): ação imeadiata, pára a roda de dentro
	if(erro == 2){
		ultimo_lado		= 1;
		erro			= erro_anterior;
		integral		= 0;
		correcao_atual	= 0;
		Definir(VEL_BUSCA_ESQ,0);
		return;
	}
	
	if(erro == -2){
		ultimo_lado		= -1;
		erro			= erro_anterior;
		integral		= 0;
		correcao_atual	= 0;
		Definir(0,VEL_BUSCA_DIR);
		return;
	}
	
	if(erro == 0){
		if(integral>0) integral--;
		else if (integral <0) integral ++;
	}
	
	if(erro == -1 || erro == 1){
		// Termo Integral com anti-windup
		integral += erro;
		if (integral >  INTEGRAL_MAX) integral =  INTEGRAL_MAX;
		if (integral < -INTEGRAL_MAX) integral = -INTEGRAL_MAX;
	}
    
    // Cálculo dos três termos (em escala x1000)
    int32_t termo_P = KP * erro;
    int32_t termo_I = KI * integral;
    int32_t termo_D = KD * (erro - erro_anterior);
    erro_anterior = erro;

    // Soma, arredonda e volta à escala normal (0..255)
    int32_t soma = termo_P + termo_I + termo_D;
    int32_t alvo = (soma + (soma >= 0 ? ESCALA / 2 : -ESCALA / 2)) / ESCALA;

    // Limita a correção máxima (saturação)
    if (alvo >  CORRECAO_MAX) alvo =  CORRECAO_MAX;
    if (alvo < -CORRECAO_MAX) alvo = -CORRECAO_MAX;

    // Suaviza a variação (rampa / slew-rate limiter)
    int32_t delta = alvo - correcao_atual;
    if (delta >  PASSO_CORRECAO) delta =  PASSO_CORRECAO;
    if (delta < -PASSO_CORRECAO) delta = -PASSO_CORRECAO;
    correcao_atual += delta;

    // Aplica às duas rodas (correção positiva = virar à direita
			
	// Correção positiva = virar à direita (acelera esq., abranda dir.)
	Definir(VEL_BASE_ESQ + (int16_t)correcao_atual,VEL_BASE_DIR - (int16_t)correcao_atual);
}