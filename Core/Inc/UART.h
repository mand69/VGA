#ifndef UART_H
#define UART_H

#include <stdint.h>

#define USART_SCRIPT_MAX_LENGTH 4095U

void USART_Init(void);
void USART_write(const char *msg);
void USART_ReceiveDMA_Init(void);
void USART_ProcessDMA(void);

extern char USART_ReceivedScript[USART_SCRIPT_MAX_LENGTH + 1U];
extern volatile uint16_t USART_ReceivedScriptLength;
extern volatile uint8_t USART_ReceivedScriptReady;

#endif
