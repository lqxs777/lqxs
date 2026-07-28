#ifndef __OTA_H__
#define __OTA_H__

#include "stm32f10x.h"
//固件从 W25Q64 的第 4096 字节开始写
#define OTA_FW_ADDR         0x00001000
//最多存 512KB 固件
#define OTA_FW_MAX_SIZE     (512 * 1024)

#define W25Q64_SECTOR_SIZE  4096
#define W25Q64_PAGE_SIZE    256

//OTA获取的json存入的结构体
typedef struct {
    char     version[16];
    char     url[512];
    uint32_t size;
    char     md5[33];
} ota_json_t;

uint8_t OTA_VerifyFirmware(uint32_t size, const char *md5);
uint8_t OTA_HTTP_Download(const char *url);
uint8_t OTA_FetchJSON(ota_json_t *info);
uint8_t OTA_DoDownload(ota_json_t *info);


#endif /* __OTA_H__ */
