/**
 * @file    onenet_config.h
 * @brief   OTA 配置文件
 */

#ifndef __ONENET_CONFIG_H__
#define __ONENET_CONFIG_H__

#define OTA_JSON_URL    "http://test100886.oss-cn-wuhan-lr.aliyuncs.com/version.json"

/* ---- 传输方式选择 ---- 0=ESP8266  1=EC800K 4G ---- */
#define TRANSPORT_ESP8266   0
#define TRANSPORT_G4        1
#define OTA_TRANSPORT       TRANSPORT_ESP8266   /* 修改此处切换 */

/* 串口配置 */
#define	 WIFI_USART		USART2

/* WiFi 配置 */
#define WIFI_SSID       "Test1"
#define WIFI_PASSWORD   "12345679"

/*WIFI工作模式选择 WIFI MODE */
#define WIFI_MODE_AUTOSCAN 0				 //扫描附近WIFI手动连接
#define WIFI_MODE_AUTOCONT 1				 //自动连接固定SSID和密码
#define WIFI_MODE       WIFI_MODE_AUTOCONT   /* 修改此处切换 */

/* ---- MQTT 配置 (EMQX) ---- */
#define MQTT_BROKER_HOST    "x7210b68.ala.dedicated.aliyun.emqxcloud.cn"		/* 服务器IP地址			    */
#define MQTT_BROKER_PORT    1883                 								/* MQTT TCP 端口           */
#define MQTT_CLIENT_ID      "water_detector_001"								/* 设备唯一 Client ID      */
#define MQTT_USERNAME       "USER001"         									/* EMQX 认证用户名 ← 改这里 */
#define MQTT_PASSWORD       "USER001"          									/* EMQX 认证密码   ← 改这里 */
#define MQTT_KEEPALIVE      60                  								/* 心跳间隔（秒）           */

/* MQTT 主题 */
#define MQTT_TOPIC_LCD      "detector/001/lcd"
#define MQTT_TOPIC_BUTTON   "detector/001/button"
#define MQTT_TOPIC_STATUS   "detector/001/status"

/* 4G 模块 (EC800K) 配置 */
#define G4_APN          "ctnet"     /* APN，按运营商修改 */

//固件从 W25Q64 的第 4096 字节开始写
#define OTA_FW_ADDR         0x00001000

//最多存 512KB 固件
#define OTA_FW_MAX_SIZE     (512 * 1024)

//W25Q64和W25Q32和W25Q128的扇区大小与页大小是相同的
#define W25Q64_SECTOR_SIZE  4096
#define W25Q64_PAGE_SIZE    256

//写入W25QXX固件信息的位置
#define W25Q64_IOFO_ADDR	0

#define FW_INFO_SIZE            12          // 版本号(4) + 固件长度(4) + CRC32(4) = 12 字节
// 固件头信息偏移
#define INFO_OFFSET_VERSION     (0)      // 4字节，版本号
#define INFO_OFFSET_LENGTH      (4)      // 4字节，固件长度
#define INFO_OFFSET_CRC32       (8)      // 4字节，CRC32校验值


//OTA升级需要传递的参数
//OTA升级标志位以及存放BIN文件SIZE
typedef struct{
	uint32_t OTA_flag;
	uint8_t OTA_ver[16];
	uint32_t Firelen;   //0固定为OTA的大小
    char     md5[33];
}OTA_InfoCB;
#define OTA_INFOCB_SIZE sizeof(OTA_InfoCB)

#define OTA_SET_FLAG	0xAABB1122	//OTA升级标志位，需要写入FLASH


extern OTA_InfoCB OTA_Info;

#endif

/*
1.定义两个全局变量
  ota_json_t g_ota_info;
  OTA_InfoCB OTA_Info;

2.在W25QXX中加入读版本信息函数
void W25QXX_ReadOTAInfo(void)
{
	memset(&OTA_Info,W25Q64_IOFO_ADDR,OTA_INFOCB_SIZE);
	W25QXX_Read((uint8_t *)&OTA_Info, W25Q64_IOFO_ADDR, OTA_INFOCB_SIZE);
}

3.bootloader工程修改：对应芯片的FLASH扇区个数，扇区的大小，FLASH起始位置，B区扇区个数
4.根据B区扇区个数在KEIL中修改起始位置
5.初始化串口
6.调用ESP8266_Init();连接wifi
7.调用OTA_FetchJSON()获取版本信息
if(OTA_FetchJSON(&g_ota_info) == 0)
	{
		memset(&OTA_Info, 0, sizeof(OTA_Info));
		OTA_Info.OTA_flag = OTA_SET_FLAG;
		OTA_Info.Firelen  = g_ota_info.size;
		memcpy(OTA_Info.OTA_ver, g_ota_info.version, sizeof(OTA_Info.OTA_ver));
		memcpy(OTA_Info.md5, g_ota_info.md5, sizeof(OTA_Info.md5));
		LCD_ShowString(0,32,lcddev.width,lcddev.height,16, "Get URL SUCCES        ");
	}

8.调用OTA_DoDownload(&g_ota_info);开始下载并置升级标志位























1.备份以前的版本，恢复旧版本功能								×
2.存入W25QXX的固件信息已经校验完毕，在B区是否还需要一次校验？	  ×
3.使用W25QXX只需划分A,B两区									   √

4.加密：														  √
(1)读出芯片自带的ID号											   
(2)"加密"后写入FLASH，基本不会再改变							   
(3)在新版本中读出加密后的ID号进行解密							   
目的是将芯片与W25QXX进行绑定

5.ui界面
选择WIFI模式
输入WIFI的账号和密码模式

*/
