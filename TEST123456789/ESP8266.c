#include "stm32f10x.h"
#include "esp8266.h"
#include "delay.h"
#include "usart.h"
#include <string.h>
#include <stdio.h>

//定义WIFI
const char *g_wifi_ssid;
const char *g_wifi_password;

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
    sprintf(cmdBuf, "AT+CWJAP=\"%s\",\"%s\"\r\n", g_wifi_ssid, g_wifi_password);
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



// #define USART2_DMA_BUF_SIZE  2048
// static volatile uint8_t  usart2_dma_buf[USART2_DMA_BUF_SIZE];
// static volatile uint16_t usart2_dma_rx_len;
// static volatile uint8_t  usart2_dma_rx_done;
//
// void ESP8266_SwitchToDMAMode(void)
// {
//     DMA_InitTypeDef d;
//     RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);
//     DMA_DeInit(DMA1_Channel6);
//     d.DMA_PeripheralBaseAddr = (uint32_t)&USART2->DR;
//     d.DMA_MemoryBaseAddr  = (uint32_t)usart2_dma_buf;
//     d.DMA_DIR = DMA_DIR_PeripheralSRC;
//     d.DMA_BufferSize = USART2_DMA_BUF_SIZE;
//     d.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
//     d.DMA_MemoryInc = DMA_MemoryInc_Enable;
//     d.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
//     d.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
//     d.DMA_Mode = DMA_Mode_Normal;
//     d.DMA_Priority = DMA_Priority_VeryHigh;
//     d.DMA_M2M = DMA_M2M_Disable;
//     DMA_Init(DMA1_Channel6, &d);
//     USART_DMACmd(USART2, USART_DMAReq_Rx, ENABLE);
//     USART_ITConfig(USART2, USART_IT_IDLE, ENABLE);
//     USART_ITConfig(USART2, USART_IT_RXNE, DISABLE);
//     DMA_Cmd(DMA1_Channel6, ENABLE);
//     ESP8266_Clear();
// }
//
// static void dma_restart(void)
// {
//     usart2_dma_rx_done = 0;
//     usart2_dma_rx_len = 0;
//     DMA_Cmd(DMA1_Channel6, DISABLE);
//     DMA1_Channel6->CNDTR = USART2_DMA_BUF_SIZE;
//     DMA_Cmd(DMA1_Channel6, ENABLE);
//     USART_ITConfig(USART2, USART_IT_IDLE, ENABLE);
// }
//
// unsigned short ESP8266_RecvDMAChunk(unsigned char *buf, unsigned short bufSize, unsigned short timeoutMs)
// {
//     unsigned short total = 0, elapsed = 0;
//     while (elapsed < timeoutMs && total < bufSize)
//     {
//         if (usart2_dma_rx_done)
//         {
//             usart2_dma_rx_done = 0;
//             {
//                 char *ipd = strstr((char *)usart2_dma_buf, "+IPD,");
//                 if (ipd) {
//                     char *colon = strchr(ipd, ':');
//                     if (colon) {
//                         unsigned char *payload = (unsigned char *)colon + 1;
//                         unsigned short payLen = usart2_dma_rx_len - (unsigned short)(payload - usart2_dma_buf);
//                         /* Parse IPD length for verification */
//                         unsigned short ipdLen = 0; char *p = ipd + 5;
//                         while (*p >= '0' && *p <= '9') { ipdLen = ipdLen * 10 + (*p - '0'); p++; }
//                         if (payLen > ipdLen) payLen = ipdLen;
//                         if (total + payLen > bufSize) payLen = bufSize - total;
//                         memcpy(buf + total, payload, payLen);
//                         total += payLen;
//                     }
//                 } else if (strstr((char *)usart2_dma_buf, "CLOSED")) {
//                     break;
//                 }
//             }
//             dma_restart();
//         }
//         Delay_ms(1); elapsed++;
//     }
//     return total;
// }

