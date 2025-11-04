/********************************** (C) COPYRIGHT ******************************
 * File Name          : ym_send.c
 * Author             : kyriechen
 * E-mail             : kyriechen@lilstar.cn
 * Date               : 2025.11.04
 * Copyright (c) 2025 Changzhou Lilstar Internet of Things Technology Co., Ltd
 *******************************************************************************/
#include "ym_utils.h"
static uint8_t send_index_num = 0;
static uint8_t PacketData[YMODEM_MAX_PACKET_SIZE] = {0};
#define SEND_INDEX_XOR_NUM(num) ((uint8_t)((num) ^ 0xFF))

#define YMODEM_SEND_BUSY() YmodemIsBusy(YMODEM_STATUS_MODE_SEND)

static YMODEM_ERR_E YmodemGetSend(void) {
    uint8_t recv_data = 0;
    static uint32_t count = 0;
    if (YmodemRecvByte(&recv_data, 10000) == false) {
        return YMODEM_TIMEOUT;
    }
    if (recv_data != YMODEM_C) {
        return YMODEM_ERR;
    }
    return YMODEM_OK;
}

static YMODEM_ERR_E YmodemSendHeader(const char* file_name, uint32_t file_size) {
    if (file_name == NULL || file_size == 0) {
        return YMODEM_LIMIT;
    }
    size_t file_name_len = strlen(file_name);
    if (file_name_len > YMODEM_FILE_NAME_LEN - 1 || file_name_len == 0) {
        return YMODEM_LIMIT;
    }

    uint8_t file_buf[YMODEM_FILE_NAME_LEN] = {0};
    strcpy(file_buf, file_name);
    uint8_t file_size_buf[YMODEM_FILE_SIZE_LEN] = {0};
    int file_size_len = snprintf((char*)file_size_buf, YMODEM_FILE_SIZE_LEN, "%d", file_size);
    memset(PacketData, 0, YMODEM_MIN_PACKET_SIZE);

    send_index_num = 0;
    PacketData[YMODEM_INDEX_START] = YMODEM_SOH;
    PacketData[YMODEM_INDEX_NUMBER] = send_index_num;
    PacketData[YMODEM_INDEX_CNUMBER] = SEND_INDEX_XOR_NUM(send_index_num);
    memcpy(&PacketData[YMODEM_INDEX_DATA], file_buf, file_name_len + 1);
    memcpy(&PacketData[YMODEM_INDEX_DATA + file_name_len + 1], file_size_buf, file_size_len + 1);

    uint16_t crc = YmodemCRC16(&PacketData[YMODEM_INDEX_DATA], YMODEM_PACKET_SIZE);
    PacketData[YMODEM_HEADER_SIZE + YMODEM_PACKET_SIZE] = (uint8_t)((crc >> 8) & 0xFF);
    PacketData[YMODEM_HEADER_SIZE + YMODEM_PACKET_SIZE + 1] = (uint8_t)(crc & 0xFF);

    YmodemSendBuffer(PacketData, YMODEM_MIN_PACKET_SIZE);

    uint8_t recv_data;
    if (YmodemRecvByte(&recv_data, 10000) == false) {
        return YMODEM_TIMEOUT;
    }
    if (recv_data != YMODEM_ACK) {
        return YMODEM_ERR;
    }
    if (YmodemRecvByte(&recv_data, 10000) == false) {
        return YMODEM_TIMEOUT;
    }
    if (recv_data != YMODEM_C) {
        return YMODEM_ERR;
    }

    return YMODEM_OK;
}

