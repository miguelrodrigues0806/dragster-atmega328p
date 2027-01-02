
#ifndef USART_H_
#define USART_H_



void usart_inic(void);
void usart_transmit(char dado);
void usart_print(const char *str);
uint8_t usart_ler_comando(char *dest, uint8_t max_len);


#endif /* USART_H_ */