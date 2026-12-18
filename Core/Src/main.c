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
#include "system_stm32f4xx.h"

#define UART_DISPLAY_COLUMNS 77U
#define UART_DISPLAY_ROWS 26U
#define UART_DISPLAY_ROW_HEIGHT 8U
#define UART_DISPLAY_TOP 30U

static uint16_t uart_display_row;

static void display_text_row(const char *text, uint16_t length)
{
  char display_line[UART_DISPLAY_COLUMNS + 1U];
  int y = UART_DISPLAY_TOP + (int)(uart_display_row * UART_DISPLAY_ROW_HEIGHT);

  for (uint16_t i = 0U; i < length; i++)
  {
    display_line[i] = text[i];
  }
  display_line[length] = '\0';

  API_draw_rectangle(10, y, 309, 7, VGA_COL_BLUE, 1, 0, 0);
  API_draw_text(10, y, VGA_COL_WHITE, display_line, "3x5", 1, 0, 0);

  uart_display_row = (uint16_t)((uart_display_row + 1U) % UART_DISPLAY_ROWS);
}

static void display_received_message(const char *message, uint16_t length)
{
  uint16_t line_count =
      (uint16_t)((length + UART_DISPLAY_COLUMNS - 1U) / UART_DISPLAY_COLUMNS);
  uint16_t first_line =
      line_count > UART_DISPLAY_ROWS ? line_count - UART_DISPLAY_ROWS : 0U;

  for (uint16_t line = first_line; line < line_count; line++)
  {
    uint16_t offset = (uint16_t)(line * UART_DISPLAY_COLUMNS);
    uint16_t line_length = (uint16_t)(length - offset);
    if (line_length > UART_DISPLAY_COLUMNS)
    {
      line_length = UART_DISPLAY_COLUMNS;
    }

    display_text_row(&message[offset], line_length);
  }
}

int main(void)
{
	SystemInit(); // System speed to 168MHz

	UB_VGA_Screen_Init(); // Init VGA-Screen

	UB_VGA_FillScreen(VGA_COL_BLUE);
  UB_VGA_SetPixel(100, 100, VGA_COL_RED);

  API_draw_text(10, 10, VGA_COL_WHITE, "ABCDEFGHIJKLMNOPQRSTUVWXYZ", "3x5", 1, 0, 0);
  API_draw_text(10, 20, VGA_COL_WHITE, "0123456789!", "3x5", 1, 0, 0);

  USART_ReceivedScriptLength = 0U;
  USART_ReceivedScriptReady = 0U;
  uart_display_row = 0U;
  USART_Init();
  USART_ReceiveDMA_Init();
  USART_write("UART ready - send messages ending in CR/LF\r\n");

  while(1)
  {
    __WFE();
    USART_ProcessDMA();

    if (USART_ReceivedScriptReady != 0U)
    {
      USART_ReceivedScriptReady = 0U;
      display_received_message(USART_ReceivedScript,
                               USART_ReceivedScriptLength);
    }
  }
}
