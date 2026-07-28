#include "OTA.h"
#include "ota_config.h"
#include "esp8266.h"
#include "spi_flash.h"
#include "usart.h"
#include "delay.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

//MD5计算固件完整性
#define MD5_DIGEST_SIZE  16
typedef struct { uint32_t state[4]; uint32_t count[2]; uint8_t buffer[64]; } MD5_CTX;
#define F(x,y,z) (((x)&(y))|((~x)&(z)))
#define G(x,y,z) (((x)&(z))|((y)&(~z)))
#define H(x,y,z) ((x)^(y)^(z))
#define I(x,y,z) ((y)^((x)|(~z)))
#define ROTL(x,n) (((x)<<(n))|((x)>>(32-(n))))
#define FF(a,b,c,d,x,s,ac){(a)+=F(b,c,d)+(x)+(ac);(a)=ROTL(a,s);(a)+=(b);}
#define GG(a,b,c,d,x,s,ac){(a)+=G(b,c,d)+(x)+(ac);(a)=ROTL(a,s);(a)+=(b);}
#define HH(a,b,c,d,x,s,ac){(a)+=H(b,c,d)+(x)+(ac);(a)=ROTL(a,s);(a)+=(b);}
#define II(a,b,c,d,x,s,ac){(a)+=I(b,c,d)+(x)+(ac);(a)=ROTL(a,s);(a)+=(b);}
static void md5_transform(uint32_t s[4], const uint8_t b[64])
{
    uint32_t a=s[0],c=s[1],e=s[2],d=s[3],x[16]; int i;
    for(i=0;i<16;i++)x[i]=(uint32_t)b[i*4]|((uint32_t)b[i*4+1]<<8)|((uint32_t)b[i*4+2]<<16)|((uint32_t)b[i*4+3]<<24);
    FF(a,c,e,d,x[ 0], 7,0xD76AA478);FF(d,a,c,e,x[ 1],12,0xE8C7B756);FF(e,d,a,c,x[ 2],17,0x242070DB);FF(c,e,d,a,x[ 3],22,0xC1BDCEEE);
    FF(a,c,e,d,x[ 4], 7,0xF57C0FAF);FF(d,a,c,e,x[ 5],12,0x4787C62A);FF(e,d,a,c,x[ 6],17,0xA8304613);FF(c,e,d,a,x[ 7],22,0xFD469501);
    FF(a,c,e,d,x[ 8], 7,0x698098D8);FF(d,a,c,e,x[ 9],12,0x8B44F7AF);FF(e,d,a,c,x[10],17,0xFFFF5BB1);FF(c,e,d,a,x[11],22,0x895CD7BE);
    FF(a,c,e,d,x[12], 7,0x6B901122);FF(d,a,c,e,x[13],12,0xFD987193);FF(e,d,a,c,x[14],17,0xA679438E);FF(c,e,d,a,x[15],22,0x49B40821);
    GG(a,c,e,d,x[ 1], 5,0xF61E2562);GG(d,a,c,e,x[ 6], 9,0xC040B340);GG(e,d,a,c,x[11],14,0x265E5A51);GG(c,e,d,a,x[ 0],20,0xE9B6C7AA);
    GG(a,c,e,d,x[ 5], 5,0xD62F105D);GG(d,a,c,e,x[10], 9,0x02441453);GG(e,d,a,c,x[15],14,0xD8A1E681);GG(c,e,d,a,x[ 4],20,0xE7D3FBC8);
    GG(a,c,e,d,x[ 9], 5,0x21E1CDE6);GG(d,a,c,e,x[14], 9,0xC33707D6);GG(e,d,a,c,x[ 3],14,0xF4D50D87);GG(c,e,d,a,x[ 8],20,0x455A14ED);
    GG(a,c,e,d,x[13], 5,0xA9E3E905);GG(d,a,c,e,x[ 2], 9,0xFCEFA3F8);GG(e,d,a,c,x[ 7],14,0x676F02D9);GG(c,e,d,a,x[12],20,0x8D2A4C8A);
    HH(a,c,e,d,x[ 5], 4,0xFFFA3942);HH(d,a,c,e,x[ 8],11,0x8771F681);HH(e,d,a,c,x[11],16,0x6D9D6122);HH(c,e,d,a,x[14],23,0xFDE5380C);
    HH(a,c,e,d,x[ 1], 4,0xA4BEEA44);HH(d,a,c,e,x[ 4],11,0x4BDECFA9);HH(e,d,a,c,x[ 7],16,0xF6BB4B60);HH(c,e,d,a,x[10],23,0xBEBFBC70);
    HH(a,c,e,d,x[13], 4,0x289B7EC6);HH(d,a,c,e,x[ 0],11,0xEAA127FA);HH(e,d,a,c,x[ 3],16,0xD4EF3085);HH(c,e,d,a,x[ 6],23,0x04881D05);
    HH(a,c,e,d,x[ 9], 4,0xD9D4D039);HH(d,a,c,e,x[12],11,0xE6DB99E5);HH(e,d,a,c,x[15],16,0x1FA27CF8);HH(c,e,d,a,x[ 2],23,0xC4AC5665);
    II(a,c,e,d,x[ 0], 6,0xF4292244);II(d,a,c,e,x[ 7],10,0x432AFF97);II(e,d,a,c,x[14],15,0xAB9423A7);II(c,e,d,a,x[ 5],21,0xFC93A039);
    II(a,c,e,d,x[12], 6,0x655B59C3);II(d,a,c,e,x[ 3],10,0x8F0CCC92);II(e,d,a,c,x[10],15,0xFFEFF47D);II(c,e,d,a,x[ 1],21,0x85845DD1);
    II(a,c,e,d,x[ 8], 6,0x6FA87E4F);II(d,a,c,e,x[15],10,0xFE2CE6E0);II(e,d,a,c,x[ 6],15,0xA3014314);II(c,e,d,a,x[13],21,0x4E0811A1);
    II(a,c,e,d,x[ 4], 6,0xF7537E82);II(d,a,c,e,x[11],10,0xBD3AF235);II(e,d,a,c,x[ 2],15,0x2AD7D2BB);II(c,e,d,a,x[ 9],21,0xEB86D391);
    s[0]+=a;s[1]+=c;s[2]+=e;s[3]+=d;
}
static void md5_init(MD5_CTX *ctx)
{
    ctx->state[0]=0x67452301;ctx->state[1]=0xEFCDAB89;
    ctx->state[2]=0x98BADCFE;ctx->state[3]=0x10325476;
    ctx->count[0]=ctx->count[1]=0;
}
static void md5_update(MD5_CTX *ctx, const uint8_t *data, uint32_t len)
{
    uint32_t i,idx,part;
    idx=(ctx->count[0]>>3)&0x3F;
    if((ctx->count[0]+=(len<<3))<(len<<3))ctx->count[1]++;
    ctx->count[1]+=(len>>29);
    part=64-idx;
    if(len>=part){memcpy(&ctx->buffer[idx],data,part);md5_transform(ctx->state,ctx->buffer);
        for(i=part;i+64<=len;i+=64)md5_transform(ctx->state,&data[i]);idx=0;}else{i=0;}
    memcpy(&ctx->buffer[idx],&data[i],len-i);
}
static void md5_final(uint8_t d[16], MD5_CTX *ctx)
{
    uint8_t bits[8];uint32_t idx,pad;int i;
    for(i=0;i<8;i++)bits[i]=(uint8_t)(ctx->count[i>>2]>>((i&3)*8));
    idx=(ctx->count[0]>>3)&0x3F;pad=(idx<56)?(56-idx):(120-idx);
    {uint8_t p=0x80;md5_update(ctx,&p,1);}
    {uint8_t z=0;while(pad-->1)md5_update(ctx,&z,1);}
    md5_update(ctx,bits,8);
    for(i=0;i<4;i++){d[i*4]=ctx->state[i]&0xFF;d[i*4+1]=(ctx->state[i]>>8)&0xFF;
        d[i*4+2]=(ctx->state[i]>>16)&0xFF;d[i*4+3]=(ctx->state[i]>>24)&0xFF;}
}


