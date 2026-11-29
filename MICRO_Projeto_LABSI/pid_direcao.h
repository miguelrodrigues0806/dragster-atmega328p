
#ifndef PID_DIRECAO_H_
#define PID_DIRECAO_H_

#include <stdint.h>

// Inicialização do PID de direção
void PID_Direcao_Init(void);

// Atualização do PID de direção
void PID_Direcao_Update(void);

//Todos os valores de RPM estão em milésimos de RPM
    // Referências de velocidade dos motores
    extern int32_t rpm_ref_esq;
    extern int32_t rpm_ref_dir;

    // Velocidade base do AGV
    extern int32_t rpm_base;

    // Saída do PID
    extern int32_t correcao_direcao;

#endif
