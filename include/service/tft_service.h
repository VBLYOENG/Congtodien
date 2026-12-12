#ifndef _TFT_SERVICE_H_
#define _TFT_SERVICE_H_

#include <driver/tft.h>

#define TFT_SERVICE_TAG "TFT_SERVICE"

#pragma pack(1)
typedef struct {
    uint8_t type;
    uint8_t task_id;
    union {
        char buf[256];
        struct {
            uint8_t data[128];
            void (*func)(char *data);
            uint8_t reserved[256 - sizeof(void*) - 128];
        } r;
    } data;
} instruction_tft_t;
#pragma pack()

void tft_service(void *pv);

#endif // _TFT_SERVICE_H_