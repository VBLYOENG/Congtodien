
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <project_debug.h>
#include <project_config.h>
#include <driver/wifi.h>
#include <driver/pzem.h>
#include <crypt/rsa.h>
#include <driver/system.h>
#include <driver/firebase.h>
#include <service/boot.h>
#include <service/pzem_service.h>
#include <service/tft_service.h>
#include <service/sd_service.h>
#include <service/send_data_service.h>
#include <service/lora_service.h>
#include <service/status_system_service.h>
#include <service/rtc_service.h>
#include <service/usb_control_service.h>
#include <crypt/sha.h>
#include <driver/nvram.h>


char input[260] = "$CDT";
uint8_t buf[128];
unsigned char plantext[128];

message_t in, en, pl, en1;
// PZEM_DATA data;

usb_instruction_t ins_uart;
key_rsa_t key1;
rsa_t rsa1;



void setup(){
#if DEBUG_MODE
    esp_log_level_set("*", ESP_LOG_VERBOSE);
#else
    esp_log_level_set("*", ESP_LOG_NONE);
#endif
    
    // init_nvram();
    // set_byte_nvram("abc", 0x11);
    // set_byte_nvram("abc", 0x22);
    // CDT_DEBUG(INFO_LOG, "H", "abc: %X", get_byte_nvram("abc", 0xFF));
    // CDT_DEBUG(INFO_LOG, "H", "%s", input);
    // sha256((uint8_t *)input, buf);
    // CDT_DEBUG(INFO_LOG, "H", "0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x",
    //      buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7], buf[8], buf[9], buf[10], buf[11], buf[12], buf[13], buf[14], buf[15], buf[16], buf[17], buf[18], buf[19], buf[20], buf[21], buf[22], buf[23], buf[24], buf[25], buf[26], buf[27], buf[28], buf[29], buf[30], buf[31]);
    boot_system();
    xTaskCreate(status_system_service, "status_system_service", 4096, NULL, 4, &get_service(STATUS_SYSTEM_SERVICE)->task);
    xTaskCreate(read_pzem_service, "read_sensor", 4096, NULL, 2, &get_service(PZEM_SERVICE)->task);
    xTaskCreate(tft_service, "tft service", 4096, NULL, 2, &get_service(DISPLAY_SERVICE)->task);
    xTaskCreate(sd_service, "sd service", 4096, NULL, 2, &get_service(SD_SERVICE)->task);
    xTaskCreate(send_data_service, "send_data_service", 4096*4, NULL, 2, &get_service(SEND_DATA_SERVICE)->task);
    xTaskCreate(lora_service, "lora_service", 4096, NULL, 2, &get_service(LORA_SERVICE)->task);
    xTaskCreate(send_handle_lora, "send_handle_lora", 4096, NULL, 2, &get_service(SEND_HANDLE_LORA)->task);
    xTaskCreate(manager_handle_lora, "manager_handle_lora", 4096, NULL, 2, &get_service(MANAGER_HANDLE_LORA)->task);
    xTaskCreate(update_rtc_service, "update_rtc_service", 4096, NULL, 2, &get_service(UPDATE_RTC_SERVICE)->task);
    xTaskCreate(usb_control_service, "usb_control_service", 8192*4, NULL, 2, &get_service(USB_SERVICE)->task);
    xTimerStart(system_service.timer_read_sensor, 0);

    // uint8_t ene[128] = {0x56,0x9A,0xAD,0xDB,0xE3,0xAA,0x25,0x7E,0x24,0x66,0x39,0xE7,0xB8,0xB4,0xE0,0x5A,0x5A,0x19,0x24,0xBB,
    //     0xD2,0x60,0xC6,0x0A,0x19,0xCC,0x4F,0x33,0xB6,0x73,0x27,0x30,0x80,0xF8,0x77,0xAF,0x6E,0x9F,0x8D,0x10,0x7E,0x36,0xC2,
    //     0x4F,0xCD,0xA0,0x4A,0xC7,0x95,0x4F,0x63,0x22,0xA3,0x0D,0x08,0xAD,0x31,0x01,0xB9,0x4B,0x5F,0xCA,0x16,0xB3,0x96,0x10,
    //     0x35,0x22,0xED,0xC4,0xA9,0x6F,0x0D,0x0C,0x69,0x72,0x09,0x74,0x8D,0x62,0x4F,0xB9,0x37,0xA8,0xC5,0xA0,0xAE,0xD2,0x43,
    //     0x73,0x3F,0x9F,0xD1,0x8C,0x51,0xBC,0x82,0x70,0x6E,0x90,0xC3,0x5A,0xD6,0xD5,0xF7,0x93,0xAB,0xD4,0x89,0x1C,0xD6,0x2B,
    //     0x4C,0x8B,0xA4,0x3F,0xFD,0x4F,0x91,0xE9,0x72,0xF2,0x06,0xBA,0x87,0x91,0x17,0xA4};
    
    
    // memcpy(input, OEM_HASH_KEY, 32);
    // memcpy(&input[32], sys.mac, 6);
    // Serial.printf("input: ");
    // printHex((uint8_t *)input, 38);
    // Serial.println();
    // sha256((uint8_t*)input, 38, in.buff);
    // in.size = 32;
    
    // Serial.printf("hash input: ");
    // printHex((uint8_t *)in.buff, 32);
    // Serial.println();
    // init_rsa(&rsa1);
    // init_key_rsa(&key1);
    // generate_key_rsa(&rsa1, &key1);
    // key_rsa_str_t key_str;
    // free_key_rsa_str(&key_str);

    // sprintf(key_str.N.buf, "A0E6058DD74B84A12A274D139B1B5F2469A5FDD8E450A7A6385D21F8D1930FE77C80EED228383B20ECD978193A74C533892CD347C5E0C9D35C1B4F56F0F1F856A8E29946B958BD9548849C6313AFF5408999229368E9A3D76A08B64CD677E8A1A8CFCD1E1DD9037C774171B5021647970A67A568EE21878C25466098DEEB6FB7");
    // key_str.N.size = strlen(key_str.N.buf);
    // sprintf(key_str.E.buf, "010001");
    // key_str.E.size = strlen(key_str.E.buf);
    // sprintf(key_str.D.buf, "25F49D32CCAAFFEA94EB187F9B83657A4D81DED41F67F7647ABF5D9838B81C745B267F300C54D77DF8E184374F56E47E37C9DF3D7B2C7FEFE036810CDD61F756F9ED9C1EFBF7C64EC4FB06D08B15B9FFE8DD5A8185CD643FE93C27A4A68FDCE5D7C97980A0FCEF6D7943BC6D475F23F3DDF00C75EF93BA03C7EC7662734D3F41");
    // key_str.D.size = strlen(key_str.D.buf);
    // sprintf(key_str.P.buf, "DEAE5994CF87C73BE00393FE447AABD21A2DF177E168F3E16355EDD3660D1D7542B2835857D50FD9B14D59ABB3B1E6AD096BA7BD23F5F354DE2B9EEE48B651CF");
    // key_str.P.size = strlen(key_str.P.buf);
    // sprintf(key_str.Q.buf, "B8F92202FBEB494CD5D43A57A9D05378DA5E385886ECAEF228F0E5BCB2A4E41DAEEB2068243E197B8CE79D1628C370083DFD13C2C5D65FB30A29F3D3184C8599");
    // key_str.Q.size = strlen(key_str.Q.buf);

    // convert_key_to_str(&key1, &key_str, 1);
    // convert_str_to_key(&key_str, &key1, 1);
    // CDT_DEBUG(INFO_LOG, "H", "%d %d %d %d %d", key_str.N.size, key_str.E.size, key_str.P.size, key_str.Q.size, key_str.D.size);
    // CDT_DEBUG(INFO_LOG, "H", "key N: %s\n, key E: %s", key_str.N.buf, key_str.E.buf);
    // CDT_DEBUG(INFO_LOG, "H", "key D: %s", key_str.D.buf);
    // sprintf(input, "$USB 65 PK %s $END", key_str.N.buf);
    // Serial.print(input);
    // encrypt_rsa(&rsa1, &key1, &in, &en);
    // en.size = strlen((char*)ene);
    // memcpy(en.buff, ene, en.size);
    // sys.prefs.putBytes("firmware_key", ene, 128);
    // en.size = sys.prefs.getBytes("firmware_key", en.buff, 128);

    // Serial.printf("encrypt: ");
    // printHex(en.buff, en.size);
    // Serial.println();

    // decrypt_rsa(&rsa1, &key1, &en, &pl);
    // Serial.printf("plan: ");
    // printHex(pl.buff, pl.size);
    // Serial.println();
    // CDT_DEBUG(INFO_LOG, "H", "Encrypt:% %d ", en.buff, en.size);
    // decrypt_rsa(&rsa, &key, &en, &pl);
    // CDT_DEBUG(INFO_LOG, "H", "%s %d ", pl.buff, pl.size);
}

