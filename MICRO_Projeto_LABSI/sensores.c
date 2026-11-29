#include <avr/io.h>
#include <avr/interrupt.h>
#include "pinout.h"
#include "sensores.h"
#include <stdint.h>

// Limiares individuais dos sensores (medido experimentalmente)
#define LIMIAR_ESQ      542 
#define LIMIAR_CENT     544
#define LIMIAR_DIR      529

// Estados dos sensores
#define PRETO           1
#define BRANCO          0

// Leituras ADC
uint16_t adc_esq;
uint16_t adc_cent;
uint16_t adc_dir;

// Estados dos sensores
uint8_t sensor_esq;
uint8_t sensor_cent;
uint8_t sensor_dir;

// Erro de posição
int8_t erro_linha = 0;

// Estado da deteção
uint8_t estado_linha = LINHA_OK;

void ADC_Init(void)
{
    ADMUX = (1 << REFS0); //Configuração da tensão de referência do ADC -> AREF = AVCC = 5V

    ADCSRA = (1 << ADEN) |  //Ativa o ADC
             (1 << ADPS2)|  //Configuração do prescaler = 64
             (1 << ADPS1);  //Configuração do prescaler = 64

    DIDR0 = (1 << ADC0D) | //Desativação do buffer da entrada analógica de PC0
            (1 << ADC1D) | //Desativação do buffer da entrada analógica de PC1
            (1 << ADC2D);  //Desativação do buffer da entrada analógica de PC2
}

uint16_t Read_ADC(uint8_t canal)
{
    ADMUX = (ADMUX & 0xF0) | (canal & 0x0F); //Seleção do canal do ADC

    ADCSRA |= (1 << ADSC); //Início da conversão

    while (ADCSRA & (1 << ADSC)); //Espera até que a conversão acabe (ADSC = 0)

    return ADC; //Retorna o valor HIGH e LOW do ADC -> ADCH & ADCL (0 - 1023)
}

void Sensores_Read(void)
{
    // Aquisição ADC
    adc_esq  = Read_ADC(0);
    adc_cent = Read_ADC(1);
    adc_dir  = Read_ADC(2);

    // Classificação dos sensores
    sensor_esq = (adc_esq < LIMIAR_ESQ)
                 ? PRETO : BRANCO;  //Se a condição for TRUE -> PRETO / FALSE -> BRANCO

    sensor_cent = (adc_cent < LIMIAR_CENT)
                  ? PRETO : BRANCO;

    sensor_dir = (adc_dir < LIMIAR_DIR)
                 ? PRETO : BRANCO;
}

void Calcular_Erro_Linha(void)
{
    uint8_t padrao;

    // Construção do padrão binário
    padrao = (sensor_esq << 2) |
             (sensor_cent << 1) |
              sensor_dir;

    switch (padrao)
    {
        case 0b100:
            //Torto para a direita
            erro_linha = -2;
            estado_linha = LINHA_OK;
            break;

        case 0b110:
            //Deslocado para a direita
            erro_linha = -1;
            estado_linha = LINHA_OK;
            break;

        case 0b010:
            //Centrado
            erro_linha = 0;
            estado_linha = LINHA_OK;
            break;

        case 0b011:
            //Deslocado para a esquerda
            erro_linha = 1;
            estado_linha = LINHA_OK;
            break;

        case 0b001:
            //Torto para a esquerda
            erro_linha = 2;
            estado_linha = LINHA_OK;
            break;

        case 0b111:
            // Os três sensores detetam preto
            erro_linha = 0;
            estado_linha = INTERSEC;
            break;

        case 0b000:
            // Nenhum sensor deteta a linha
            estado_linha = LINHA_PERDIDA;
            break;

        case 0b101:
            // Padrão não definido na calibração
            estado_linha = PADRAO_INVALIDO;
            break;
    }
}