#ifndef _PZEM_SERVICE_H_
#define _PZEM_SERVICE_H_

#include <driver/pzem.h>

enum {
    PZEM_READ_SERVICE = 1,
    PZEM_RESET_SERVICE = 2
} pzem_service_type_t;

typedef struct {
    uint8_t task_id;
    uint8_t type;
    uint8_t data[256];
} pzem_service_instruction_t;

void read_pzem_service(void *pv);

#endif