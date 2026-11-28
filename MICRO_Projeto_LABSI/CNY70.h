/*
 * CNY70.h
 *
 * Created: 17/11/2026 18:13:38
 *  Author: migue
 */ 


#ifndef CNY70_H_
#define CNY70_H_

#include <stdint.h>

// Estrutura para guardar os valores lidos dos 3 sensores (0 a 1023)
typedef struct {
	uint16_t left;
	uint16_t center;
	uint16_t right;
} sensores_t;

void sensores_init(void);
uint16_t leitura_sensor(uint8_t canal);
void leitura_sensores(sensores_t *sensores);



#endif /* CNY70_H_ */