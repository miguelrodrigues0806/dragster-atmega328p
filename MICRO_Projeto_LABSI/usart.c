#include <avr/io.h>
#include <avr/interrupt.h>
#include "pinout.h"
#include "usart.h"

#define UBRR_value ((F_CPU/(16UL *9600UL))-1)
volatile char rx_byte = 0;

#define TX_TAM 128   // potência de 2
static volatile char tx_buf[TX_TAM];
static volatile uint8_t tx_in = 0, tx_out = 0;

void usart_inic(void){
	UBRR0H =(uint8_t)(UBRR_value >> 8);
	UBRR0L =(uint8_t)(UBRR_value);
	UCSR0A =0;
	UCSR0B =(1<<RXEN0)|(1<<TXEN0)|(1<<RXCIE0);
	UCSR0C =(1<<UCSZ01)|(1<<UCSZ00);
	
}

ISR(USART_RX_vect){
	rx_byte = UDR0;
}

// Coloca o byte na fila; só espera se a fila estiver cheia.
// Requer interrupções ativas (sei).
void usart_transmit(char dado){
	uint8_t seguinte = (tx_in + 1) & (TX_TAM - 1);
	while(seguinte == tx_out);
	tx_buf[tx_in] = dado;
	tx_in = seguinte;
	UCSR0B |= (1<<UDRIE0);
}

ISR(USART_UDRE_vect){
	if(tx_in == tx_out){
		UCSR0B &= ~(1<<UDRIE0);   // fila vazia
		return;
	}
	UDR0 = tx_buf[tx_out];
	tx_out = (tx_out + 1) & (TX_TAM - 1);
}

void usart_print(const char *str){
	while(*str){
		usart_transmit(*str++);
	}
}