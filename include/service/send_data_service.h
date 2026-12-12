#ifndef _SEND_DATA_SERVICE_H_
#define _SEND_DATA_SERVICE_H_

#include <driver/pzem.h>
#include <driver/lora.h>

#define MAX_NUM_SEND_DATA 10

#pragma pack(1)
typedef struct {
    uint8_t type;
    uint8_t task_id;
    union {
        uint8_t buf[256];
    } data;
} send_service_instruction_t;
#pragma pack()

void send_data_service(void *pv);

#endif