//OTA 固件下载的缓冲写入
static uint8_t  ota_page[W25Q64_PAGE_SIZE];
static uint16_t ota_page_idx = 0;
static uint32_t ota_fw_addr  = OTA_FW_ADDR;
uint32_t g_last_fw_size = 0;

/**
  * 函    数：从 OneNET API 返回的 JSON 中提取字段值。
  * 参    数：
  * 返 回 值：找不到返回默认值 def  在 json 字符串中搜索 "field":，找到后返回冒号后面的数值
  */
static int32_t json_get_int(const char *json, const char *field, int32_t def)
{
    char search[48];
    const char *pos;
    snprintf(search, sizeof(search), "\"%s\":", field);
    pos = strstr(json, search);
    if (!pos) return def;
    pos = strchr(pos, ':');
    if (!pos) return def;
    pos++;
    while (*pos == ' ' || *pos == '\t') pos++;
    return (int32_t)atol(pos);
}

/**
  * 函    数：搜索 "field":"，把引号之间的内容拷贝到 out
  * 参    数：
  * 返 回 值：找不到则 out 为空字符串
  */
static void json_get_string(const char *json, const char *field, char *out, uint16_t sz)
{
    char search[48];
    const char *pos;
    uint16_t i = 0;
    snprintf(search, sizeof(search), "\"%s\":", field);
    pos = strstr(json, search);
    if (!pos) { out[0]='\0'; return; }
    pos += strlen(search);
    while (*pos == ' ' || *pos == '\t') pos++;   /* skip blanks after : */
    if (*pos == '\"') pos++;                      /* skip opening quote */
    while (*pos && *pos != '\"' && i < sz - 1) out[i++] = *pos++;
    out[i] = '\0';
}

