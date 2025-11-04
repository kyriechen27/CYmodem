/********************************** (C) COPYRIGHT ******************************
 * File Name          : ym_recv.c
 * Author             : kyriechen
 * E-mail             : kyriechen@lilstar.cn
 * Date               : 2025.11.04
 * Copyright (c) 2025 Changzhou Lilstar Internet of Things Technology Co., Ltd
 *******************************************************************************/
#include "ym_utils.h"

static char YMODEM_FILE_NAME[YMODEM_FILE_NAME_LEN] = {0};
static size_t YMODEM_FILE_SIZE = 0;
#define YMODEM_RECV_BUSY() YmodemIsBusy(YMODEM_STATUS_MODE_RECV)
#define YMODEM_ERROR_COUNT_MAX 5
static uint8_t YMODEM_LAST_PACKET_NUM = 0;

static void YmodemSendError(void) {
    uint8_t i;
    for (i = 0; i < YMODEM_ERROR_COUNT_MAX; i++) {
        YmodemSendByte(YMODEM_CAN);
    }
    YMODEM_STATUS_FREE();
}

void YmodemStartRecv(void) {
    YmodemSendByte(YMODEM_C);
}

static YMODEM_ERR_E YmodemRecvHeader(uint8_t* data, size_t len) {
    if (data == NULL || len == 0) {
        return YMODEM_LIMIT;
    }

    uint16_t crc = YmodemCRC16(&data[YMODEM_INDEX_DATA], YMODEM_PACKET_SIZE);
    uint16_t recv_crc = (uint16_t)(data[YMODEM_INDEX_DATA + YMODEM_PACKET_SIZE] << 8) |
                        (uint16_t)(data[YMODEM_INDEX_DATA + YMODEM_PACKET_SIZE + 1] & 0xFF);
    if (crc != recv_crc) {
        YMODEM_LOG_ERR("CRC Error: crc=%04X recv crc=%04X\n", crc, recv_crc);
        return YMODEM_CRCERR;
    }
    memset(YMODEM_FILE_NAME, 0, sizeof(YMODEM_FILE_NAME));

    int ret = sscanf((const char*)&data[YMODEM_INDEX_DATA], "%s", YMODEM_FILE_NAME);
    size_t file_name_len = strlen(YMODEM_FILE_NAME) + 1;
    if (ret <= 0 || file_name_len == 0 || file_name_len > YMODEM_FILE_NAME_LEN) {
        return YMODEM_LIMIT;
    }

    ret = sscanf((const char*)&data[YMODEM_INDEX_DATA + file_name_len],
                 "%lu",
                 &YMODEM_FILE_SIZE);
    if (ret <= 0 || YMODEM_FILE_SIZE == 0 || YMODEM_FILE_SIZE > SIZE_MAX) {
        return YMODEM_LIMIT;
    }
    YMODEM_RECV_MESSAGE_T message = {0};
    message.mode = YMODEM_MODE_HEADER;
    message.file_name = YMODEM_FILE_NAME;
    message.file_size = YMODEM_FILE_SIZE;
    YmodemRecvCallback(&message);

    YmodemSendByte(YMODEM_ACK);
    YmodemSendByte(YMODEM_C);
    return YMODEM_OK;
}

static YMODEM_ERR_E YmodemRecvData(uint8_t* data, size_t len) {
    if (data == NULL || len == 0) {
        return YMODEM_LIMIT;
    }

    uint16_t data_size = len - YMODEM_OVERHEAD_SIZE;

    uint16_t crc = YmodemCRC16(&data[YMODEM_INDEX_DATA], data_size);
    uint16_t recv_crc = (uint16_t)(data[YMODEM_HEADER_SIZE + data_size] << 8) |
                        (uint16_t)(data[YMODEM_HEADER_SIZE + data_size + 1] & 0xFF);
    if (crc != recv_crc) {
        YMODEM_LOG_ERR("CRC Error: crc=%04X recv crc=%04X\n", crc, recv_crc);
        return YMODEM_CRCERR;
    }

    YMODEM_RECV_MESSAGE_T message = {0};
    message.mode = YMODEM_MODE_RECV_DATA;
    message.data = &data[YMODEM_INDEX_DATA];
    message.pack_num = data[YMODEM_INDEX_NUMBER];
    message.data_len = data_size;
    YmodemRecvCallback(&message);

    YmodemSendByte(YMODEM_ACK);
    return YMODEM_OK;
}