void loop(){
    // Serial.printf("Hello\n");
    // CDT_DEBUG(ERROR_LOG, "H", "E");
    // CDT_DEBUG(WARNING_LOG, "H", "W");
    // CDT_DEBUG(INFO_LOG, "H", "I");
    // CDT_DEBUG(DEBUG_LOG, "H", "D");
    // get_data_pzem(&data);
    // CDT_DEBUG(INFO_LOG, "H", "%s", data.time.buf);

    // service_t *a = get_service(SEND_HANDLE_LORA);
    // lora_service_instruction_t ins;
    // ins.type = SEND_HANDLE_SCAN;
    // xQueueSend(a->queue, &ins, TIME_DELAY_QUEUE);

    // RtcDateTime now = rtc->GetDateTime();
    // CDT_DEBUG(INFO_LOG, "H", "RTC: %d-%d-%d %d:%d:%d", now.Year(), now.Month(),now.Day(), now.Hour(), now.Minute(), now.Second());
    // CDT_DEBUG(INFO_LOG, "H", "Free heap: %u bytes", ESP.getFreeHeap());
    // CDT_DEBUG(INFO_LOG, "H", "Minimum ever free heap: %u bytes", ESP.getMinFreeHeap());
    // CDT_DEBUG(INFO_LOG, "H", "Max allocatable heap block: %u bytes", ESP.getMaxAllocHeap());
    // system_reg_t reg = {0};
    // reg.r.update_client = 1;
    // status_system_service(NULL);
    // while (true)
    // {
        // EventBits_t bits = xEventGroupWaitBits(sync_system.sys_event, 1<<9, true, false, portMAX_DELAY);
        // if(bits & (1<<9)) {
        //     CDT_DEBUG(INFO_LOG, "H", "Update Client");
        //     vTaskDelay(100/portTICK_PERIOD_MS);
        //     update_client1();
        // }
        
    // }

    // ins_uart = {0};
    // while (Serial.available()) {
    //     ins_uart.data.r.data[ins_uart.data.r.size++] = Serial.read();
    // }
    // if(ins_uart.data.r.size) {
    //     CDT_DEBUG(INFO_LOG, "UART0", "%s", ins_uart.data.r.data);
    //     sscanf((char*)ins_uart.data.r.data, "$USB 65 EN %s $END", en.buff);
    //     en.size = strlen((char*)en.buff);
    //     CDT_DEBUG(INFO_LOG, "UART0", "%s", en.buff);
    //     hexToBytes((char*)en.buff, en1.buff, en1.size = en.size / 2);
    //     decrypt_rsa(&rsa1, &key1, &en1, &pl);
    //     CDT_DEBUG(INFO_LOG, "H", "%s %d ", pl.buff, pl.size);
    // }

    
    // vTaskDelay(1000/portTICK_PERIOD_MS);
    vTaskDelay(portMAX_DELAY);
}


