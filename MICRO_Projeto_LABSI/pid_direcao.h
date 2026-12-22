#ifndef PID_DIRECAO_H_
#define PID_DIRECAO_H_

#include <stdint.h>

void PID_Direcao_Init(void);     // chamar uma vez no arranque
void PID_Direcao_Update(void);   // chamar a cada 10 ms, depois de ler os sensores

// PWM pedido a cada roda (0..255), pronto para motores_comando()
extern int16_t pwm_ref_esq;
extern int16_t pwm_ref_dir;

#endif
