#include <service/status_system_service.h>
#include <service/lora_service.h>
#include <driver/firebase.h>
#include <service/tft_service.h>
#include <commons/bitmap/icon.h>
#include <service/usb_control_service.h>


#define STATUS_SERVICE_TAG "STATUS_SERVICE"


void status_system_service(void *pv) {
    system_reg_t *reg;
    instruction_tft_t ins = {0};
    lora_service_instruction_t lora_ins = {0};
    service_t *service = NULL;
    usb_instruction_t ins_uart;
    bool v = 0;
    bool sd = 0;
    uint32_t current_time;
    uint8_t check_reset_pzem = 0;
    uint32_t count = 0;
    uint32_t log_ram = 0;
    day_t day, new_day;
    hour_t hour, new_hour;

    while (true)
    {
        reg = get_system_reg();
        xSemaphoreTake(sync_system.spi1_lan_sd,portMAX_DELAY);
        v = is_ethernet_connected();
        xSemaphoreGive(sync_system.spi1_lan_sd);
        if(reg->r.ethenet != (v && setting.r.eth)) {
            reg->r.ethenet = (v && setting.r.eth);
            // update_client();
            // update_register();

            if(reg->r.ethenet) { // on ethernet
                CDT_DEBUG(INFO_LOG, STATUS_SERVICE_TAG, "Ethernet connected");  
                if(reg->r.wifi) {
                    off_wifi();
                    reg->r.wifi = 0;
                    
                    update_register();
                }
                ins = {0};
                ins.data.r.func = [](char *data) { 
                    fill_rect(0, 1, 16, 16, BACKGROUND_DOCK);
                    draw_bitmap(0, 1, ethernet_icon, 16, 16);
                };
                xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
                // off lora_sta
            } else { // off ethernet
                if(reg->r.wifi == 0 && setting.r.wifi) {  // wifi off
                    wifi_sta_info wifi_pf;

                    ins = {0};
                    ins.data.r.func = [](char *data) { 
                        fill_rect(0, 1, 16, 16, BACKGROUND_DOCK);
                        draw_bitmap(0, 1, no_connect_icon, 16, 16);
                    };
                    xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
                    
                    on_wifi();
                    reg->r.wifi = connect_wifi(&wifi_pf);
                    
                    update_register();

                    if(reg->r.wifi) {
                        ins = {0};
                        ins.data.r.func = [](char *data) { 
                            fill_rect(0, 1, 16, 16, BACKGROUND_DOCK);
                            draw_bitmap(0, 1, wifi_icon, 16, 16);
                        };
                        xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
                    } else {
                        // start lora_sta
                    }
                }
                CDT_DEBUG(INFO_LOG, STATUS_SERVICE_TAG, "Ethernet disconnected");
            }
        } else {
            if(reg->r.ethenet == 0) {   // eth not connect
                if(reg->r.wifi == 0 && setting.r.wifi) {  // wifi off
                    wifi_sta_info wifi_pf;
                    ins = {0};
                    ins.data.r.func = [](char *data) { 
                        fill_rect(0, 1, 16, 16, BACKGROUND_DOCK);
                        draw_bitmap(0, 1, no_connect_icon, 16, 16);
                    };
                    xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
                    
                    on_wifi();
                    reg->r.wifi = connect_wifi(&wifi_pf);
                    
                    update_register();

                    if(reg->r.wifi) {
                        ins = {0};
                        ins.data.r.func = [](char *data) { 
                            fill_rect(0, 1, 16, 16, BACKGROUND_DOCK);
                            draw_bitmap(0, 1, wifi_icon, 16, 16);
                        };
                        xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
                    } else {
                        // start lora_sta
                        ins = {0};
                        ins.data.r.func = [](char *data) { 
                            fill_rect(0, 1, 16, 16, BACKGROUND_DOCK);
                            draw_bitmap(0, 1, no_connect_icon, 16, 16);
                        };
                        xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
                    }
                } else {
                    if(setting.r.wifi == 0 && reg->r.wifi == 1) {
                        reg->r.wifi = 0;
                        ins = {0};
                        ins.data.r.func = [](char *data) { 
                            fill_rect(0, 1, 16, 16, BACKGROUND_DOCK);
                            draw_bitmap(0, 1, no_connect_icon, 16, 16);
                        };
                        off_wifi();
                        update_register();
                        xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
                    }
                }
            } else { // eth connected

            }
        }

        // update status sd card
        xSemaphoreTake(sync_system.spi1_lan_sd,portMAX_DELAY);
        if(reg->r.sd && setting.r.sd && count % 1000 == 0) {
            end_sd();
            count = 0;
        }
        if(setting.r.sd && !reg->r.sd && count % 100 == 0) {
            sd = sd_begin();
        }
        xSemaphoreGive(sync_system.spi1_lan_sd);
        count += 1;

        if(reg->r.sd != (sd && setting.r.sd)) {

            reg->r.sd = ((uint8_t)sd && setting.r.sd);
            update_register();
           
            if(sd) {
                ins = {0};
                ins.data.r.func = [](char *data) { 
                    fill_rect(18, 1, 16, 16, BACKGROUND_DOCK);
                    draw_bitmap(18, 1, micro_sd_icon, 16, 16);
                };
                xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
            } else {
                ins = {0};
                ins.data.r.func = [](char *data) { 
                    fill_rect(18, 1, 16, 16, BACKGROUND_DOCK);
                };
                xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
            }
        }
        // Check connect Lora
        current_time = xTaskGetTickCount()/configTICK_RATE_HZ;
        for(int i = 0; i < MAX_LORA_STA; i++) {
            if(sys.list_sta[i].used) {
                if(current_time - sys.list_sta[i].time > TIME_DISTROY_STA_LORA) {

                    sys.list_sta[i].used = 0;
                    lora_ins = {0};
                    service = get_service(MANAGER_HANDLE_LORA);
                    lora_ins.type = RECEIVE_CONNECT_ERROR;
                    lora_ins.mes.r.header.r.type = TYPE_CONNECT_ERROR;

                    xQueueSend(service->queue, &lora_ins, TIME_DELAY_QUEUE);

                    CDT_DEBUG(INFO_LOG, STATUS_SERVICE_TAG, "Disconnect sta: %02X:%02X:%02X:%02X:%02X:%02X", 
                        sys.list_sta[i].mac[0], sys.list_sta[i].mac[1], sys.list_sta[i].mac[2], sys.list_sta[i].mac[3], 
                        sys.list_sta[i].mac[4], sys.list_sta[i].mac[5]);
                }
            }
        }

        // Reset pzem
        RtcDateTime now = get_rtc_date_time();
        if(now.Day() >= 1 && now.Day() <= 5 && check_reset_pzem == 0) {
            xTaskNotifyGive(get_service(PZEM_SERVICE)->task);
            vTaskDelay(100/portTICK_PERIOD_MS);
            reset_pzem();
            check_reset_pzem = 1;
        }
        if(now.Day() > 5) {
            check_reset_pzem = 0;
        }

        current_time = xTaskGetTickCount()/configTICK_RATE_HZ;
        if(sys.sys_reg.r.usb == 1 && current_time - sys.time_usb > TIME_DISTROY_CONNECT_USB) {
            sys.sys_reg.r.usb = 0;
            CDT_DEBUG(INFO_LOG, STATUS_SERVICE_TAG, "USB CLOSE");
        }

        sys.ram_used = ESP.getFreeHeap();

        new_day = get_day_str();
        new_hour = get_hour_str();
        // Display day on screen
        if(memcmp(day.buf, new_day.buf, sizeof(day.buf))) {
            memcpy(day.buf, new_day.buf, sizeof(day.buf));
            ins = {0};
            memcpy(ins.data.r.data, new_day.buf, sizeof(day.buf));
            ins.data.r.func = [](char *data) { 
                fill_rect(100,0,80,18,BACKGROUND_DOCK);
                draw_text(data, ST7735_BLACK, 100, 5, 1);
            };
            xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
        }
        // Display hour in screen
        if(memcmp(hour.buf, new_hour.buf, sizeof(hour.buf))) {
            memcpy(hour.buf, new_hour.buf, sizeof(hour.buf));
            ins = {0};
            memcpy(ins.data.r.data, hour.buf, sizeof(hour.buf));
            ins.data.r.func = [](char *data) { 
                fill_rect(65,0,30,18,BACKGROUND_DOCK);
                draw_text(data, ST7735_BLACK, 65, 5, 1);
            };
            xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
        }

        
        // if(current_time - log_ram > 10) {
        //     Serial.printf("%d/%d\n", sys.ram_used, sys.ram_total);
        //     log_ram = xTaskGetTickCount()/configTICK_RATE_HZ;
        // }
        vTaskDelay(100/portTICK_PERIOD_MS);
    }
    
}