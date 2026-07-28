/**
 * @file    usart.c
 * @brief   USART1 (debug) + USART2 (ESP8266 AT commands)
 */

#include "usart.h"
#include "delay.h"
#include <stdarg.h>
#include <string.h>
#include <stdio.h>

/**
  * 函    数：Usart1初始化
  * 参    数：
  * 返 回 值：
  */
void Usart1_Init(unsigned int baud)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB2Periph_GPIOA, ENABLE);
    /* PA9 = TX */
    GPIO_InitTypeDef  gpio_initstruct;
    gpio_initstruct.GPIO_Pin   = GPIO_Pin_9;
    gpio_initstruct.GPIO_Speed = GPIO_Speed_50MHz;
    gpio_initstruct.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &gpio_initstruct);

    /* PA10 = RX */
    gpio_initstruct.GPIO_Pin   = GPIO_Pin_10;
    gpio_initstruct.GPIO_Speed = GPIO_Speed_50MHz;
    gpio_initstruct.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio_initstruct);

    USART_InitTypeDef usart_initstruct;
    USART_DeInit(USART1);
    usart_initstruct.USART_BaudRate            = baud;
    usart_initstruct.USART_WordLength          = USART_WordLength_8b;
    usart_initstruct.USART_StopBits            = USART_StopBits_1;
    usart_initstruct.USART_Parity              = USART_Parity_No;
    usart_initstruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    usart_initstruct.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &usart_initstruct);

    NVIC_InitTypeDef  nvic_initstruct;
    nvic_initstruct.NVIC_IRQChannel                   = USART1_IRQn;
    nvic_initstruct.NVIC_IRQChannelPreemptionPriority  = 0;
    nvic_initstruct.NVIC_IRQChannelSubPriority         = 2;
    nvic_initstruct.NVIC_IRQChannelCmd                 = ENABLE;
    NVIC_Init(&nvic_initstruct);

    USART_Cmd(USART1, ENABLE);
}

/**
  * 函    数：Usart2初始化
  * 参    数：
  * 返 回 值：
  */
void Usart2_Init(unsigned int baud)
{
    
    
    

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    /* PA2 = TX */
    GPIO_InitTypeDef  gpio_initstruct;
    gpio_initstruct.GPIO_Pin   = GPIO_Pin_2;
    gpio_initstruct.GPIO_Speed = GPIO_Speed_50MHz;
    gpio_initstruct.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &gpio_initstruct);
    /* PA3 = RX */
    gpio_initstruct.GPIO_Pin   = GPIO_Pin_3;
    gpio_initstruct.GPIO_Speed = GPIO_Speed_50MHz;
    gpio_initstruct.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio_initstruct);

    USART_InitTypeDef usart_initstruct;
    USART_DeInit(USART2);
    usart_initstruct.USART_BaudRate            = baud;
    usart_initstruct.USART_WordLength          = USART_WordLength_8b;
    usart_initstruct.USART_StopBits            = USART_StopBits_1;
    usart_initstruct.USART_Parity              = USART_Parity_No;
    usart_initstruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    usart_initstruct.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART2, &usart_initstruct);

    NVIC_InitTypeDef  nvic_initstruct;
    nvic_initstruct.NVIC_IRQChannel                   = USART2_IRQn;
    nvic_initstruct.NVIC_IRQChannelPreemptionPriority  = 0;
    nvic_initstruct.NVIC_IRQChannelSubPriority         = 0;
    nvic_initstruct.NVIC_IRQChannelCmd                 = ENABLE;
    NVIC_Init(&nvic_initstruct);

    //配置RXNE中断
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART2, ENABLE);
}
/**
  * 函    数：发送字符串
  * 参    数：USARTx：选择哪个串口  *str：要发送的字符串    len：长度
  * 返 回 值：
  */
void Usart_SendString(USART_TypeDef *USARTx, unsigned char *str, unsigned short len)
{
    unsigned short count = 0;
    for (; count < len; count++)
    {
        USART_SendData(USARTx, *str++);
        while (USART_GetFlagStatus(USARTx, USART_FLAG_TC) == RESET);
    }
}

void UsartPrintf(USART_TypeDef *USARTx, char *fmt, ...)
{
    unsigned char UsartPrintfBuf[296];
    va_list ap;
    unsigned char *pStr = UsartPrintfBuf;

    va_start(ap, fmt);
    vsnprintf((char *)UsartPrintfBuf, sizeof(UsartPrintfBuf), fmt, ap);
    va_end(ap);

    while (*pStr)
    {
        USART_SendData(USARTx, *pStr++);
        while (USART_GetFlagStatus(USARTx, USART_FLAG_TC) == RESET);
    }
}