//收字节 → 塞进 ota_page[256] → 攒满 256 字节 → 触发 ota_flush_page()
//重复 256 次接收才对应 1 次 Flash 写操作。
static void ota_flush_page(void)
{
    if (ota_page_idx == 0) return;
    W25QXX_Write_Page(ota_page, ota_fw_addr, ota_page_idx);
    ota_fw_addr  += ota_page_idx;
    ota_page_idx  = 0;
}

//逐字节写入
static void ota_write_byte(uint8_t b)
{
    ota_page[ota_page_idx++] = b;
    if (ota_page_idx >= W25Q64_PAGE_SIZE) ota_flush_page();
}

/**
  * 函    数：擦除指定位置的Flash，OTA_FW_ADDR：起始位置    OTA_FW_MAX_SIZE：最后位置
  */
static void ota_erase_fw_area(void)
{
    uint32_t addr;
    for (addr = OTA_FW_ADDR; addr < (OTA_FW_ADDR + OTA_FW_MAX_SIZE); addr += W25Q64_SECTOR_SIZE)
        W25QXX_Erase_Sector(addr);
    UsartPrintf(USART_DEBUG, "W25QXX擦除成功\n");
}

#define STALL_TIMEOUT  5000   /* 5秒无数据则超时 */
#define TAIL_TOLERANCE  1024  /* 尾部容错：差<1024字节认为成功 */


/**
  * 函    数：直接从URL中下载固件信息
  * 参    数：url：json中解析出来的url链接
  * 返 回 值：0：成功，1：TCP链接服务器失败，2：HTTP GET 请求发送失败 6：数据不完整（收到了 Content-Length 但实际下载量不匹配）
  */