static YMODEM_ERR_E YmodemRecEND(uint8_t* data, size_t len) {
    if (data == NULL || len == 0) {
        return YMODEM_LIMIT;
    }

    YMODEM_RECV_MESSAGE_T message = {0};
    message.mode = YMODEM_MODE_FINISH;
    YmodemRecvCallback(&message);

    YmodemSendByte(YMODEM_ACK);
    YMODEM_STATUS_FREE();
    return YMODEM_OK;
}

void YmodemRecvMSG(uint8_t data) {
    if(YMODEM_RECV_BUSY()) {
        YMODEM_LOG_ERR("YmodemRecvMSG Busy\n");
        return;
    }
    static uint8_t PacketData[YMODEM_MAX_PACKET_SIZE] = {0};
    static size_t index = 0;
    static size_t data_size = YMODEM_PACKET_SIZE;
    static size_t packet_size = 0;
    static bool isFirstEOT = true;

    PacketData[index++] = data;

    if (PacketData[YMODEM_INDEX_START] != YMODEM_SOH &&
        PacketData[YMODEM_INDEX_START] != YMODEM_STX &&
        PacketData[YMODEM_INDEX_START] != YMODEM_EOT) {
        isFirstEOT = true;
        index = 0;
        YmodemSendError();
        return;
    }

    if (PacketData[YMODEM_INDEX_START] == YMODEM_EOT) {
        index = 0;
        if (isFirstEOT == true) {
            isFirstEOT = false;
            YmodemSendByte(YMODEM_NAK);
            return;
        }
        YMODEM_RECV_MESSAGE_T message = {0};
        message.mode = YMODEM_MODE_RECV_END;
        YmodemRecvCallback(&message);
        isFirstEOT = true;
        YmodemSendByte(YMODEM_ACK);
        YmodemSendByte(YMODEM_C);
        return;
    }

    data_size = PacketData[YMODEM_INDEX_START] == YMODEM_SOH ? YMODEM_PACKET_SIZE : YMODEM_PACKET_1K_SIZE;
    packet_size = data_size + YMODEM_OVERHEAD_SIZE;

    if (index < packet_size) {
        return;
    }
    index = 0;

    if (0xFF - PacketData[YMODEM_INDEX_NUMBER] != PacketData[YMODEM_INDEX_CNUMBER]) {
        YMODEM_LOG_ERR("Packet Number Error: num=%02X cnum=%02X\n",
                       PacketData[YMODEM_INDEX_NUMBER],
                       PacketData[YMODEM_INDEX_CNUMBER]);
        YmodemSendError();
        return;
    }

    YMODEM_ERR_E ret = YMODEM_OK;
    if (data_size == YMODEM_PACKET_SIZE &&
        PacketData[YMODEM_INDEX_NUMBER] == 0x00 &&
        PacketData[YMODEM_INDEX_CNUMBER] == 0xFF &&
        PacketData[YMODEM_INDEX_DATA] == 0x00) {
        ret = YmodemRecEND(PacketData, packet_size);
        if (ret != YMODEM_OK) {
            YMODEM_LOG_ERR("YmodemRecEND Error: %d\n", ret);
            YmodemSendError();
        }
    } else if (data_size == YMODEM_PACKET_SIZE &&
               YMODEM_LAST_PACKET_NUM != 0xFF &&
               PacketData[YMODEM_INDEX_NUMBER] == 0x00 &&
               PacketData[YMODEM_INDEX_CNUMBER] == 0xFF) {
        ret = YmodemRecvHeader(PacketData, packet_size);
        if (ret != YMODEM_OK) {
            YMODEM_LOG_ERR("YmodemRecvHeader Error: %d\n", ret);
            YmodemSendError();
        }
    } else {
        ret = YmodemRecvData(PacketData, packet_size);
        if (ret != YMODEM_OK) {
            YMODEM_LOG_ERR("YmodemRecvData Error: %d\n", ret);
            YmodemSendError();
        }
    }
    YMODEM_LAST_PACKET_NUM = PacketData[YMODEM_INDEX_NUMBER];
}
