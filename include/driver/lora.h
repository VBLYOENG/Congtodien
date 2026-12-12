#ifndef _LORA_H_
#define _LORA_H_

#include<SPI.h>
#include <LoRa.h>
#include <hardware_config.h>

#define LORA_TAG "LORA_DEBUG"

#define SIZE_HEADER 24
#define SIZE_MESSAGE 184

enum {
    TYPE_SCAN               = 0x01,

    TYPE_DATA_SCAN          = 0x11,
    TYPE_REQUEST_CONNECT    = 0x12,
    TYPE_RSA_KEY_E          = 0x13,
    TYPE_RSA_KEY_D          = 0x14,
    TYPE_CONNECTED          = 0x15,
    TYPE_CONNECT_ERROR      = 0x16,

    TYPE_OK                 = 0x21,
    TYPE_ERROR              = 0x22, 

    TYPE_DATA               = 0x31,
    TYPE_OTA_DATA           = 0x32,
    TYPE_TIME_DATA          = 0x33,

    TYPE_UPDATE_OTA         = 0x41,
    TYPE_RESET_SENSOR       = 0x42,
    TYPE_RESTART_SYS        = 0x43,
    TYPE_GET_TIME           = 0x44,
} type_message_lora_t;

typedef struct {
    LoRaClass *lora;
    SPIClass spi;
    bool ok;  // result of LoRa.begin() in init_lora(), for USB diagnostics
} LORA;

#pragma pack(1)
typedef union {
    uint8_t buf[SIZE_HEADER];
    struct {
        uint32_t OEM_hash;
        uint8_t type;
        uint8_t id;
        uint8_t addr[6];
        uint8_t dist[6];
        uint16_t length;
        uint32_t hash;
    } r;
} header_message_lora_t;

typedef union {
    uint8_t buf[SIZE_MESSAGE];
    struct {
        uint8_t hash[32];
        uint16_t crc;
        uint8_t message[150];
    } r;
} content_message_lora_t;


typedef union {
    uint8_t buf[256];
    struct {
        header_message_lora_t header;
        content_message_lora_t message;
        int rssi;
        uint8_t reserved[256-4-SIZE_HEADER-SIZE_MESSAGE];
    } r;
} buff_message_lora_t;
#pragma pack()

bool init_lora();
void LoRa_rxMode();
void LoRa_txMode();
bool sendMassageLora(buff_message_lora_t *message);
void onReceive(int packetSize);


#endif