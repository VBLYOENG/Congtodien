#include <service/send_data_service.h>
#include <driver/lora.h>
#include <service/lora_service.h>
#include <driver/system.h>
#include <driver/firebase.h>

#define SEND_DATA_SERVICE_TAG "SEND_DATA_SERVICE"




void send_data_service(void *pv) 
{
    service_t *send_service = get_service(SEND_DATA_SERVICE);
    service_t *lora_service = get_service(SEND_HANDLE_LORA);
    send_service_instruction_t ins;
    char path[128];
    char data[256];
    PZEM_DATA val;
    struct tm time = {0};
    system_reg_t *reg;
    lora_service_instruction_t lora_ins;
    header_message_lora_t *header = &lora_ins.mes.r.header;
    content_message_lora_t *message = &lora_ins.mes.r.message;
    bool ret = 0;
    while (true)
    {
        if(xQueueReceive(send_service->queue, &ins, portMAX_DELAY) == pdPASS) {
            reg = get_system_reg();
            if((reg->r.wifi || reg->r.ethenet)&&setting.r.send_data) {  // send data to server if connected internet
                memset(path, 0, sizeof(path));
                val = {0};
                time = {0};
                ret = 0;
                sscanf((char*)ins.data.buf, "%f %f %f %f %f %02u-%02u-%04u %02u:%02u:%02u %02X:%02X:%02X:%02X:%02X:%02X", 
                        &val.volt, &val.current, &val.power, &val.energy, &val.pf, &time.tm_mday, &time.tm_mon, &time.tm_yday, &time.tm_hour, &time.tm_min, &time.tm_sec,
                            &val.mac[0], &val.mac[1], &val.mac[2], &val.mac[3], &val.mac[4], &val.mac[5]);
                sprintf(path, "devices/%02X:%02X:%02X:%02X:%02X:%02X/data/%04u/%02u/%02u/%02u:%02u", 
                    val.mac[0], val.mac[1], val.mac[2], val.mac[3], val.mac[4], val.mac[5], time.tm_yday, time.tm_mon, time.tm_mday, time.tm_hour, time.tm_min);
                sprintf(data, "{\"volt\":%.2f,\"current\":%.2f,\"power\":%.2f,\"energy\":%.2f,\"pf\":%.2f,\"time\":\"%02u-%02u-%04u %02u:%02u:%02u\",\"mac\":\"%02X:%02X:%02X:%02X:%02X:%02X\"}",
                    val.volt, val.current, val.power, val.energy, val.pf, time.tm_mday, time.tm_mon, time.tm_yday, time.tm_hour, time.tm_min, time.tm_sec,
                    val.mac[0], val.mac[1], val.mac[2], val.mac[3], val.mac[4], val.mac[5]);
                for(int i = 0; i < MAX_NUM_SEND_DATA && !ret; i++) {
                    if(reg->r.ethenet) {
                        xSemaphoreTake(sync_system.spi1_lan_sd, portMAX_DELAY);
                        ret = send_data_to_firebase(path, data);
                        xSemaphoreGive(sync_system.spi1_lan_sd);
                    } else {
                        ret = send_data_to_firebase(path, data);
                    }
                }
                CDT_DEBUG(INFO_LOG, SEND_DATA_SERVICE_TAG, "%s", path);
                CDT_DEBUG(INFO_LOG, SEND_DATA_SERVICE_TAG, "%s: %d", data, ret);
            } else if(setting.r.sta_lora) { // send data with lora if open mode lora station
                if(!sys.ap.used)    // hasn't connect to gateway
                {
                    lora_ins = {0};
                    lora_ins.type = SEND_HANDLE_SCAN;

                    xQueueSend(lora_service->queue, &lora_ins, TIME_DELAY_QUEUE);
                    vTaskDelay(TIME_OUT_LORA);
                    
                }
                if(sys.ap.used) // has connect to gateway
                {
                    lora_ins = {0};
                    lora_ins.type = SEND_DATA;
                    
                    memcpy(lora_ins.mes.r.message.r.message, ins.data.buf, sizeof(lora_ins.mes.r.message.buf));
                    CDT_DEBUG(INFO_LOG, SEND_DATA_SERVICE_TAG, "%s: ", (char*)lora_ins.mes.r.message.r.message);
                    xQueueSend(lora_service->queue, &lora_ins, TIME_DELAY_QUEUE);
                }
            }
        }
    }
}