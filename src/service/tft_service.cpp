#include <driver/tft.h>
#include <driver/system.h>
#include <service/tft_service.h>

#define TFT_SERVICE_TAG "TFT_SERVICE"

void tft_service(void *pv) {
    service_t *display_service = get_service(DISPLAY_SERVICE);
    instruction_tft_t instruction;
    system_reg_t *reg;

    while(true) {
        if(xQueueReceive(display_service->queue, &instruction, portMAX_DELAY) == pdPASS) {
            reg = get_system_reg();
            if(reg->r.lcd && display_service != NULL) {
                instruction.data.r.func((char*)instruction.data.r.data);
            }
        }
    }
}