uint8_t OTA_HTTP_Download(const char *url)
{
    char host[128];
    char path[512];
    uint16_t port = 80;
    uint8_t  ret;
    uint32_t totalBody = 0;
    uint8_t  lastProgress = 0;
    uint8_t  got_data;
    uint32_t content_length = 0;
    uint8_t  cl_done = 0;

    //解析URL
    {
        const char *p = url;
        uint16_t hi = 0, pi = 0;

        /* skip http:// */
        if (strncmp(p, "http://", 7) == 0) p += 7;

        /* copy host */
        while (*p && *p != ':' && *p != '/' && hi < sizeof(host) - 1)
            host[hi++] = *p++;
        host[hi] = '\0';

        /* optional port */
        if (*p == ':') {
            p++;
            port = 0;
            while (*p >= '0' && *p <= '9')
                port = port * 10 + (uint16_t)(*p++ - '0');
        }

        /* path (including query string) */
        if (*p == '/') {
            while (*p && pi < sizeof(path) - 1)
                path[pi++] = *p++;
        } else {
            path[pi++] = '/';
        }
        path[pi] = '\0';
    }

    UsartPrintf(USART_DEBUG, "\r\nHTTP download: %s:%d%s\r\n", host, port, path);

    ota_page_idx = 0;
    ota_fw_addr  = OTA_FW_ADDR;
    ota_erase_fw_area();

    /* ---- IPD parser state ---- */
    enum { S_SEEK_PLUS, S_MATCH_IPD, S_READ_LEN, S_READ_DATA } state = S_SEEK_PLUS;
    uint8_t  ipd_match;
    uint16_t ipd_len, ipd_got;

    /* ---- HTTP header parse ---- */
    uint8_t  header_done = 0;
    uint8_t  hdr_seq = 0;

    /* ---- Content-Length extraction ---- */
    uint8_t  cl_match = 0;

    uint16_t stall_cnt = 0;

    /* ---- Send HTTP GET ---- */
    {
        static char httpHdr[512];
        int hdrLen;
        hdrLen = snprintf(httpHdr, sizeof(httpHdr),
            "GET %s HTTP/1.0\r\nHost: %s\r\nConnection: close\r\n\r\n",
            path, host);

        ESP8266_Clear();
        ret = ESP8266_ConnectTCP(host, port);
        if (ret) return 1;
        ret = ESP8266_SendRawPacket((unsigned char *)httpHdr, (unsigned short)hdrLen);
        if (ret) { ESP8266_CloseTCP(); return 2; }
    }

    UsartPrintf(USART_DEBUG, "TCP connected, streaming...\r\n");

    /* ---- Main receive loop ---- */
    while (1)
    {
        uint8_t exit_loop = 0;
        got_data = 0;

        while (rb_tail != rb_head)
        {
            uint8_t c;
            rb_read(c);
            got_data = 1;

            switch (state)
            {
            case S_SEEK_PLUS:
                if (c == '+') { state = S_MATCH_IPD; ipd_match = 0; }
                break;

            case S_MATCH_IPD:
                {
                    static const char ipd[] = "IPD,";
                    if (c == ipd[ipd_match])
                    {
                        if (++ipd_match == 4) { state = S_READ_LEN; ipd_len = 0; }
                    }
                    else state = S_SEEK_PLUS;
                }
                break;

            case S_READ_LEN:
                if (c >= '0' && c <= '9')
                    ipd_len = ipd_len * 10 + (uint16_t)(c - '0');
                else if (c == ':') { state = S_READ_DATA; ipd_got = 0; }
                else               state = S_SEEK_PLUS;
                break;

            case S_READ_DATA:
                {
                    if (!header_done)
                    {
                        /* ---- Content-Length extraction ---- */
                        {
                            static const char cl_tag[] = "Content-Length:";
                            if (c == cl_tag[cl_match]) {
                                cl_match++;
                                if (cl_match == 15) {
                                    /* matched "Content-Length:", skip space */
                                }
                            } else if (cl_match == 15) {
                                if (c == ' ' || c == '\t') {
                                    /* skip whitespace */
                                } else if (c >= '0' && c <= '9') {
                                    content_length = (uint32_t)(c - '0');
                                    cl_match = 16; /* reading value */
                                } else {
                                    cl_match = 0; /* unexpected, reset */
                                }
                            } else if (cl_match == 16) {
                                if (c >= '0' && c <= '9') {
                                    content_length = content_length * 10 + (uint32_t)(c - '0');
                                } else {
                                    cl_done = 1;
                                    cl_match = 0; /* done */
                                    UsartPrintf(USART_DEBUG, "Content-Length: %lu\r\n", content_length);
                                }
                            } else {
                                cl_match = 0;
                            }
                        }

                        /* ---- End of headers ---- */
                        if (c == '\r') {
                            if      (hdr_seq == 0) hdr_seq = 1;
                            else if (hdr_seq == 2) hdr_seq = 3;
                            else                   hdr_seq = 1;
                        } else if (c == '\n') {
                            if      (hdr_seq == 1) hdr_seq = 2;
                            else if (hdr_seq == 3) header_done = 1;
                            else                   hdr_seq = 0;
                        } else hdr_seq = 0;
                    }
                    else
                    {
                        ota_write_byte(c);
                        totalBody++;
                    }

                    if (++ipd_got >= ipd_len) state = S_SEEK_PLUS;
                }
                break;
            }
        }

        /* ---- Exit conditions ---- */
        if (cl_done && totalBody >= content_length) exit_loop = 1;

        /* ---- Progress ---- */
        if (cl_done && totalBody > 0) {
            uint8_t pct = (uint8_t)((totalBody * 100) / content_length);
            if (pct != lastProgress) {
                UsartPrintf(USART_DEBUG, "[%u%%] %lu/%lu\r\n", pct, totalBody, content_length);
                lastProgress = pct;
            }
        }

        if (exit_loop) break;

        Delay_ms(1);

        /* ---- Stall timeout ---- */
        if (got_data) stall_cnt = 0;
        else if (++stall_cnt > STALL_TIMEOUT) {
            UsartPrintf(USART_DEBUG, "Stall (got %lu/%lu)\r\n", totalBody, content_length);
            break;
        }
    }

    ota_flush_page();
    ESP8266_CloseTCP();
    Delay_ms(100);
    ESP8266_Clear();

    g_last_fw_size = totalBody;
    UsartPrintf(USART_DEBUG, "Done: %lu bytes\r\n", totalBody);

    if (cl_done && totalBody == content_length) return 0;
    if (totalBody > 0 && cl_done && (content_length - totalBody) < TAIL_TOLERANCE) {
        UsartPrintf(USART_DEBUG, "Tail tolerated: missing %lu bytes\r\n", content_length - totalBody);
        return 0;
    }
    if (totalBody > 0 && !cl_done) {
        UsartPrintf(USART_DEBUG, "Done (no CL): %lu bytes\r\n", totalBody);
        return 0;
    }
    return 6;
}


