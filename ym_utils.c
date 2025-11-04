/********************************** (C) COPYRIGHT ******************************
 * File Name          : ym_utils.c
 * Author             : kyriechen
 * E-mail             : kyriechen@lilstar.cn
 * Date               : 2025.11.04
 * Copyright (c) 2025 Changzhou Lilstar Internet of Things Technology Co., Ltd
 *******************************************************************************/
#include "ym_utils.h"

static YMODEM_CB_T ymodem_cb = {0};
static YMODEM_STATUS_E ymodem_status = YMODEM_STATUS_MODE_NONE;

uint16_t YmodemCRC16(uint8_t* data, size_t len) {
    uint16_t crc = 0x0000;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
            crc &= 0xFFFF;
        }
    }
    return crc;
}

bool YmodemIsBusy(YMODEM_STATUS_E status) {
    if (ymodem_status == YMODEM_STATUS_MODE_NONE) {
        ymodem_status = status;
        return false;
    } else if (ymodem_status == status) {
        return false;
    }

    return true;
}

void YmodemSetBusy(YMODEM_STATUS_E status) {
    ymodem_status = status;
}

void YmodemSendByte(YMODEM_CMD_E cmd) {
    if (ymodem_cb.SendByte) {
        ymodem_cb.SendByte((uint8_t)cmd);
    }
}

void YmodemSendBuffer(uint8_t* buf, size_t len) {
    if (ymodem_cb.SendBuffer) {
        ymodem_cb.SendBuffer(buf, len);
    }
}

bool YmodemRecvByte(uint8_t* data, size_t timeout) {
    if (ymodem_cb.RecvByte) {
        return ymodem_cb.RecvByte(data, timeout);
    }
    return false;
}

void YmodemRecvCallback(YMODEM_RECV_MESSAGE_T* message) {
    if (ymodem_cb.RecvCallback) {
        ymodem_cb.RecvCallback(message);
    }
}

void YmodemCallback(YMODEM_CB_T cb) {
    ymodem_cb = cb;
}