// #define STATUS_SERVICE_TAG "STATUS_SERVICE"


// void status_system_service(void *pv) {
//     system_reg_t *reg;
//     instruction_tft_t ins = {0};
//     lora_service_instruction_t lora_ins = {0};
//     service_t *service = NULL;
//     message_t ins_uart;

//     bool sd = 0;
//     uint32_t current_time;
//     uint8_t check_reset_pzem = 0;

//     while (true)
//     {
//         reg = get_system_reg();

//         if(reg->r.ethenet != is_ethernet_connected()) {
//             reg->r.ethenet = is_ethernet_connected();
//             reg->r.update_client = 1;
//             update_client1();
//             if(reg->r.ethenet) { // on ethernet
//                 CDT_DEBUG(INFO_LOG, STATUS_SERVICE_TAG, "Ethernet connected");  
//                 if(reg->r.wifi) {
//                     off_wifi();
//                     reg->r.wifi = 0;
//                     reg->r.update_client = 1;
//                     update_register();
//                 }
//                 ins = {0};
//                 ins.data.r.func = [](char *data) { 
//                     fill_rect(0, 1, 16, 16, BACKGROUND_DOCK);
//                     draw_bitmap(0, 1, ethernet_icon, 16, 16);
//                 };
//                 xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
//                 // off lora_sta
//             } else { // off ethernet
//                 if(reg->r.wifi == 0) {  // wifi off
//                     wifi_sta_info wifi_pf;

//                     ins = {0};
//                     ins.data.r.func = [](char *data) { 
//                         fill_rect(0, 1, 16, 16, BACKGROUND_DOCK);
//                         draw_bitmap(0, 1, no_connect_icon, 16, 16);
//                     };
//                     xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
                    
//                     on_wifi();
//                     reg->r.wifi = connect_wifi(&wifi_pf);
//                     reg->r.update_client = 1;
//                     update_register();

