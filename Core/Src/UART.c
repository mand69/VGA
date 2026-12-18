#include "UART.h"
#include "stm32f4xx_dma.h"
#include "stm32f4xx_gpio.h"
#include "stm32f4xx_rcc.h"
#include "system_stm32f4xx.h"

#define USART_BAUDRATE 115200U
#define USART_DMA_BUFFER_SIZE 2048U

static volatile uint8_t usart_dma_buffer[USART_DMA_BUFFER_SIZE];
static volatile uint8_t usart_dma_error;
static volatile uint32_t usart_dma_wrap_count;
static uint32_t usart_dma_read_count;
static char usart_message_buffer[USART_SCRIPT_MAX_LENGTH + 1U];
static uint16_t usart_message_length;
static uint8_t usart_message_error;

char USART_ReceivedScript[USART_SCRIPT_MAX_LENGTH + 1U];
volatile uint16_t USART_ReceivedScriptLength;
volatile uint8_t USART_ReceivedScriptReady;

void USART_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;
  RCC_ClocksTypeDef RCC_Clocks;

  SystemCoreClockUpdate();
  RCC_GetClocksFreq(&RCC_Clocks);

  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3;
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

void USART_ReceiveDMA_Init(void)
{
  DMA_InitTypeDef DMA_InitStructure;
  volatile uint32_t status;

  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1, ENABLE);
  DMA_DeInit(DMA1_Stream5);
  while (DMA_GetCmdStatus(DMA1_Stream5) != DISABLE)
  {
  }

  DMA_ClearFlag(DMA1_Stream5,
                DMA_FLAG_FEIF5 | DMA_FLAG_DMEIF5 | DMA_FLAG_TEIF5 |
                DMA_FLAG_HTIF5 | DMA_FLAG_TCIF5);

  DMA_StructInit(&DMA_InitStructure);
  DMA_InitStructure.DMA_Channel = DMA_Channel_4;
  DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&USART2->DR;
  DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)usart_dma_buffer;
  DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory;
  DMA_InitStructure.DMA_BufferSize = USART_DMA_BUFFER_SIZE;
  DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
  DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
  DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
  DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
  DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;
  DMA_InitStructure.DMA_Priority = DMA_Priority_High;
  DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;
  DMA_Init(DMA1_Stream5, &DMA_InitStructure);

  usart_dma_wrap_count = 0U;
  usart_dma_read_count = 0U;
  DMA_ITConfig(DMA1_Stream5,
               DMA_IT_HT | DMA_IT_TC | DMA_IT_TE | DMA_IT_DME, ENABLE);
  NVIC_ClearPendingIRQ(DMA1_Stream5_IRQn);
  NVIC_EnableIRQ(DMA1_Stream5_IRQn);

  status = USART2->SR;
  status = USART2->DR;
  (void)status;

  NVIC_ClearPendingIRQ(USART2_IRQn);
  NVIC_EnableIRQ(USART2_IRQn);
  USART2->CR1 |= USART_CR1_IDLEIE;
  DMA_Cmd(DMA1_Stream5, ENABLE);
  USART2->CR3 |= USART_CR3_DMAR;
}

void USART2_IRQHandler(void)
{
  if ((USART2->SR & USART_SR_IDLE) != 0U)
  {
    volatile uint32_t status = USART2->DR;
    (void)status;
    __SEV();
  }
}

void DMA1_Stream5_IRQHandler(void)
{
  if (DMA_GetITStatus(DMA1_Stream5, DMA_IT_HTIF5) != RESET)
  {
    DMA_ClearITPendingBit(DMA1_Stream5, DMA_IT_HTIF5);
  }
  if (DMA_GetITStatus(DMA1_Stream5, DMA_IT_TCIF5) != RESET)
  {
    DMA_ClearITPendingBit(DMA1_Stream5, DMA_IT_TCIF5);
    usart_dma_wrap_count++;
  }
  if (DMA_GetITStatus(DMA1_Stream5, DMA_IT_TEIF5) != RESET)
  {
    DMA_ClearITPendingBit(DMA1_Stream5, DMA_IT_TEIF5);
    usart_dma_error = 1U;
  }
  if (DMA_GetITStatus(DMA1_Stream5, DMA_IT_DMEIF5) != RESET)
  {
    DMA_ClearITPendingBit(DMA1_Stream5, DMA_IT_DMEIF5);
    usart_dma_error = 1U;
  }
  __SEV();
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

static uint32_t usart_dma_total_written(void)
{
  uint32_t wraps_before;
  uint32_t wraps_after;
  uint16_t remaining;

  do
  {
    wraps_before = usart_dma_wrap_count;
    remaining = DMA_GetCurrDataCounter(DMA1_Stream5);
    wraps_after = usart_dma_wrap_count;
  }
  while (wraps_before != wraps_after);

  return wraps_before * USART_DMA_BUFFER_SIZE +
         (USART_DMA_BUFFER_SIZE - remaining);
}

static void process_received_byte(uint8_t received_byte)
{
  if (received_byte == '\r' || received_byte == '\n')
  {
    if (usart_message_error == 0U && usart_message_length > 0U)
    {
      for (uint16_t i = 0U; i < usart_message_length; i++)
      {
        USART_ReceivedScript[i] = usart_message_buffer[i];
      }
      USART_ReceivedScript[usart_message_length] = '\0';
      USART_ReceivedScriptLength = usart_message_length;
      USART_ReceivedScriptReady = 1U;
    }

    usart_message_length = 0U;
    usart_message_error = 0U;
  }
  else if (received_byte == '\b' || received_byte == 127U)
  {
    if (usart_message_error == 0U && usart_message_length > 0U)
    {
      usart_message_length--;
    }
  }
  else if (received_byte >= ' ' && received_byte <= '~' &&
           usart_message_error == 0U)
  {
    if (usart_message_length < USART_SCRIPT_MAX_LENGTH)
    {
      usart_message_buffer[usart_message_length++] = (char)received_byte;
    }
    else
    {
      usart_message_error = 1U;
    }
  }
}

void USART_ProcessDMA(void)
{
  if (usart_dma_error != 0U)
  {
    USART2->CR3 &= ~USART_CR3_DMAR;
    DMA_Cmd(DMA1_Stream5, DISABLE);
    while (DMA_GetCmdStatus(DMA1_Stream5) != DISABLE)
    {
    }
    usart_dma_error = 0U;
    usart_message_length = 0U;
    usart_message_error = 0U;
    USART_ReceiveDMA_Init();
  }

  uint32_t dma_write_count = usart_dma_total_written();
  uint32_t available = dma_write_count - usart_dma_read_count;

  if (available > USART_DMA_BUFFER_SIZE)
  {
    usart_dma_read_count = dma_write_count - USART_DMA_BUFFER_SIZE;
    usart_message_length = 0U;
    usart_message_error = 0U;
  }

  while (usart_dma_read_count != dma_write_count)
  {
    uint8_t received_byte =
        usart_dma_buffer[usart_dma_read_count % USART_DMA_BUFFER_SIZE];
    usart_dma_read_count++;
    process_received_byte(received_byte);
  }
}
