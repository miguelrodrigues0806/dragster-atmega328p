/*
 * sonar.h
 *
 * Created: 17/11/2026 18:15:51
 *  Author: migue
 */ 


#ifndef SONAR_H_
#define SONAR_H_

#include <stdint.h>

void sonar_init(void);
void sonar_trigger(void);
void timer1_sonar_inic(void);
uint16_t sonar_ticks(void);
uint16_t sonar_distance_cm(void);
uint8_t Atualiza_Obstaculo(uint8_t atual, uint16_t dist);


#endif /* SONAR_H_ */