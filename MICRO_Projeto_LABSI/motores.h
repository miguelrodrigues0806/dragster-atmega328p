#ifndef MOTORES_H_
#define MOTORES_H_


#include <stdint.h>

void motores_init(void);
// Chamar a cada 10 ms. PWM -255..255 (negativo = marcha-atrás, 0 = parada)
void motores_comando(int16_t esq, int16_t dir);
void motores_set_entradas(uint8_t in1, uint8_t in2, uint8_t in3, uint8_t in4);
void motores_set_pwm(uint8_t pwm_esq, uint8_t pwm_dir);


#endif /* MOTORES_H_ */