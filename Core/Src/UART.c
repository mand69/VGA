#include "UART.h"
#include "stm32f4xx_gpio.h"
#include "stm32f4xx_rcc.h"
#include "system_stm32f4xx.h"

#define USART_BAUDRATE 115200U

void USART_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;
  RCC_ClocksTypeDef RCC_Clocks;

  SystemCoreClockUpdate();
  RCC_GetClocksFreq(&RCC_Clocks);

  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
  GPIO_Init(GPIOA, &GPIO_InitStructure);
  GPIO_PinAFConfig(GPIOA, GPIO_PinSource2, GPIO_AF_USART2);

  USART2->CR1 = 0;
  USART2->CR2 = 0;
  USART2->CR3 = 0;
  USART2->BRR = (RCC_Clocks.PCLK1_Frequency + USART_BAUDRATE / 2U) /
                USART_BAUDRATE;
  USART2->CR1 = USART_CR1_TE | USART_CR1_UE;
}

void USART_write(const char *msg)
{
  while (*msg != '\0')
  {
    while ((USART2->SR & USART_SR_TXE) == 0)
    {
    }

    USART2->DR = (uint8_t)*msg++;
  }

  while ((USART2->SR & USART_SR_TC) == 0)
  {
  }
}