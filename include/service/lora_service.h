#ifndef _LORA_SERVICE_H_
#define _LORA_SERVICE_H_
#include <driver/lora.h>

#define LORA_SERVICE_TAG "LORA_SERVICE"
enum {
    LORA_RECEIVE_SERVICE = 1,
    LORA_SEND_SERVICE = 2,
} lora_service_type_t;

enum {
    SEND_HANDLE_SCAN            = 0x01,
    SEND_DATA_SCAN              = 0x02,
    SEND_HANLDE_CONNECT         = 0x03,
    SEND_DATA_CONNECT           = 0x04,
    SEND_HANDLE_CONNECTED       = 0x05,
    SEND_DATA                   = 0x07,

    RECEIVE_HANDLE_SCAN         = 0x80,
    RECEIVE_DATA_SCAN           = 0x81,
    RECEIVE_HANLDE_CONNECT      = 0x82,
    RECEIVE_DATA_CONNECT        = 0x83,
    RECEIVE_HANDLE_CONNECTED    = 0x84,
    RECEIVE_DATA                = 0x85,

    RECEIVE_CONNECT_ERROR       = 0xF0,
    SEND_HANDLE_CONNECT_ERROR   = 0xF6,
} lora_handle_type_t;

#pragma pack(1)
typedef struct {
    uint8_t task_id;
    uint8_t type;
    buff_message_lora_t mes;
} lora_service_instruction_t;
#pragma pack()

void lora_service(void *pv);

void send_handle_lora(void *pv);
void manager_handle_lora(void *pv);

#endif