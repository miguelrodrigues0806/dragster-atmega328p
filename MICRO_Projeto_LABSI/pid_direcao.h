
#ifndef PID_DIRECAO_H_
#define PID_DIRECAO_H_

#include <stdint.h>

extern int32_t pid_kp;
extern int32_t pid_ki;
extern int32_t pid_kd;
extern int16_t pid_vel_base;

// Inicialização do PID de direção
void PID_Direcao_Init(void);

// Atualização do PID de direção
void PID_Direcao_Update(void);

//Teste do PID em linha Reta
void PID_Direcao_Teste_RETA(void);

// Referências finais de PWM (0..255)
// Referências de velocidade dos motores
extern int16_t pwm_ref_esq;
extern int16_t pwm_ref_dir;

// Velocidade base do AGV
extern int32_t pwm_base_esq;
extern int32_t pwm_base_dir;

// Saída do PID
extern int32_t correcao_pwm;

#endif
