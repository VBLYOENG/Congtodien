#include <service/sd_service.h>
#include <driver/system.h>

String conver_char_to_string(char *b) {
    String a = "";
    uint32_t size = strlen(b);
    for(int i = 0; i < size; i++) {
        a += b[i];
    }
    return a;
}

void sd_service(void *pv) {
    service_t *sd_service = get_service(SD_SERVICE);
    system_reg_t *reg;
    sd_service_instruction_t ins;
    String path, data;
    int ret;
    while (true)
    {
        memset(&ins, 0, sizeof(ins));
        if(xQueueReceive(sd_service->queue, &ins, portMAX_DELAY)) { // store data in sd card
            reg = get_system_reg();
            ret = 0;
            if(reg->r.sd) {
                switch (ins.type)
                {
                case SD_APPEND_SERVICE:
                    
                    path = conver_char_to_string((char*)ins.data.r.path);
                    data = conver_char_to_string((char*)ins.data.r.data);
                    
                    xSemaphoreTake(sync_system.spi1_lan_sd, portMAX_DELAY);
                    ret = append_file_txt_sd(path, data);

                    xSemaphoreGive(sync_system.spi1_lan_sd);
                    CDT_DEBUG(WARNING_LOG, SD_SERVICE_TAG, "sd append: %s : %d", path.c_str(), ret);
                    CDT_DEBUG(WARNING_LOG, SD_SERVICE_TAG, "sd append: %s : %d", data.c_str(), ret);
                    break;
                default:
                    CDT_DEBUG(WARNING_LOG, SD_SERVICE_TAG, "sd error: %s", ins.data.r.data);
                    break;
                }                
            } else {
                CDT_DEBUG(WARNING_LOG, SD_SERVICE_TAG, "SD card not initialized");
            }
        }
    }
}