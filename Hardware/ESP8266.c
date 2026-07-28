#include "stm32f10x.h"
#include "esp8266.h"
#include "delay.h"
#include "usart.h"
#include <string.h>
#include <stdio.h>
#include "ota_config.h"

//���λ��������ж�дhead����ѭ����tail��������жϣ�
unsigned char esp8266_buf[RB_SIZE];
volatile uint16_t rb_head  = 0;
volatile uint16_t rb_tail  = 0;
volatile uint32_t rb_total = 0;
volatile uint8_t  rb_ore   = 0;


/**
  * ��    ��������ESP8266��λIO��
  * ��    ������
  * �� �� ֵ����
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
    delay_ms(200);
    RST_Out(1);          /* release reset */
}


/**
  * ��    ��������������
  * ��    ������
  * �� �� ֵ����
  */
void ESP8266_Clear(void)
{
    rb_head  = 0;
    rb_tail  = 0;
    rb_total = 0;
    rb_ore   = 0;
}

/**
  * ��    �����ȴ����ݽ����ȶ�
  * ��    ������
  * �� �� ֵ��REV_OK��ʾ���ճɹ���REV_WAIT��ʾ�������ڽ�����
  */
_Bool ESP8266_WaitRecive(void)
{
    static uint32_t last = 0;

    if (rb_head == rb_tail)
        return REV_WAIT;

    if (rb_total == last)                    /* �ۼ����ȶ� �� ������� */
    {
        last = 0;
        return REV_OK;                       /* ����ָ�룬SendCmd������Clear */
    }

    last = rb_total;                         /* ���ڽ����� */
    return REV_WAIT;
}

/**
  * ��    ����ESP8266����ATָ����ҵȴ�Ԥȡ�ķ���ֵ
  * ��    ������
  * �� �� ֵ��1��ʾ��ɣ�0��ʾ��ʱ
  */
_Bool ESP8266_SendCmd(char *cmd, char *res)
{
    unsigned char timeOut = 200;
    Usart_SendString(USART2, (unsigned char *)cmd, strlen((const char *)cmd));

    while (timeOut--)
    {
        if (ESP8266_WaitRecive() == REV_OK)
        {
            esp8266_buf[rb_head] = '\0';     /* ��ʱ��β��strstr */
            if (strstr((const char *)esp8266_buf, res) != NULL)
            {
                ESP8266_Clear();
                return 0;
            }
        }
        delay_ms(10);
    }
    return 1;
}

/**
  * ��    ����ESP8266��������
  * ��    ������
  * �� �� ֵ�����յ�SEND OK����1��û���յ�����0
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
  * ��    ��������WIFI
  * ��    ������
  * �� �� ֵ����
  */
uint8_t ESP8266_Init(void)
{
    ESP8266_ResetIO_Init();
    delay_ms(1000);

    char cmdBuf[128];

    ESP8266_Clear();

    UsartPrintf(USART_DEBUG, "1. AT\r\n");
    while (ESP8266_SendCmd("AT\r\n", "OK"))

    UsartPrintf(USART_DEBUG, "2. CWMODE\r\n");
    while (ESP8266_SendCmd("AT+CWMODE=1\r\n", "OK"))
        delay_ms(500);

    UsartPrintf(USART_DEBUG, "3. AT+CWDHCP\r\n");
    while (ESP8266_SendCmd("AT+CWDHCP=1,1\r\n", "OK"))
        delay_ms(500);

    UsartPrintf(USART_DEBUG, "4. CWJAP\r\n");
    sprintf(cmdBuf, "AT+CWJAP=\"%s\",\"%s\"\r\n", WIFI_SSID, WIFI_PASSWORD);
    while (ESP8266_SendCmd(cmdBuf, "GOT IP"))
        delay_ms(500);

    UsartPrintf(USART_DEBUG, "5. ESP8266 Init OK\r\n");
    delay_ms(500);

    return 0;
}


