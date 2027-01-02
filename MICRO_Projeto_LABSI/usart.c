#include <avr/io.h>
#include <avr/interrupt.h>
#include "pinout.h"
#include "usart.h"

#define CMD_BUF_SIZE 24

static volatile char rx_buf[CMD_BUF_SIZE];
static volatile uint8_t rx_idx = 0;
static volatile uint8_t cmd_pronto = 0;

#define UBRR_value ((F_CPU/(16UL *9600UL))-1)
//define UBRR_value ((F_CPU/(16UL * 57600UL))-1)
volatile char rx_byte = 0;

void usart_inic(void){
	UBRR0H =(uint8_t)(UBRR_value >> 8);
	UBRR0L =(uint8_t)(UBRR_value);
	UCSR0A =0;
	UCSR0B =(1<<RXEN0)|(1<<TXEN0)|(1<<RXCIE0);
	UCSR0C =(1<<UCSZ01)|(1<<UCSZ00);
	
}

ISR(USART_RX_vect){
	char c = UDR0;
	
	if(cmd_pronto) return; //ignora até o main ler o comando anterior
	
	if(c == '\n' || c== '\r')
	{
		if(rx_idx >0)
		{
			rx_buf[rx_idx] = '\0';
			cmd_pronto = 1;
			rx_idx = 0;
		}
	}
	else if (rx_idx <(CMD_BUF_SIZE -1))
	{
		rx_buf[rx_idx++] = c;
	}
}

uint8_t usart_ler_comando(char *dest, uint8_t max_len)
{
	if(!cmd_pronto) return 0;
	
	uint8_t i = 0;
	while(i<(max_len -1) && rx_buf[i] != '\0')
	{
		dest[i] = rx_buf[i];
		i++;
	}
	dest[i] = '\0';
	cmd_pronto = 0;
	return 1;
}

void usart_transmit(char dado){
	while(!(UCSR0A&(1<<UDRE0)));
	UDR0=dado;
	
	
}

void usart_print(const char *str){
	while(*str){
		usart_transmit(*str++);
	}
}