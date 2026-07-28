#ifndef _ESP8266_H_
#define _ESP8266_H_

#include "stm32f10x.h"

//ESP8266��λ����
#define RES_RCC     RCC_APB2Periph_GPIOA
#define RES_PORT    GPIOA
#define RES_PIN     GPIO_Pin_1

#define RST_Out(n)  GPIO_WriteBit(RES_PORT, RES_PIN, (BitAction)n)

/* AT response flags */
#define REV_OK      0
#define REV_WAIT    1

/* ���λ��������ж�дhead����ѭ����tail��������жϣ� */
#define RB_SIZE         4096
extern unsigned char esp8266_buf[RB_SIZE];
extern volatile uint16_t rb_head;    /* ISRд��λ�� */
extern volatile uint16_t rb_tail;    /* ��ѭ����ȡλ�� */
extern volatile uint32_t rb_total;   /* �ۼƽ����ֽ����������ȶ���⣩ */
extern volatile uint8_t  rb_ore;     /* ���ر�־��1=������ORE���ֽ� */
#define rb_available()  ((uint16_t)(rb_head - rb_tail))  /* �ɶ��ֽ��� */
#define rb_read(c)      do { (c) = esp8266_buf[rb_tail++]; if (rb_tail >= RB_SIZE) rb_tail = 0; } while(0)

//wifi����(�������)
extern const char *g_wifi_ssid;
extern const char *g_wifi_password;


void ESP8266_ResetIO_Init(void);
uint8_t ESP8266_Init(void);
void ESP8266_Clear(void);
_Bool ESP8266_SendCmd(char *cmd, char *res);
void ESP8266_SendData(unsigned char *data, unsigned short len);
_Bool ESP8266_SendRawPacket(unsigned char *data, unsigned short len);
_Bool ESP8266_ConnectTCP(char *ip, unsigned short port);
_Bool ESP8266_ConnectSSL(char *host, unsigned short port);
_Bool ESP8266_CloseTCP(void);

/* ---- MQTT 专用（华为云等平台）---- */
uint8_t ESP8266_MQTT_UserConfig(const char *clientId, const char *username, const char *password);
uint8_t ESP8266_MQTT_Connect(const char *broker, uint16_t port);
uint8_t ESP8266_MQTT_Subscribe(const char *topic, uint8_t qos);
uint8_t ESP8266_MQTT_Publish(const char *topic, const char *payload, uint8_t qos, uint8_t retain);
uint8_t ESP8266_MQTT_Unsubscribe(const char *topic);
uint8_t ESP8266_MQTT_Disconnect(void);

// /* DMA bulk receive for firmware download */
// void ESP8266_SwitchToDMAMode(void);
// unsigned short ESP8266_RecvDMAChunk(unsigned char *buf, unsigned short bufSize, unsigned short timeoutMs);

#endif