/**
  * 函    数：请求.json文件的数据时的缓存区
  * 参    数：url：完整的HTTP URL，用于解析.json，调用时的实参(OTA_JSON_URL)
  * 参    数：body：输出缓冲区，收到的 HTTP 响应 Body 写到这里
  * 参    数：body_len：输出，实际收到的 Body 字节数。可以传 NULL 
  * 参    数：max_len：body 缓冲区的最大容量，防溢出
  * 返 回 值：
  */
static uint8_t http_get_body(const char *url,
                              uint8_t *body, uint16_t *body_len, uint16_t max_len)
{
    char host[128], path[512];
    uint16_t port = 80, total = 0, hi = 0, pi = 0;
    uint8_t  ret;

    /* parse URL */
    {
        const char *p = url;
        if (strncmp(p, "http://", 7) == 0) p += 7;
        while (*p && *p != ':' && *p != '/' && hi < 127) host[hi++] = *p++;
        host[hi] = '\0';
        if (*p == ':') { p++; port = 0; while (*p >= '0' && *p <= '9') port = port * 10 + (uint16_t)(*p++ - '0'); }
        if (*p == '/') { while (*p && pi < 511) path[pi++] = *p++; }
        else           { path[pi++] = '/'; }
        path[pi] = '\0';
    }

    /* IPD state */
    enum { S_SEEK_PLUS, S_MATCH_IPD, S_READ_LEN, S_READ_DATA } state = S_SEEK_PLUS;
    uint8_t  ipd_match, header_done = 0, hdr_seq = 0, cl_done = 0, cl_match = 0;
    uint16_t ipd_len, ipd_got, stall = 0;
    uint32_t cl = 0;

    /* send GET */
    {
        static char hdr[384];
        int hl = snprintf(hdr, sizeof(hdr),
            "GET %s HTTP/1.0\r\nHost: %s\r\nConnection: close\r\n\r\n", path, host);
        ESP8266_Clear();
        ret = ESP8266_ConnectTCP(host, port);
        if (ret) return 1;
        ret = ESP8266_SendRawPacket((unsigned char *)hdr, (unsigned short)hl);
        if (ret) { ESP8266_CloseTCP(); return 2; }
    }

    /* receive */
    while (1) {
        uint8_t exit_loop = 0, got = 0;
        while (rb_tail != rb_head) {
            uint8_t c; rb_read(c); got = 1;
            switch (state) {
            case S_SEEK_PLUS:
                if (c == '+') { state = S_MATCH_IPD; ipd_match = 0; } break;
            case S_MATCH_IPD: {
                static const char ipd[] = "IPD,";
                if (c == ipd[ipd_match]) { if (++ipd_match == 4) { state = S_READ_LEN; ipd_len = 0; } }
                else state = S_SEEK_PLUS;
                break;
            }
            case S_READ_LEN:
                if (c >= '0' && c <= '9') ipd_len = ipd_len * 10 + (uint16_t)(c - '0');
                else if (c == ':') { state = S_READ_DATA; ipd_got = 0; }
                else state = S_SEEK_PLUS;
                break;
            case S_READ_DATA:
                if (!header_done) {
                    /* Content-Length */
                    { static const char ct[] = "Content-Length:";
                      if (c == ct[cl_match]) { cl_match++; }
                      else if (cl_match == 15) {
                          if (c==' '||c=='\t');
                          else if (c>='0'&&c<='9') { cl = (uint32_t)(c-'0'); cl_match=16; }
                          else cl_match=0;
                      } else if (cl_match == 16) {
                          if (c>='0'&&c<='9') cl = cl*10 + (uint32_t)(c-'0');
                          else { cl_done=1; cl_match=0; }
                      } else cl_match=0;
                    }
                    /* \r\n\r\n */
                    if (c=='\r') { if (hdr_seq==0)hdr_seq=1; else if(hdr_seq==2)hdr_seq=3; else hdr_seq=1; }
                    else if (c=='\n') { if (hdr_seq==1)hdr_seq=2; else if(hdr_seq==3)header_done=1; else hdr_seq=0; }
                    else hdr_seq=0;
                } else {
                    if (total < max_len - 1) body[total++] = c;
                }
                if (++ipd_got >= ipd_len) state = S_SEEK_PLUS;
                break;
            }
        }
        if (cl_done && total >= (uint16_t)cl) exit_loop = 1;
        if (exit_loop) break;
        Delay_ms(1);
        if (got) stall = 0; else if (++stall > STALL_TIMEOUT) break;
    }
    body[total] = '\0';
    if (body_len) *body_len = total;
    ESP8266_CloseTCP();
    Delay_ms(100);
    ESP8266_Clear();
    return (total > 0) ? 0 : 5;
}


