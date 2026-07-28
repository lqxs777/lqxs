#include "stm32f10x.h"
#include "Delay.h"
#include "usart.h"
#include "esp8266.h"
#include "spi_flash.h"
#include "OTA.h"
#include "ota_config.h"

int main(void)
{
    uint8_t ret;
    ota_json_t g_ota_info;

    /* ---- System Init ---- */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    Usart1_Init(115200);
    Usart2_Init(115200);
    W25QXX_Init();
    Delay_ms(50);

    UsartPrintf(USART_DEBUG, "\r\n================================\r\n");
    UsartPrintf(USART_DEBUG, "  STM32 OTA (JSON + HTTP Download)\r\n");
    UsartPrintf(USART_DEBUG, "================================\r\n");

    /* ---- WiFi Connect ---- */
    UsartPrintf(USART_DEBUG, "WiFi: %s\r\n", WIFI_SSID);
    //ESP8266_ResetIO_Init();
    ESP8266_Init();
    UsartPrintf(USART_DEBUG, "WiFi OK\r\n");
    UsartPrintf(USART_DEBUG, "'1'=Check JSON  '2'=Download  '3'=Dump\r\n");

    /* ---- Main Loop ---- */
    while (1)
    {
        if (USART_GetFlagStatus(USART1, USART_FLAG_RXNE) != RESET)
        {
            uint8_t ch = USART_ReceiveData(USART1);

            if (ch == '1')
            {
                OTA_FetchJSON(&g_ota_info);
            }
            else if (ch == '2')
            {
                ret = OTA_DoDownload(&g_ota_info);
                UsartPrintf(USART_DEBUG, "Result: %d\r\n", ret);
            }


            // else if (ch == '3')
            // {
            //     extern uint32_t g_last_fw_size;
            //     uint32_t size = g_last_fw_size;
            //     uint8_t buf[64];
            //     UsartPrintf(USART_DEBUG, "\r\n=== Flash (%lu bytes) ===\r\n", size);
            //     if (size == 0) {
            //         UsartPrintf(USART_DEBUG, "(nothing downloaded yet)\r\n");
            //     } else {
            //         for (uint32_t addr = 0; addr < size; addr += 16) {
            //             uint8_t n = (size - addr) > 16 ? 16 : (uint8_t)(size - addr);
            //             W25QXX_Read(buf, OTA_FW_ADDR + addr, n);
            //             UsartPrintf(USART_DEBUG, "%04lX: ", addr);
            //             for (uint8_t i = 0; i < n; i++)
            //                 UsartPrintf(USART_DEBUG, "%02X ", buf[i]);
            //             for (uint8_t i = n; i < 16; i++)
            //                 UsartPrintf(USART_DEBUG, "   ");
            //             UsartPrintf(USART_DEBUG, " ");
            //             for (uint8_t i = 0; i < n; i++)
            //                 UsartPrintf(USART_DEBUG, "%c", (buf[i] >= 32 && buf[i] < 127) ? buf[i] : '.');
            //             UsartPrintf(USART_DEBUG, "\r\n");
            //         }
            //     }
            //     UsartPrintf(USART_DEBUG, "=== end ===\r\n");
            // }
        }
        
        Delay_ms(10);
    }
}