static YMODEM_ERR_E YmodemSendDataSocket(const uint8_t* data, uint16_t len, bool isEnd) {
    if (data == NULL || len == 0 || len > YMODEM_PACKET_1K_SIZE) {
        return YMODEM_LIMIT;
    }

    uint16_t packet_size = YMODEM_PACKET_SIZE;
    PacketData[YMODEM_INDEX_START] = YMODEM_SOH;

    if (len > YMODEM_PACKET_SIZE) {
        packet_size = YMODEM_PACKET_1K_SIZE;
        PacketData[YMODEM_INDEX_START] = YMODEM_STX;
    }

    send_index_num++;
    send_index_num %= UINT8_MAX;
    PacketData[YMODEM_INDEX_NUMBER] = send_index_num;
    PacketData[YMODEM_INDEX_CNUMBER] = SEND_INDEX_XOR_NUM(send_index_num);
    memset(&PacketData[YMODEM_INDEX_DATA], 0x1A, packet_size);
    memcpy(&PacketData[YMODEM_INDEX_DATA], data, len);

    uint16_t crc = YmodemCRC16(&PacketData[YMODEM_INDEX_DATA], packet_size);
    PacketData[YMODEM_HEADER_SIZE + packet_size] = (uint8_t)((crc >> 8) & 0xFF);
    PacketData[YMODEM_HEADER_SIZE + packet_size + 1] = (uint8_t)(crc & 0xFF);

    YmodemSendBuffer(PacketData, packet_size + YMODEM_OVERHEAD_SIZE);

    uint8_t recv_data;
    if (YmodemRecvByte(&recv_data, 10000) == false) {
        return YMODEM_TIMEOUT;
    }
    if (recv_data != YMODEM_ACK) {
        return YMODEM_ERR;
    }
    if (isEnd == true) {
        YmodemSendByte(YMODEM_EOT);
        if (YmodemRecvByte(&recv_data, 10000) == false) {
            return YMODEM_TIMEOUT;
        }
        if (recv_data != YMODEM_NAK) {
            return YMODEM_ERR;
        }
        YmodemSendByte(YMODEM_EOT);
        if (YmodemRecvByte(&recv_data, 10000) == false) {
            return YMODEM_TIMEOUT;
        }
        if (recv_data != YMODEM_ACK) {
            return YMODEM_ERR;
        }

        if (YmodemRecvByte(&recv_data, 10000) == false) {
            return YMODEM_TIMEOUT;
        }
        if (recv_data != YMODEM_C) {
            return YMODEM_ERR;
        }
    }
    return YMODEM_OK;
}

static YMODEM_ERR_E YmodemSendEND(void) {
    send_index_num = 0;
    PacketData[YMODEM_INDEX_START] = YMODEM_SOH;
    PacketData[YMODEM_INDEX_NUMBER] = send_index_num;
    PacketData[YMODEM_INDEX_CNUMBER] = SEND_INDEX_XOR_NUM(send_index_num);
    memset(&PacketData[YMODEM_INDEX_DATA], 0x00, YMODEM_PACKET_SIZE);
    PacketData[YMODEM_HEADER_SIZE + YMODEM_PACKET_SIZE] = 0x00;
    PacketData[YMODEM_HEADER_SIZE + YMODEM_PACKET_SIZE + 1] = 0x00;

    YmodemSendBuffer(PacketData, YMODEM_MIN_PACKET_SIZE);

    uint8_t recv_data;
    if (YmodemRecvByte(&recv_data, 10000) == false) {
        return YMODEM_TIMEOUT;
    }
    if (recv_data != YMODEM_ACK) {
        return YMODEM_ERR;
    }
    return YMODEM_OK;
}

YMODEM_ERR_E YmodemSendMSG(const char* file_name, uint8_t* data, size_t data_len) {
    if (YMODEM_SEND_BUSY()) {
        return YMODEM_BUSY;
    }
    YMODEM_ERR_E ret = YMODEM_OK;
    if (data_len == 0 || data == NULL) {
        YMODEM_LOG_ERR("YmodemSendMSG Data Error: len=%d\n", data_len);
        ret = YMODEM_LIMIT;
        goto end;
    }

    ret = YmodemGetSend();
    if (ret != YMODEM_OK) {
        YMODEM_LOG_ERR("YmodemGetSend Error: %d\n", ret);
        goto end;
    }

    ret = YmodemSendHeader(file_name, data_len);
    if (ret != YMODEM_OK) {
        YMODEM_LOG_ERR("YmodemSendHeader Error: %d\n", ret);
        goto end;
    }

    ret = YmodemSendDataSocket(data, (uint16_t)data_len, true);
    if (ret != YMODEM_OK) {
        YMODEM_LOG_ERR("YmodemSendDataSocket Error: %d\n", ret);
        goto end;
    }

    ret = YmodemSendEND();
    if (ret != YMODEM_OK) {
        YMODEM_LOG_ERR("YmodemSendEND Error: %d\n", ret);
        goto end;
    }

end:
    YMODEM_STATUS_FREE();
    return ret;
}