//                     if(reg->r.wifi) {
//                         ins = {0};
//                         ins.data.r.func = [](char *data) { 
//                             fill_rect(0, 1, 16, 16, BACKGROUND_DOCK);
//                             draw_bitmap(0, 1, wifi_icon, 16, 16);
//                         };
//                         xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
//                     } else {
//                         // start lora_sta
//                     }
//                 }
//                 CDT_DEBUG(INFO_LOG, STATUS_SERVICE_TAG, "Ethernet disconnected");
//             }
//         } else {
//             if(reg->r.ethenet == 0) {   // eth not connect
//                 if(reg->r.wifi == 0) {  // wifi off
//                     wifi_sta_info wifi_pf;
//                     ins = {0};
//                     ins.data.r.func = [](char *data) { 
//                         fill_rect(0, 1, 16, 16, BACKGROUND_DOCK);
//                         draw_bitmap(0, 1, no_connect_icon, 16, 16);
//                     };
//                     xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
                    
//                     on_wifi();
//                     reg->r.wifi = connect_wifi(&wifi_pf);
//                     reg->r.update_client = 1;
//                     update_register();

//                     if(reg->r.wifi) {
//                         update_client1();
//                         ins = {0};
//                         ins.data.r.func = [](char *data) { 
//                             fill_rect(0, 1, 16, 16, BACKGROUND_DOCK);
//                             draw_bitmap(0, 1, wifi_icon, 16, 16);
//                         };
//                         xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
//                     } else {
//                         // start lora_sta
//                         ins = {0};
//                         ins.data.r.func = [](char *data) { 
//                             fill_rect(0, 1, 16, 16, BACKGROUND_DOCK);
//                             draw_bitmap(0, 1, no_connect_icon, 16, 16);
//                         };
//                         xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
//                     }
//                 } else {

//                 }
//             } else { // eth connected

//             }
//         }

//         xSemaphoreTake(sync_system.spi1_lan_sd,portMAX_DELAY);
//         end_sd();
//         sd = sd_begin();
//         xSemaphoreGive(sync_system.spi1_lan_sd);

//         if(sys.sys_reg.r.sd != sd) {

//             sys.sys_reg.r.sd = (uint8_t)sd;
//             update_register();
           
//             if(sd) {
//                 ins = {0};
//                 ins.data.r.func = [](char *data) { 
//                     fill_rect(18, 1, 16, 16, BACKGROUND_DOCK);
//                     draw_bitmap(18, 1, micro_sd_icon, 16, 16);
//                 };
//                 xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
//             } else {
//                 ins = {0};
//                 ins.data.r.func = [](char *data) { 
//                     fill_rect(18, 1, 16, 16, BACKGROUND_DOCK);
//                 };
//                 xQueueSend(get_service(DISPLAY_SERVICE)->queue, &ins, TIME_DELAY_QUEUE);
//             }
//         }

//         current_time = xTaskGetTickCount()/configTICK_RATE_HZ;
//         for(int i = 0; i < MAX_LORA_STA; i++) {
//             if(sys.list_sta[i].used) {
//                 if(current_time - sys.list_sta[i].time > TIME_DISTROY_STA_LORA) {

//                     sys.list_sta[i].used = 0;
//                     lora_ins = {0};
//                     service = get_service(MANAGER_HANDLE_LORA);
//                     lora_ins.type = RECEIVE_CONNECT_ERROR;
//                     lora_ins.mes.r.header.r.type = TYPE_CONNECT_ERROR;

//                     xQueueSend(service->queue, &lora_ins, TIME_DELAY_QUEUE);

//                     CDT_DEBUG(INFO_LOG, STATUS_SERVICE_TAG, "Disconnect sta: %02X:%02X:%02X:%02X:%02X:%02X", 
//                         sys.list_sta[i].mac[0], sys.list_sta[i].mac[1], sys.list_sta[i].mac[2], sys.list_sta[i].mac[3], 
//                         sys.list_sta[i].mac[4], sys.list_sta[i].mac[5]);
//                 }
//             }
//         }

//         RtcDateTime now = get_rtc_date_time();
//         if(now.Day() >= 1 && now.Day() <= 5 && check_reset_pzem == 0) {
//             xTaskNotifyGive(get_service(PZEM_SERVICE)->task);
//             vTaskDelay(100/portTICK_PERIOD_MS);
//             reset_pzem();
//             check_reset_pzem = 1;
//         }
//         if(now.Day() > 5) {
//             check_reset_pzem = 0;
//         }

//         ins_uart = {0};
//         while (Serial.available()) {
//             ins_uart.buff[ins_uart.size++] = Serial.read();
//         }
//         if(ins_uart.size) {
//             CDT_DEBUG(INFO_LOG, "UART0", "%s", ins_uart.buff);
//         }

//         vTaskDelay(100/portTICK_PERIOD_MS);
//     }
    
// }