/**
  * 函    数：从指定的 OTA_JSON_URL 拉取 version.json，解析出固件信息
  * 参    数：info：用于接收数据的结构体
  * 返 回 值：0：成功，1：HTTP 失败，2：服务器返回 err code 或 JSON 字段缺失。
  */
uint8_t OTA_FetchJSON(ota_json_t *info)
{
    static uint8_t buf[1024];
    uint16_t len;
    int32_t code;

    if (info == NULL) return 1;
    memset(info, 0, sizeof(*info));

    UsartPrintf(USART_DEBUG, "\r\nGET %s\r\n", OTA_JSON_URL);

    if (http_get_body(OTA_JSON_URL, buf, &len, sizeof(buf)) != 0) {
        UsartPrintf(USART_DEBUG, "HTTP ERROR\r\n");
        return 1;
    }
    //打印整个返回的json
    //UsartPrintf(USART_DEBUG, "Response (%u bytes):\r\n%s\r\n", len, (char *)buf);

    code = json_get_int((char *)buf, "code", 0);
    //如果服务器返回错误
    if (code != 0) {
        //UsartPrintf(USART_DEBUG, "Server code=%ld\r\n", code);
        return 2;
    }

    /* debug: print raw buffer around "size" */
    {
        //char *s = strstr((char *)buf, "\"size\"");
        //if (s) UsartPrintf(USART_DEBUG, "DEBUG around size: %.60s\r\n", s);
    }

    json_get_string((char *)buf, "version", info->version, sizeof(info->version));
    json_get_string((char *)buf, "url",     info->url,     sizeof(info->url));
    info->size = (uint32_t)json_get_int((char *)buf, "size", 0);
    json_get_string((char *)buf, "md5",     info->md5,     sizeof(info->md5));

    if (info->version[0] == '\0' || info->url[0] == '\0' || info->size == 0) {
        UsartPrintf(USART_DEBUG, "JSON incomplete!\r\n");
        return 2;
    }

    UsartPrintf(USART_DEBUG, " Version : %s\r\n", info->version);
    UsartPrintf(USART_DEBUG, " Size    : %lu bytes\r\n", info->size);
    UsartPrintf(USART_DEBUG, " MD5     : %s\r\n", info->md5);
    UsartPrintf(USART_DEBUG, " URL     : %s\r\n", info->url);

    return 0;
}