/**
  * ��    ������ AT+CIPSTART="TCP","iot-api.heclouds.com",80���� CONNECT ���أ�OneNET OTA ���� HTTP ����ĵ�һ��
  * ��    ������
  * �� �� ֵ����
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
  * ��    ��������SSL����
  * ��    ����
  * �� �� ֵ��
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
    delay_ms(200);

    ESP8266_Clear();
    sprintf(cmdBuf, "AT+CIPSTART=\"SSL\",\"%s\",%d\r\n", host, port);
    if (ESP8266_SendCmd(cmdBuf, "CONNECT") == 0)
        return 0;

    ESP8266_Clear();
    sprintf(cmdBuf, "AT+CIPSTART=0,\"SSL\",\"%s\",%d\r\n", host, port);
    if (ESP8266_SendCmd(cmdBuf, "CONNECT") == 0)
        return 0;

    UsartPrintf(USART_DEBUG, "SSL ����ʧ��\r\n");
    return 1;
}

/**
  * ��    �����ر�TCP����
  * ��    ����
  * �� �� ֵ��
  */
_Bool ESP8266_CloseTCP(void)
{
    UsartPrintf(USART_DEBUG, "�ر�TCP����...\r\n");
    return ESP8266_SendCmd("AT+CIPCLOSE\r\n", "CLOSED");
}



//����RXNE�жϽ���ESP8266���͵�����
void USART2_IRQHandler(void)
{

    /* ---- RXNE�жϣ����λ���д�루������жϣ� ---- */
    if (USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)
    {
        uint8_t c = (uint8_t)USART2->DR;       /* ��DR = ��RXNE */

        /* ���ORE���ϴ��ֽ�û��ʱ���� */
        if (USART2->SR & USART_SR_ORE)
        {
            rb_ore = 1;                        /* ��ǹ��� */
            c = (uint8_t)USART2->DR;           /* ��DR��ORE */
        }

        /* ���λ���д�� */
        {
            uint16_t next = rb_head + 1;
            if (next >= RB_SIZE) next = 0;
            if (next != rb_tail)               /* δ�� */
            {
                esp8266_buf[rb_head] = c;
                rb_head = next;
                rb_total++;                    /* �ۼƼ����������ȶ���⣩ */
            }
            /* else: ������ */
        }
    }
}


/* ================================================================
 * MQTT 远程控制 (AT+MQTT... 系列指令)
 * ================================================================ */

/**
  * 函    数：MQTT 初始化
  */
void ESP8266_MQTT_Init(void)
{
    ESP8266_Clear();
}


 /**
   * 函    数：配置 MQTT 用户参数
   * 参    数：clientId：客户端标识符(用来给设备起个名字)
   * 参    数：username：用户名
   * 参    数：password：密码
   * 返 回 值：1：成功   0：失败
   */
uint8_t ESP8266_MQTT_UserConfig(const char *clientId,
                                 const char *username,
                                 const char *password)
{
    char cmd[256];
    ESP8266_Clear();
    sprintf(cmd, "AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"\r\n",
            clientId, username, password);
    return ESP8266_SendCmd(cmd, "OK");
}

 /**
   * 函    数：连接 MQTT Broker
   * 参    数：broker：服务器的IP地址
   * 参    数：port：端口号(默认1883)
   * 返 回 值：1：成功
   */
uint8_t ESP8266_MQTT_Connect(const char *broker, uint16_t port)
{
    char cmd[128];
    uint16_t timeOut = 1500;  /* 15s timeout */

    ESP8266_Clear();
    sprintf(cmd, "AT+MQTTCONN=0,\"%s\",%d,0\r\n", broker, port);
    Usart_SendString(USART2, (unsigned char *)cmd, strlen((const char *)cmd));

    while (timeOut--)
    {
        if (rb_head != rb_tail)  /* have data */
        {
            esp8266_buf[rb_head] = '\0';
            if (strstr((const char *)esp8266_buf, "OK") != NULL)
            {
                ESP8266_Clear();
                return 0;
            }
            if (strstr((const char *)esp8266_buf, "ERROR") != NULL)
            {
                UsartPrintf(USART_DEBUG, "MQTT err: %s\r\n", esp8266_buf);
                ESP8266_Clear();
                return 1;
            }
        }
        delay_ms(10);
    }
    esp8266_buf[rb_head] = '\0';
    UsartPrintf(USART_DEBUG, "MQTT timeout: %s\r\n", esp8266_buf);
    return 1;
}


 /**
   * 函    数：订阅主题
   * 参    数：topic：设备相应的主题，在ota_config中修改
   * 返 回 值：1：成功
   */
