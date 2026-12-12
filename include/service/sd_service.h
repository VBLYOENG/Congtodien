#ifndef _SD_SERVICE_H_
#define _SD_SERVICE_H_

#include <driver/sd.h>
#include <project_debug.h>

#define SD_SERVICE_TAG "SD_SERVICE"

enum {
    SD_READ_SERVICE = 1,
    SD_WRITE_SERVICE = 2,
    SD_DELETE_SERVICE = 3,
    SD_APPEND_SERVICE = 4
} sd_service_type_t;

#pragma pack(1)
typedef struct {
    uint8_t type;
    uint8_t task_id;
    union {
        uint8_t buf[256];
        struct {
            uint8_t data[128];
            uint8_t path[80];
            uint8_t data_len;
            uint8_t reserved[256 - 128 - 80 - 1];
        } r;
    }data;
} sd_service_instruction_t;
#pragma pack()

void sd_service(void *pv);

#endif