/**
  * 函    数：调用OTA_HTTP_Download下载 + OTA_VerifyFirmware校验
  * 参    数：info：调用OTA_FetchJSON所得到的结构体
  * 返 回 值：0：下载 + MD5 校验通过 1：info 为空或缺少 url/size 
  */
uint8_t OTA_DoDownload(ota_json_t *info)
{
    uint8_t ret;

    if (info == NULL || info->url[0] == '\0' || info->size == 0) {
        UsartPrintf(USART_DEBUG, "No JSON info. Press '1' first.\r\n");
        return 1;
    }

    UsartPrintf(USART_DEBUG, "\r\nDownloading %lu bytes...\r\n", info->size);

    //调用OTA_HTTP_Download进行下载
    ret = OTA_HTTP_Download(info->url);
    if (ret != 0) {
        UsartPrintf(USART_DEBUG, "Download failed: %d\r\n", ret);
        return ret;
    }

    UsartPrintf(USART_DEBUG, "Verifying MD5...\r\n");

    //下载完成调用OTA_VerifyFirmware检查固件完整性
    ret = OTA_VerifyFirmware(info->size, info->md5);
    if (ret != 0) {
        UsartPrintf(USART_DEBUG, "MD5 ERROR!\r\n");
        return ret;
    }

    UsartPrintf(USART_DEBUG, "SUCCESS\r\n");
    return 0;
}

/**
  * 函    数：将下载的固件从FLASH中取出，进行MD5校验
  * 参    数：
  * 返 回 值：
  */
uint8_t OTA_VerifyFirmware(uint32_t size, const char *md5)
{
    uint32_t addr;
    uint8_t  buf[128];
    uint8_t  digest[MD5_DIGEST_SIZE];
    char     hex[33];
    MD5_CTX  ctx;
    uint32_t totalRead = 0;

    g_last_fw_size = size;
    UsartPrintf(USART_DEBUG, "Verifying %lu bytes...\r\n", size);

    md5_init(&ctx);

    {
        uint8_t lastPct = 0, pct;
        for (addr = OTA_FW_ADDR; addr < (OTA_FW_ADDR + size); addr += sizeof(buf))
        {
            uint16_t toRead = sizeof(buf);
            if ((addr + toRead) > (OTA_FW_ADDR + size))
                toRead = (uint16_t)(OTA_FW_ADDR + size - addr);
            W25QXX_Read(buf, addr, toRead);
            md5_update(&ctx, buf, toRead);
            totalRead += toRead;
            pct = (uint8_t)((totalRead * 100) / size);
            if (pct != lastPct) { UsartPrintf(USART_DEBUG, "Verify [%u%%]\r\n", pct); lastPct = pct; }
        }
    }

    md5_final(digest, &ctx);

    /* Convert to hex string */
    {
        int i;
        for (i = 0; i < 16; i++)
            snprintf(hex + i * 2, 3, "%02x", digest[i]);
        hex[32] = '\0';
    }

    UsartPrintf(USART_DEBUG, "Computed: %s\r\n", hex);
    UsartPrintf(USART_DEBUG, "Expected: %s\r\n", md5);

    if (strcmp(hex, md5) == 0)
    {
        UsartPrintf(USART_DEBUG, "MD5校验成功r\n");
        return 0;
    }
    else
    {
        UsartPrintf(USART_DEBUG, "MD5校验失败!\r\n");
        return 1;
    }
}



