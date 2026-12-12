#ifndef _MESSAGE_H_
#define _MESSAGE_H_

#include <stdint.h>

typedef struct {
    uint8_t buff[512];
    uint32_t size;
} message_t;

#endif