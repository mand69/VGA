//--------------------------------------------------------------
// File     : main.c
// Datum    : 30.03.2016
// Version  : 1.0
// Autor    : UB
// mods by	: J.F. van der Bent
// CPU      : STM32F4
// IDE      : CooCox CoIDE 1.7.x
// Module   : CMSIS_BOOT, M4_CMSIS_CORE
// Function : VGA_core DMA LIB 320x240, 8bit color
//--------------------------------------------------------------

#include "main.h"
#include "UART.h"
#include "stm32_ub_vga_screen.h"
#include "script_commands.h"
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

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2|GPIO_Pin_3;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
  GPIO_Init(GPIOA, &GPIO_InitStructure);
  GPIO_PinAFConfig(GPIOA, GPIO_PinSource2, GPIO_AF_USART2);
  GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_USART2);

  USART2->CR1 = 0;
  USART2->CR2 = 0;
  USART2->CR3 = 0;

  USART2->BRR = (RCC_Clocks.PCLK1_Frequency + USART_BAUDRATE / 2U) /
                USART_BAUDRATE;

  USART2->CR1 = USART_CR1_TE | USART_CR1_UE | USART_CR1_RE;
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

int USART_read(void)
{
  if ((USART2->SR & USART_SR_RXNE) == 0)
  {
    return -1;
  }

  return (uint8_t)USART2->DR;
}

static void display_received_char(int received_byte)
{
  if (received_byte < ' ' || received_byte > '~')
  {
    return;
  }

  char text[2] = {(char)received_byte, '\0'};

  API_draw_rectangle(10, 30, 4, 5, VGA_COL_BLUE, 1, 0, 0);
  API_draw_text(10, 30, VGA_COL_WHITE, text, "3x5", 1, 0, 0);
}

int main(void)
{
	SystemInit(); // System speed to 168MHz

	USART_Init();
	USART_write("UART ready\r\n");

	UB_VGA_Screen_Init(); // Init VGA-Screen

	UB_VGA_FillScreen(VGA_COL_BLUE);
  UB_VGA_SetPixel(100, 100, VGA_COL_RED);

  API_draw_text(10, 10, VGA_COL_WHITE, "ABCDEFGHIJKLMNOPQRSTUVWXYZ", "3x5", 1, 0, 0);
  API_draw_text(10, 20, VGA_COL_WHITE, "0123456789!", "3x5", 1, 0, 0);
  while(1)
  {
    int received_byte = USART_read();
    if (received_byte >= 0)
    {
      display_received_char(received_byte);
    }

    __WFI();
  }
}
