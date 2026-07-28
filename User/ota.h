#ifndef __OTA_H__
#define __OTA_H__

#include "stm32f10x.h"
#include "ota_config.h"

//W25Q64 
#define FW_INFO_STORAGE_ADDR   W25Q64_IOFO_ADDR

//OTA获取json的结构体
typedef struct {
    char     version[16];
	uint32_t version_num;  
    char     url[512];
    uint32_t size;
    char     md5[33];
} ota_json_t;

uint8_t OTA_VerifyFirmware(uint32_t size, const char *md5);
uint8_t OTA_HTTP_Download(const char *url);
uint8_t G4_OTA_HTTP_Download(const char *url);
uint8_t OTA_FetchJSON(ota_json_t *info);
char* OTA_CheckUpdata(void);
uint8_t OTA_DoDownload(void);
void W25QXX_ReadOTAInfo(void);
void OTA_Init(void);
void W25QXX_ReadOTAInfo(void);

uint32_t parse_version_num(const char *version_str);

uint32_t OTA_ReadVersion(void);
uint32_t OTA_ReadLength(void);
uint32_t OTA_ReadCRC32(void);
void OTA_SaveInfo(const ota_json_t *info);

extern ota_json_t g_ota_info;
#endif /* __OTA_H__ */
