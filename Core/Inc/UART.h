#ifndef UART_H
#define UART_H

void USART_Init(void);
void USART_write(const char *msg);
// Non-blocking: returns a received byte (0-255), or -1 if none is ready.
int USART_read(void);

#endif
