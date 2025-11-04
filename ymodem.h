/********************************** (C) COPYRIGHT ******************************
 * File Name          : ymodem.h
 * Author             : kyriechen
 * E-mail             : kyriechen@lilstar.cn
 * Date               : 2025.11.03
 * Copyright (c) 2025 Changzhou Lilstar Internet of Things Technology Co., Ltd
 *******************************************************************************/
#ifndef __YMODEM_H__
#define __YMODEM_H__

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    YMODEM_OK = 0,
    YMODEM_ERR,
    YMODEM_BUSY,
    YMODEM_ABORT,
    YMODEM_TIMEOUT,
    YMODEM_DATA,
    YMODEM_LIMIT,
    YMODEM_OVERLEN,
    YMODEM_CRCERR,
    YMODEM_MAX_STATUS,
} YMODEM_ERR_E;

typedef enum {
    YMODEM_MODE_HEADER = 0,
    YMODEM_MODE_RECV_DATA,
    YMODEM_MODE_RECV_END,
    YMODEM_MODE_FINISH,
    YMODEM_MODE_MAX,
} YMODEM_MODE_E;

typedef enum {
    YMODEM_INDEX_START = 0,
    YMODEM_INDEX_NUMBER,
    YMODEM_INDEX_CNUMBER,
    YMODEM_HEADER_SIZE,
    YMODEM_INDEX_DATA = YMODEM_HEADER_SIZE,
} YMODEM_INDEX_E;

typedef struct {
    YMODEM_MODE_E mode;
    char* file_name;
    size_t file_size;
    size_t pack_num;
    uint8_t* data;
    uint16_t data_len;
} YMODEM_RECV_MESSAGE_T;

#define YMODEM_FILE_NAME_LEN 64
#define YMODEM_FILE_SIZE_LEN 16

#define YMODEM_PACKET_SIZE 128
#define YMODEM_PACKET_1K_SIZE 1024

#define YMODEM_CRC_SIZE 2
#define YMODEM_OVERHEAD_SIZE (YMODEM_HEADER_SIZE + YMODEM_CRC_SIZE)
#define YMODEM_MIN_PACKET_SIZE (YMODEM_PACKET_SIZE + YMODEM_OVERHEAD_SIZE)
#define YMODEM_MAX_PACKET_SIZE (YMODEM_PACKET_1K_SIZE + YMODEM_OVERHEAD_SIZE)

#include "log.h"
#define YMODEM_LOG(fmt, args...) PRINT_DEBUG(fmt, ##args)
#define YMODEM_LOG_ERR(fmt, args...) PRINT_ERR(fmt, ##args)

typedef struct {
    void (*SendBuffer)(uint8_t* data, size_t len);
    void (*SendByte)(uint8_t ch);
    bool (*RecvByte)(uint8_t* data, size_t timeout);
    void (*RecvCallback)(YMODEM_RECV_MESSAGE_T* message);
} YMODEM_CB_T;
void YmodemCallback(YMODEM_CB_T cb);

YMODEM_ERR_E YmodemSendMSG(const char* file_name, uint8_t* data, size_t data_len);

void YmodemStartRecv(void);
void YmodemRecvMSG(uint8_t data);

#ifdef __cplusplus
}
#endif

#endif /* __YMODEM_H__ */
