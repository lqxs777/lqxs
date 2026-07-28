#include "stm32f10x.h"
#include "esp8266.h"
#include "delay.h"
#include "usart.h"
#include <string.h>
#include <stdio.h>
#include "ota_config.h"

//环形缓冲区（中断写head，主循环读tail，无需关中断）
unsigned char esp8266_buf[RB_SIZE];
volatile uint16_t rb_head  = 0;
volatile uint16_t rb_tail  = 0;
volatile uint32_t rb_total = 0;
volatile uint8_t  rb_ore   = 0;


/**
  * 函    数：定义ESP8266复位IO口
  * 参    数：无
  * 返 回 值：无
  */
void ESP8266_ResetIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RES_RCC, ENABLE);

    GPIO_InitStructure.GPIO_Pin  = RES_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(RES_PORT, &GPIO_InitStructure);

    RST_Out(0);          /* reset low */
    Delay_ms(20);
    RST_Out(1);          /* release reset */
}


/**
  * 函    数：清理缓冲区
  * 参    数：无
  * 返 回 值：无
  */
void ESP8266_Clear(void)
{
    rb_head  = 0;
    rb_tail  = 0;
    rb_total = 0;
    rb_ore   = 0;
}

/**
  * 函    数：等待数据接收稳定
  * 参    数：无
  * 返 回 值：REV_OK表示接收成功，REV_WAIT表示数据仍在接收中
  */
_Bool ESP8266_WaitRecive(void)
{
    static uint32_t last = 0;

    if (rb_head == rb_tail)
        return REV_WAIT;

    if (rb_total == last)                    /* 累计数稳定 → 接收完成 */
    {
        last = 0;
        return REV_OK;                       /* 不碰指针，SendCmd用完会调Clear */
    }

    last = rb_total;                         /* 还在接收中 */
    return REV_WAIT;
}

/**
  * 函    数：ESP8266发送AT指令，并且等待预取的返回值
  * 参    数：无
  * 返 回 值：1表示完成，0表示超时
  */
_Bool ESP8266_SendCmd(char *cmd, char *res)
{
    unsigned char timeOut = 200;
    Usart_SendString(USART2, (unsigned char *)cmd, strlen((const char *)cmd));

    while (timeOut--)
    {
        if (ESP8266_WaitRecive() == REV_OK)
        {
            esp8266_buf[rb_head] = '\0';     /* 锟斤拷时锟斤拷尾锟斤拷strstr */
            if (strstr((const char *)esp8266_buf, res) != NULL)
            {
                ESP8266_Clear();
                return 0;
            }
        }
        Delay_ms(10);
    }
    return 1;
}

/**
  * 函    数：ESP8266发送数据
  * 参    数：无
  * 返 回 值：接收到SEND OK返回1，没接收到返回0
  */
_Bool ESP8266_SendRawPacket(unsigned char *data, unsigned short len)
{
    char cmdBuf[32];

    ESP8266_Clear();
    sprintf(cmdBuf, "AT+CIPSEND=%d\r\n", len);

    if (ESP8266_SendCmd(cmdBuf, ">"))
    {
        UsartPrintf(USART_DEBUG, "CIPSEND prompt not received\r\n");
        return 1;
    }

    Usart_SendString(USART2, data, len);

    if (ESP8266_SendCmd("", "SEND OK"))
    {
        UsartPrintf(USART_DEBUG, "SEND OK not received\r\n");
        return 1;
    }

    return 0;
}

/**
  * 函    数：连接WIFI
  * 参    数：无
  * 返 回 值：无
  */