uint8_t ESP8266_MQTT_Subscribe(const char *topic)
{
    char cmd[192];
    ESP8266_Clear();
    sprintf(cmd, "AT+MQTTSUB=0,\"%s\",0\r\n", topic);
    return ESP8266_SendCmd(cmd, "OK");
}

/**
  * 函    数：发布消息
  *          AT+MQTTPUB=0,"topic","payload",0,0
  */
uint8_t ESP8266_MQTT_Publish(const char *topic, const char *payload)
{
    char cmd[256];
    uint16_t len = (uint16_t)strlen(payload);
    uint16_t timeOut;

    ESP8266_Clear();

    /* AT+MQTTPUBRAW: 先发命令头，收到 '>' 后再发原始 payload */
    sprintf(cmd, "AT+MQTTPUBRAW=0,\"%s\",%d,0,0\r\n", topic, len);
    Usart_SendString(USART2, (unsigned char *)cmd, strlen((const char *)cmd));

    /* 等 '>' */
    timeOut = 200;
    while (timeOut--)
    {
        if (rb_head != rb_tail)
        {
            esp8266_buf[rb_head] = '\0';
            if (strstr((const char *)esp8266_buf, ">") != NULL)
            {
                ESP8266_Clear();
                goto send_data;
            }
            if (strstr((const char *)esp8266_buf, "ERROR") != NULL)
            {
                ESP8266_Clear();
                return 1;
            }
        }
        delay_ms(10);
    }
    return 1;

send_data:
    /* 发原始 payload，不含任何转义 */
    Usart_SendString(USART2, (unsigned char *)payload, len);

    /* 等 OK */
    timeOut = 200;
    while (timeOut--)
    {
        if (rb_head != rb_tail)
        {
            esp8266_buf[rb_head] = '\0';
            if (strstr((const char *)esp8266_buf, "OK") != NULL)
            {
                ESP8266_Clear();
                return 0;
            }
            if (strstr((const char *)esp8266_buf, "ERROR") != NULL)
            {
                ESP8266_Clear();
                return 1;
            }
        }
        delay_ms(10);
    }
    return 1;
}

/**
  * 函    数：断开 MQTT 连接
  */
uint8_t ESP8266_MQTT_Disconnect(void)
{
    char cmd[32];
    uint16_t timeOut = 200;

    ESP8266_Clear();
    sprintf(cmd, "AT+MQTTCLEAN=0\r\n");
    Usart_SendString(USART2, (unsigned char *)cmd, strlen((const char *)cmd));

    while (timeOut--)
    {
        if (rb_head != rb_tail)
        {
            esp8266_buf[rb_head] = '\0';
            if (strstr((const char *)esp8266_buf, "OK") != NULL)
            {
                ESP8266_Clear();
                return 0;
            }
        }
        delay_ms(10);
    }
    return 1;
}

/**
  * 函    数：状态机解析 +MQTTSUBRECV:，返回按键值（参考 OTA.c IPD 状态机）
  *          格式: +MQTTSUBRECV:0,"topic",len,{"key":N}
  * 返 回 值：0=无消息，1~9=按键值
  */
