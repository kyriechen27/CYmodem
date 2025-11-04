/********************************** (C) COPYRIGHT ******************************
 * File Name          : ym_utils.h
 * Author             : kyriechen
 * E-mail             : kyriechen@lilstar.cn
 * Date               : 2025.11.04
 * Copyright (c) 2025 Changzhou Lilstar Internet of Things Technology Co., Ltd
 *******************************************************************************/
#ifndef __YM_UTILS_H__
#define __YM_UTILS_H__

#include "ymodem.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    YMODEM_SOH = 0x01,   /* 128-byte data packet */
    YMODEM_STX = 0x02,   /* 1024-byte data packet */
    YMODEM_EOT = 0x04,   /* end of transmission */
    YMODEM_ACK = 0x06,   /* acknowledge */
    YMODEM_NAK = 0x15,   /* negative acknowledge */
    YMODEM_CAN = 0x18,   /* two of these in succession aborts transfer */
    YMODEM_C = 'C',      /* 'C' == 0x43, request 16-bit CRC */
    YMODEM_ABORT1 = 'A', /* 'A' == 0x41, abort by user */
    YMODEM_ABORT2 = 'a', /* 'a' == 0x61, abort by user */
} YMODEM_CMD_E;

typedef enum {
    YMODEM_STATUS_MODE_NONE = 0,
    YMODEM_STATUS_MODE_SEND,
    YMODEM_STATUS_MODE_RECV,
} YMODEM_STATUS_E;


#define YMODEM_STATUS_FREE() YmodemSetBusy(YMODEM_STATUS_MODE_NONE)

uint16_t YmodemCRC16(uint8_t* data, size_t len);
void YmodemSendByte(YMODEM_CMD_E cmd);
void YmodemSendBuffer(uint8_t* buf, size_t len);
bool YmodemRecvByte(uint8_t* data, size_t timeout);
void YmodemRecvCallback(YMODEM_RECV_MESSAGE_T* message);
bool YmodemIsBusy(YMODEM_STATUS_E status);
void YmodemSetBusy(YMODEM_STATUS_E status);
#ifdef __cplusplus
}
#endif

#endif /* __YM_UTILS_H__ */