//串口RXNE中断接收ESP8266发送的数据
void USART2_IRQHandler(void)
{
    //IDLE模式
    // if (USART_GetITStatus(USART2, USART_IT_IDLE) != RESET)
    // {
    //     volatile uint32_t t = USART2->SR; t = USART2->DR; (void)t;
    //     DMA_Cmd(DMA1_Channel6, DISABLE);
    //     usart2_dma_rx_len = USART2_DMA_BUF_SIZE - DMA_GetCurrDataCounter(DMA1_Channel6);
    //     if (usart2_dma_rx_len > 0) { usart2_dma_rx_done = 1; }
    //     DMA1_Channel6->CNDTR = USART2_DMA_BUF_SIZE;
    //     DMA_Cmd(DMA1_Channel6, ENABLE);
    //     USART_ClearITPendingBit(USART2, USART_IT_IDLE);
    // }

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

/* ---- 连接MQTT专用 ---- */
/**
  * 函    数：配置MQTT用户认证
  * 参    数：clientId: MQTT Client ID (MQTT三元组)
  * 参    数：username: MQTT Username
  * 参    数：password: MQTT Password
  * 返 回 值：OK：成功
  */
uint8_t ESP8266_MQTT_UserConfig(const char *clientId, const char *username, const char *password)
{
    char cmd[256];

    ESP8266_Clear();
    sprintf(cmd, "AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"\r\n",
            clientId, username, password);

    UsartPrintf(USART_DEBUG, "MQTT配置成功\r\n");
    return ESP8266_SendCmd(cmd, "OK");
}

/**
  * 函    数：连接MQTT代理
  * 参    数：broker: 代理的主机名
  * 参    数：port: TCP端口(1883)
  * 返 回 值：
  */
uint8_t ESP8266_MQTT_Connect(const char *broker, uint16_t port)
{
    char cmd[128];

    ESP8266_Clear();
    sprintf(cmd, "AT+MQTTCONN=0,\"%s\",%d,0\r\n", broker, port);

    UsartPrintf(USART_DEBUG, "MQTT连接到端口 %s:%d...\r\n", broker, port);
    return ESP8266_SendCmd(cmd, "OK");
}

/**
  * 函    数：订阅一个MQTT主题
  * 参    数：topic: 完整主题字符串
  * 参    数：qos:  服务质量等级 (0 or 1)
  * 返 回 值：
  */
uint8_t ESP8266_MQTT_Subscribe(const char *topic, uint8_t qos)
{
    char cmd[192];

    ESP8266_Clear();
    sprintf(cmd, "AT+MQTTSUB=0,\"%s\",%d\r\n", topic, qos);

    UsartPrintf(USART_DEBUG, "MQTT订阅主题: %s\r\n", topic);
    return ESP8266_SendCmd(cmd, "OK");
}

/**
  * 函    数：向MQTT主题发布一条消息
  * 参    数：topic: 完整主题字符串
  * 参    数：payload: 消息内容(JSON格式)
  * 参    数：qos:  服务质量等级 (0 or 1)
  * 参    数：retain:  保留标志(0 或 1)
  * 返 回 值：
  */
uint8_t ESP8266_MQTT_Publish(const char *topic, const char *payload, uint8_t qos, uint8_t retain)
{
    char cmd[384];

    ESP8266_Clear();
    sprintf(cmd, "AT+MQTTPUB=0,\"%s\",\"%s\",%d,%d\r\n",
            topic, payload, qos, retain);

    UsartPrintf(USART_DEBUG, "MQTT Publish: %s\r\n", topic);
    return ESP8266_SendCmd(cmd, "OK");
}


/**
  * 函    数：取消订阅MQTT主题
  * 参    数：topic: 完整主题字符串
  * 返 回 值：0：退订, 1：失败
  */
uint8_t ESP8266_MQTT_Unsubscribe(const char *topic)
{
    char cmd[192];

    ESP8266_Clear();
    sprintf(cmd, "AT+MQTTUNSUB=0,\"%s\"\r\n", topic);

    UsartPrintf(USART_DEBUG, "MQTT Unsubscribe: %s\r\n", topic);
    return ESP8266_SendCmd(cmd, "OK");
}

/**
  * 函    数：与MQTT断开连接
  * 返 回 值：1：成功 0：失败
  */
uint8_t ESP8266_MQTT_Disconnect(void)
{
    UsartPrintf(USART_DEBUG, "MQTT断开连接\r\n");
    ESP8266_Clear();
    return ESP8266_SendCmd("AT+MQTTCLEAN=0\r\n", "OK");
}