uint8_t ESP8266_MQTT_GetKey(void)
{
    uint8_t c;
    /* 匹配 "MQTTSUBRECV:" 用，一共 12 个字符 */
    static const char tag[] = "MQTTSUBRECV:";

    /* 匹配 "key": 用，一共 4 个字符 */
    static const char key_tag[] = "key\":";

    /* 持久状态 */
    static uint8_t state  = 0;
    static uint8_t match  = 0;
    static uint16_t len   = 0;
    static uint16_t got   = 0;

    while (rb_tail != rb_head)
    {
        rb_read(c);

        switch (state)
        {
        /* ---- S_SEEK_PLUS: 等 '+' ---- */
        case 0:
            if (c == '+') { state = 1; match = 0; }
            break;

        /* ---- S_MATCH: 匹配 "MQTTSUBRECV:" (12字符) ---- */
        case 1:
            if (c == tag[match])
            {
                if (++match == 12) state = 2;  /* 匹配完，跳过 LinkID */
            }
            else state = 0;
            break;

        /* ---- 跳过 LinkID "N," 直到 ',' ---- */
        case 2:
            if (c == ',') state = 3;
            break;

        /* ---- 跳过 topic '"'...'"' ---- */
        case 3:
            if (c == '"') state = 4;  /* 等引号 */
            break;
        case 4:
            if (c == '"') state = 5;  /* topic 结束，等 ',' */
            break;

        /* ---- 等 ',' ---- */
        case 5:
            if (c == ',') { state = 6; len = 0; }
            break;

        /* ---- S_READ_LEN: 读 payload 长度 ---- */
        case 6:
            if (c >= '0' && c <= '9')
                len = len * 10 + (uint16_t)(c - '0');
            else if (c == ',')
                { state = 7; got = 0; match = 0; }
            else
                state = 0;
            break;

        /* ---- S_READ_DATA: 在 payload 中匹配 "key": ---- */
        case 7:
            {
                if (++got >= len)
                {
                    /* payload 读完，没找到 key */
                    state = 0;
                    break;
                }

                if (c == key_tag[match])
                {
                    if (++match >= 5)  /* "key": 共 5 字符 */
                        state = 8;      /* 下一个字符就是数字 */
                }
                else
                    match = (c == 'k') ? 1 : 0;
            }
            break;

        /* ---- 读按键数字 ---- */
        case 8:
            if (c >= '1' && c <= '9')
            {
                state = 0;
                return (uint8_t)(c - '0');
            }
            state = 0;  /* 不是数字，放弃 */
            break;

        default:
            state = 0;
            break;
        }
    }

    return 0;
}

/**
  * 函    数：连接Broker服务器，并且订阅自己相应的topic
  * 参    数：无
  * 返 回 值：0：成功
  */
void MQTT_Init(void)
{

    uint8_t ret;
    UsartPrintf(USART_DEBUG, "  MQTT Connection Test\r\n");
    ESP8266_Init();
    UsartPrintf(USART_DEBUG, "WiFi Init OK\r\n\r\n");
    //配置MQTT的clientid，用户名，密码
    ret = ESP8266_MQTT_UserConfig(MQTT_CLIENT_ID, MQTT_USERNAME, MQTT_PASSWORD);
    if (ret) 
    {
        UsartPrintf(USART_DEBUG, "User config FAIL! ret=%d\r\n", ret);
        while (1);
    }
    UsartPrintf(USART_DEBUG, "User config OK\r\n\r\n");
    //连接MQTT的服务器
    UsartPrintf(USART_DEBUG, "Connecting to %s:%d ...\r\n", MQTT_BROKER_HOST, MQTT_BROKER_PORT);
    ret = ESP8266_MQTT_Connect(MQTT_BROKER_HOST, MQTT_BROKER_PORT);
    if (ret) 
    {
        UsartPrintf(USART_DEBUG, "Broker connect FAIL! ret=%d\r\n", ret);
        while (1);
    }
    UsartPrintf(USART_DEBUG, "Broker connect OK\r\n\r\n");

    //订阅设备相应的topic
    UsartPrintf(USART_DEBUG, "Subscribe: %s\r\n", MQTT_TOPIC_BUTTON);
    ret = ESP8266_MQTT_Subscribe(MQTT_TOPIC_BUTTON);
    if (ret) 
    {
        UsartPrintf(USART_DEBUG, "Subscribe FAIL! ret=%d\r\n", ret);
        while (1);
    }
    UsartPrintf(USART_DEBUG, "Subscribe OK\r\n\r\n");

}
