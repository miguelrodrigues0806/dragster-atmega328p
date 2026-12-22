
#ifndef SENSORES_H_
#define SENSORES_H_

#include <stdint.h>

// Estados da linha
#define LINHA_OK         0
#define LINHA_PERDIDA    1
#define PADRAO_INVALIDO  2
#define INTERSEC         3

// Funções ADC
void ADC_Init(void);
uint16_t Read_ADC(uint8_t canal);

// Funções dos sensores
void Sensores_Read(void);
void Calcular_Erro_Linha(void);

// Variáveis partilhadas
extern int8_t erro_linha;
extern uint8_t estado_linha;
extern uint16_t adc_esq;
extern uint16_t adc_cent;
extern uint16_t adc_dir;
extern uint8_t sensor_esq;
extern uint8_t sensor_cent;
extern uint8_t sensor_dir;


#endif
