#include <service/pzem_service.h>
#include <service/sd_service.h>
#include <service/tft_service.h>
#include <service/send_data_service.h>
#include <project_debug.h>
#include <driver/system.h>

#define PZEM_SERVICE_TAG "PZEM_SERVICE"


void read_pzem_service(void *pv) {
    service_t *send_data = get_service(SEND_DATA_SERVICE);
    service_t *sd_service = get_service(SD_SERVICE);
    service_t *display_service = get_service(DISPLAY_SERVICE);
    PZEM_DATA data;
    // pzem_data_str_t data_send;
    send_service_instruction_t val;
    send_service_instruction_t send_ins;
    sd_service_instruction_t sd_ins;
    instruction_tft_t tft_ins;
    struct tm time;
    bool ret = false;
    uint32_t count_send = 0;

    while (true)
    {
        
        
        data = {0};
        ret = get_data_pzem(&data);
        count_send++;
        if(1) {
            // CDT_DEBUG(WARNING_LOG, PZEM_SERVICE_TAG, "Voltage: %.2f V", data.volt);
            // CDT_DEBUG(WARNING_LOG, PZEM_SERVICE_TAG, "Current: %.2f A", data.current);
            // CDT_DEBUG(WARNING_LOG, PZEM_SERVICE_TAG, "Power: %.2f W", data.power);
            // CDT_DEBUG(WARNING_LOG, PZEM_SERVICE_TAG, "Energy: %.2f Wh", data.energy);
            // CDT_DEBUG(WARNING_LOG, PZEM_SERVICE_TAG, "Power Factor: %.2f", data.pf);
            // CDT_DEBUG(WARNING_LOG, PZEM_SERVICE_TAG, "Time: %s", data.time.buf);
            // CDT_DEBUG(WARNING_LOG, PZEM_SERVICE_TAG, "MAC: %02X:%02X:%02X:%02X:%02X:%02X", data.mac[0], data.mac[1], data.mac[2], data.mac[3], data.mac[4], data.mac[5]);
            // data_send = {0};
            sd_ins = {0};
            tft_ins = {0};
            send_ins = {0};
            time = {0};

            if(count_send % (TIME_SEND_DATA/TIME_READ_SENSOR) == 0) {
                // Gửi data to task send data
                sprintf((char*)send_ins.data.buf, "%.2f %.2f %.2f %.2f %.2f %s %02X:%02X:%02X:%02X:%02X:%02X", 
                        data.volt, data.current, data.power, data.energy, data.pf, data.time.buf, data.mac[0], data.mac[1], data.mac[2], data.mac[3], data.mac[4], data.mac[5]);
                send_ins.task_id = PZEM_SERVICE;
                CDT_DEBUG(INFO_LOG, PZEM_SERVICE_TAG, "%s", send_ins.data.buf);
                if(uxQueueSpacesAvailable(send_data->queue) <= 0) {
                    xQueueReceive(send_data->queue, &val ,TIME_DELAY_QUEUE);
                }
                xQueueSend(send_data->queue, &send_ins, TIME_DELAY_QUEUE);
                // gửi data to task store sd card
                sscanf(data.time.buf, "%02u-%02u-%04u %02u:%02u:%02u", &time.tm_mday, &time.tm_mon, &time.tm_year, &time.tm_hour, &time.tm_min, &time.tm_sec);
                sprintf((char*)sd_ins.data.r.path, "/data/%02X%02X%02X%02X%02X%02X/%02u%04u.txt", 
                        data.mac[0], data.mac[1], data.mac[2], data.mac[3], data.mac[4], data.mac[5], time.tm_mon, time.tm_year);
                sprintf((char*)sd_ins.data.r.data,  "{V:%.1fV C:%.1fA P:%.1fW E:%.1fWh F:%.1fHz PF:%.1f T:%s MAC:%02X:%02X:%02X:%02X:%02X:%02X}",
                        data.volt, data.current, data.power, data.energy, data.frequency, data.pf, data.time.buf, data.mac[0], data.mac[1], data.mac[2], data.mac[3], data.mac[4], data.mac[5]);
                sd_ins.type = SD_APPEND_SERVICE;
                sd_ins.task_id = PZEM_SERVICE;
                sd_ins.data.r.data_len = sizeof((char*)sd_ins.data.r.data);
                CDT_DEBUG(INFO_LOG, PZEM_SERVICE_TAG, "%s", sd_ins.data.r.data);
                xQueueOverwrite(sd_service->queue, &sd_ins);
            }
            // send data to task display data
            sprintf((char*)tft_ins.data.r.data, "  V:%.1fV\n  C:%.1fA\n  P:%.1fW\n  E:%.1fWh\n  PF:%.1f", 
                    data.volt, data.current, data.power, data.energy, data.pf);
            tft_ins.data.r.func = [](char *data) {
                char volt[20], current[20], power[20], energy[20], pf[20];
                sscanf(data, "%s\n%s\n%s\n%s\n%s", volt, current, power, energy, pf);
                fill_rect(0, 24, TFT_WIDTH, 18, ST7735_WHITE);
                draw_text(volt , ST7735_BLACK, 0, 24, 2);
                fill_rect(0, 42, TFT_WIDTH, 18, ST7735_WHITE);
                draw_text(current , ST7735_BLACK, 0, 42, 2);
                fill_rect(0, 60, TFT_WIDTH, 18, ST7735_WHITE);
                draw_text(power , ST7735_BLACK, 0, 60, 2);
                fill_rect(0, 78, TFT_WIDTH, 18, ST7735_WHITE);
                draw_text(energy , ST7735_BLACK, 0, 78, 2);
                fill_rect(0, 96, TFT_WIDTH, 18, ST7735_WHITE);
                draw_text(pf , ST7735_BLACK, 0, 96, 2);
            };
            tft_ins.task_id = PZEM_SERVICE;
            xQueueSend(display_service->queue, &tft_ins, TIME_DELAY_QUEUE);
        }
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    }
}