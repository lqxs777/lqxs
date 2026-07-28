/**
 * @file    main.c
 * @brief   MQTT 连接测试 —— 验证设备能连上 EMQX
 *
 * 测试流程：
 *   1. WiFi 连接
 *   2. MQTT 用户配置
 *   3. MQTT Broker 连接
 *   4. 订阅按键主题
 *   5. 发一条测试消息
 *   6. 主循环等待按键指令
 */

#include "stm32f10x.h"
#include "Delay.h"
#include "usart.h"
#include "esp8266.h"
#include "spi_flash.h"
#include "ota_config.h"
#include <string.h>
#include <stdio.h>


int main(void)
{   
    uint8_t ret;
    /* ---- 1. 系统初始化 ---- */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    Usart1_Init(115200);
    Usart2_Init(115200);   /* ESP8266 通信串口 */
    delay_ms(50);

    MQTT_Init();

    /* ---- 7. Main Loop ---- */
    while (1)
    {
        static uint16_t tick = 0;

        /* 检查按键指令 */
        uint8_t key = ESP8266_MQTT_GetKey();
        if (key != 0)
        {
            UsartPrintf(USART_DEBUG, "\r\n>>> KEY[%d] <<<\r\n\r\n", key);
        }

        /* 每 5 秒上报一次 */
        if (++tick >= 500)   /* 500 * 10ms = 5s */
        {
            tick = 0;
            char buf[100];
            static float temp = 1.0;
            sprintf(buf, "{\"flag\":1,\"ph\":7.2,\"cod\":12.5,\"temp\":%.1f}", temp);
            temp += 0.1;
            ret = ESP8266_MQTT_Publish(MQTT_TOPIC_LCD,buf);
            if (ret)
                UsartPrintf(USART_DEBUG, "[PUB] FAIL\r\n");
            else
                UsartPrintf(USART_DEBUG, "[PUB] OK\r\n");
        }

        if(USART_GetFlagStatus(USART_DEBUG, USART_FLAG_RXNE) != RESET) 
        {
            uint8_t ch = USART_ReceiveData(USART1);
            if(ch == '1')
            {
                ESP8266_MQTT_Disconnect();
            }
        }
        delay_ms(10);
    }
}