uint8_t ESP8266_Init(void)
{
    char cmdBuf[128];

    ESP8266_Clear();

    UsartPrintf(USART_DEBUG, "1. AT\r\n");
    while (ESP8266_SendCmd("AT\r\n", "OK"))

    UsartPrintf(USART_DEBUG, "2. CWMODE\r\n");
    while (ESP8266_SendCmd("AT+CWMODE=1\r\n", "OK"))
        Delay_ms(500);

    UsartPrintf(USART_DEBUG, "3. AT+CWDHCP\r\n");
    while (ESP8266_SendCmd("AT+CWDHCP=1,1\r\n", "OK"))
        Delay_ms(500);

    UsartPrintf(USART_DEBUG, "4. CWJAP\r\n");
    sprintf(cmdBuf, "AT+CWJAP=\"%s\",\"%s\"\r\n", WIFI_SSID, WIFI_PASSWORD);
    while (ESP8266_SendCmd(cmdBuf, "GOT IP"))
        Delay_ms(500);

    UsartPrintf(USART_DEBUG, "5. ESP8266 Init OK\r\n");
    Delay_ms(500);

    return 0;
}


/**
  * 函    数：发 AT+CIPSTART="TCP","iot-api.heclouds.com",80，等 CONNECT 返回，OneNET OTA 所有 HTTP 请求的第一步
  * 参    数：无
  * 返 回 值：无
  */
_Bool ESP8266_ConnectTCP(char *ip, unsigned short port)
{
    char cmdBuf[128];

    sprintf(cmdBuf, "AT+CIPSTART=\"TCP\",\"%s\",%d\r\n", ip, port);
    UsartPrintf(USART_DEBUG, "Connecting to %s:%d...\r\n", ip, port);

    if (ESP8266_SendCmd(cmdBuf, "CONNECT"))
    {
        UsartPrintf(USART_DEBUG, "TCP connect failed\r\n");
        return 1;
    }

    UsartPrintf(USART_DEBUG, "TCP connected\r\n");
    return 0;
}

/**
  * 函    数：建立SSL连接
  * 参    数：
  * 返 回 值：
  */
_Bool ESP8266_ConnectSSL(char *host, unsigned short port)
{
    char cmdBuf[128];

    ESP8266_Clear();
    ESP8266_SendCmd("AT+CIPSSLVERSION=2\r\n", "OK");
    ESP8266_Clear();

    ESP8266_Clear();
    if (ESP8266_SendCmd("AT+CIPSSLCCONF=0,0\r\n", "OK") != 0)
        ESP8266_SendCmd("AT+CIPSSLCCONF=0\r\n", "OK");
    ESP8266_Clear();
    Delay_ms(200);

    ESP8266_Clear();
    sprintf(cmdBuf, "AT+CIPSTART=\"SSL\",\"%s\",%d\r\n", host, port);
    if (ESP8266_SendCmd(cmdBuf, "CONNECT") == 0)
        return 0;

    ESP8266_Clear();
    sprintf(cmdBuf, "AT+CIPSTART=0,\"SSL\",\"%s\",%d\r\n", host, port);
    if (ESP8266_SendCmd(cmdBuf, "CONNECT") == 0)
        return 0;

    UsartPrintf(USART_DEBUG, "SSL 连接失败\r\n");
    return 1;
}

/**
  * 函    数：关闭TCP连接
  * 参    数：
  * 返 回 值：
  */
_Bool ESP8266_CloseTCP(void)
{
    UsartPrintf(USART_DEBUG, "关闭TCP连接...\r\n");
    return ESP8266_SendCmd("AT+CIPCLOSE\r\n", "CLOSED");
}



//串口RXNE中断接收ESP8266发送的数据
void USART2_IRQHandler(void)
{

    /* ---- RXNE中断：环形缓冲写入（无需关中断） ---- */
    if (USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)
    {
        uint8_t c = (uint8_t)USART2->DR;       /* 读DR = 清RXNE */

        /* 检查ORE：上次字节没及时读走 */
        if (USART2->SR & USART_SR_ORE)
        {
            rb_ore = 1;                        /* 标记过载 */
            c = (uint8_t)USART2->DR;           /* 读DR清ORE */
        }

        /* 环形缓冲写入 */
        {
            uint16_t next = rb_head + 1;
            if (next >= RB_SIZE) next = 0;
            if (next != rb_tail)               /* 未满 */
            {
                esp8266_buf[rb_head] = c;
                rb_head = next;
                rb_total++;                    /* 累计计数（用于稳定检测） */
            }
            /* else: 满则丢弃 */
        }
    }
}











