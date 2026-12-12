#include <service/usb_control_service.h>
#include <driver/wifi.h>
#include <project_debug.h>
#include <crypt/rsa.h>
#include <commons/message.h>
#include <crypt/sha.h>

#define USB_SERVICE_TAG "USB_SERVICE"

#define DEBUG_USB 0

#if defined(DEBUG_MODE) && DEBUG_MODE == 1
#undef DEBUG_USB
#define DEBUG_USB 1
#endif

bool hexToBytes(const char *hex_str, uint8_t *byte_array, size_t byte_array_len) {
    size_t hex_len = strlen(hex_str);
    // Kiểm tra độ dài hex string (phải là số chẵn và đủ cho byte_array_len)
    if (hex_len != 2 * byte_array_len) {
        // Serial.println("Error: Hex string length does not match expected byte array length!");
        return false;
    }

    for (size_t i = 0; i < hex_len; i += 2) {
        char hex_pair[3] = {hex_str[i], hex_str[i + 1], '\0'};
        byte_array[i / 2] = (uint8_t)strtol(hex_pair, NULL, 16);
    }
    return true;
}
void hex_array_to_string(uint8_t *hex_array, int len, char *out_str) {
    for (int i = 0; i < len; i++) {
        sprintf(out_str + i * 2, "%02X", hex_array[i]);
        // %02X: luôn in 2 ký tự, thêm số 0 nếu cần
    }
    out_str[len * 2] = '\0'; // Kết thúc chuỗi
}

// sign firmware if on debug mode or debug usb
#if defined(DEBUG_USB) && DEBUG_USB == 1
bool sign_firmware(bool type) {
    rsa_t rsa;
    key_rsa_t key;
    key_rsa_str_t key_str;
    message_t in, en;
    uint8_t input[38];
    bool status = false;

    memcpy(input, OEM_HASH_KEY, 32);
    memcpy(&input[32], sys.mac, 6);

    device.usb->printf("input: ");
    printHex(input, 38);
    device.usb->println();

    sha256(input, 38, in.buff);
    in.size = 32;

    device.usb->printf("hash: ");
    printHex(in.buff, 32);
    device.usb->println();

    init_rsa(&rsa);
    init_key_rsa(&key);
    free_key_rsa_str(&key_str);
    
    if(type) {
        generate_key_rsa(&rsa, &key);
        convert_key_to_str(&key, &key_str, 1);
    } else {
        key_str.N.size = strlen((char*)FIRMWARE_MODULE_KEY);
        memcpy(key_str.N.buf, FIRMWARE_MODULE_KEY, key_str.N.size);
        key_str.D.size = strlen((char*)FIRMWARE_PUBLIC_KEY);
        memcpy(key_str.D.buf, FIRMWARE_PUBLIC_KEY, key_str.D.size);
        sprintf(key_str.E.buf, "010001");
        key_str.E.size = strlen(key_str.E.buf);
        convert_str_to_key(&key_str, &key, 1);
    }
    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "key E: %s", key_str.E.buf);
    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "key N: %s", key_str.N.buf);
    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "key D: %s", key_str.D.buf);
    
    status = encrypt_rsa(&rsa, &key, &in, &en);

    device.usb->printf("encrypt: ");
    printHex(en.buff, en.size);
    device.usb->println();

    sys.prefs.putBytes("firmware_key", en.buff, en.size);

    return status;
}

bool remove_sign_firmware() {
    bool status = sys.prefs.remove("firmware_key");
    return status;
}
#endif

void usb_control_service(void *pv) {
    usb_instruction_t ins;
    uint8_t *data = ins.data.r.data;
    PZEM_DATA pzem_data = {};
    key_rsa_t key1;
    rsa_t rsa1;
    key_rsa_str_t key_str1;
    usb_instruction_t ins_send = {};
    message_t en, pl, en1;
    bool r = 0;
    char c = 0x20;

    while (true)
    {
        // check usb received
        ins = {};
        while (device.usb->available()) {
            ins.data.r.data[ins.data.r.size++] = device.usb->read();
        }
        if(ins.data.r.size > 0 ) {
#if defined(DEBUG_USB) && DEBUG_USB == 1
            if(sys.sys_reg.r.usb || ins.data.r.data[6] == USB_CONNECT || 1)
#else
            if(sys.sys_reg.r.usb || ins.data.r.data[6] == USB_CONNECT) // check on usb
#endif
            {
                ins.task_id = USB_SERVICE;
                ins.type = USB_RECEIVE;
                // CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "%s", ins.data.r.data);
            } else {
                ins.data.r.size = 0;
            }
        }

        if(ins.data.r.size > 0) {
            
            if (ins.type == USB_SEND) {
                
            } else if (ins.type == USB_RECEIVE) {

                ins_send = {};
                c = data[5];
                switch (data[5]) {
                case USB_CONNECT:
                    if(data[7] == 'P' && data[8] == 'K') {
                        init_rsa(&rsa1);
                        init_key_rsa(&key1);
                        free_key_rsa_str(&key_str1);
                        generate_key_rsa(&rsa1, &key1);
                        convert_key_to_str(&key1, &key_str1, 1);
                        // CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "key N: %s", key_str1.N.buf);
                        // CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "key D: %s", key_str1.D.buf);
                        sprintf((char*)ins_send.data.r.data, "$USB %c PK %s $END", c, key_str1.N.buf);
                        device.usb->print((char*)ins_send.data.r.data);
                    }
                    if(data[7] == 'E' && data[8] == 'N') {
                        en = {};
                        pl = {};
                        en1 = {};
                        // CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "%s", data);
                        sscanf((char*)data, "$USB   EN %s $END", en.buff);
                        en.size = strlen((char*)en.buff);
#if defined(DEBUG_USB) && DEBUG_USB == 1
                        device.usb->printf("cerpher: %s %d\n", en.buff, en.size);
#endif
                        if(hexToBytes((char*)en.buff, en1.buff, en1.size = en.size / 2)) {
                            decrypt_rsa(&rsa1, &key1, &en1, &pl);
                        }
                        
                        // CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "%s %d ", pl.buff, pl.size);
#if defined(DEBUG_USB) && DEBUG_USB == 1
                        device.usb->printf("plan: %s %d\n", pl.buff, pl.size);
#endif
                        if(!memcmp(pl.buff, OEM_HASH_KEY_APP, 6)) {
                            sys.sys_reg.r.usb = 1;
                            sys.time_usb = xTaskGetTickCount()/configTICK_RATE_HZ;
                            // CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB CONNECTED");
                            device.usb->printf("$USB %c OK $END\n", c);
                        } else {
                            sys.sys_reg.r.usb = 0;
                            // CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB CONNECTED");
                            device.usb->printf("$USB %c ER $END\n", c);
                        }           
                    }
                    break;

                case USB_DISCONNECT:
                    sys.sys_reg.r.usb = 0;
                    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB DISCONNECTED");
                    break;
                case USB_DATA_SYSTEM:
                    c = USB_DATA_SYSTEM;
                    device.usb->printf("$USB %c %s %s %X:%X:%X:%X:%X:%X %X:%X:%X:%X $END\n", c, "CDT", sys.version, sys.mac[0],
                        sys.mac[1], sys.mac[2], sys.mac[3], sys.mac[4], sys.mac[5], sys.ip[0], sys.ip[1], 
                        sys.ip[2], sys.ip[3]);
                    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB GET DATA");
                    break;
                case USB_STATUS_SYSTEM:
                    device.usb->printf("[USB] %X %04X", USB_STATUS_SYSTEM, sys.sys_reg.system_reg);
                    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB GET STATUS: %s", data + 1);
                    break;
                case USB_WIFI_INFO:
                    c = USB_WIFI_INFO;
                    device.usb->printf("$USB %c %d %d %s %d %X:%X:%X:%X:%X:%X %X:%X:%X:%X $END\n", c, setting.r.wifi,
                         sys.sys_reg.r.wifi, sys.wifi_info.ssid, device.wifi.wifi->RSSI(),  sys.mac[0],
                        sys.mac[1], sys.mac[2], sys.mac[3], sys.mac[4], sys.mac[5], sys.ip[0], sys.ip[1], 
                        sys.ip[2], sys.ip[3]);
                    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB GET WIFI INFO");
                    break;

                case USB_ETH_INFO:
                    c = USB_ETH_INFO;
                     device.usb->printf("$USB %c %d %d %X:%X:%X:%X:%X:%X %X:%X:%X:%X $END\n", c, setting.r.eth,
                         sys.sys_reg.r.ethenet,  sys.mac[0],
                        sys.mac[1], sys.mac[2], sys.mac[3], sys.mac[4], sys.mac[5], sys.ip[0], sys.ip[1], 
                        sys.ip[2], sys.ip[3]);
                    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB GET ETH INFO");
                    break;

                case USB_LORA_INFO:
                    c = USB_LORA_INFO;
                    device.usb->printf("[USB] %c %X:%X:%X:%X:%X:%X %d %X:%X:%X:%X:%X:%X %d %d %X:%X:%X:%X:%X:%X %d %X:%X:%X:%X:%X:%X %d %X:%X:%X:%X:%X:%X %d %d $END", c, 
                        sys.mac[0], sys.mac[1], sys.mac[2], sys.mac[3], sys.mac[4], sys.mac[5],
                        setting.r.ap_lora,
                        sys.ap.mac[0], sys.ap.mac[1], sys.ap.mac[2], sys.ap.mac[3], sys.ap.mac[4], sys.ap.mac[5], sys.ap.used,
                        setting.r.sta_lora,
                        sys.list_sta[0].mac[0], sys.list_sta[0].mac[1], sys.list_sta[0].mac[2], sys.list_sta[0].mac[3],
                        sys.list_sta[0].mac[4], sys.list_sta[0].mac[5], sys.list_sta[0].used,
                        sys.list_sta[1].mac[0], sys.list_sta[1].mac[1], sys.list_sta[1].mac[2], sys.list_sta[1].mac[3],
                        sys.list_sta[1].mac[4], sys.list_sta[1].mac[5], sys.list_sta[1].used,
                        sys.list_sta[2].mac[0], sys.list_sta[2].mac[1], sys.list_sta[2].mac[2], sys.list_sta[2].mac[3],
                        sys.list_sta[2].mac[4], sys.list_sta[2].mac[5], sys.list_sta[2].used, device.lora.ok);
                    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB GET LORA INFO: %s", data + 1);
                    break;
                
                case USB_DATA_PZEM:
                    c = USB_DATA_PZEM;
                    pzem_data = {};
                    get_data_pzem(&pzem_data);
                    device.usb->printf("$USB %c %.2f %.2f %.2f %.2f %2.f %.2f %s %d %d $END\n", c, 
                        pzem_data.volt, pzem_data.current, pzem_data.power, pzem_data.energy, pzem_data.frequency, pzem_data.pf, pzem_data.time.buf,
                        ESP.getFreeHeap(), ESP.getHeapSize());
                    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB GET PZEM DATA: %s", data + 1);
                    break;

                case USB_RESET_PZEM:
                    r = reset_pzem();
                    device.usb->printf("$USB Reset PZEM %d", USB_CHANGE_WIFI, r);
                    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB reset PZEM");
                    break;
                case USB_CHANGE_WIFI:
                    
                    setting.r.wifi = !setting.r.wifi;
                    save_setting();
                    device.usb->printf("$USB %x %d", USB_CHANGE_WIFI, setting.r.wifi);
                    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB CHANGE WIFI: %d", setting.r.wifi);
                    
                    break;
                case USB_CHANGE_ETH:
                    
                    setting.r.eth = !setting.r.eth;
                    save_setting();
                    device.usb->printf("$USB %x %d", USB_CHANGE_ETH, setting.r.eth);
                    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB CHANGE ETH: %d", setting.r.eth);
                    
                    break;
                case USB_CHANGE_AP_LORA:
                    
                    setting.r.ap_lora = !setting.r.ap_lora;
                    save_setting();
                    device.usb->printf("$USB %x %d", USB_CHANGE_AP_LORA, setting.r.ap_lora);
                    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB CHANGE AP LORA: %d", setting.r.ap_lora);
                    
                    break;
                case USB_CHANGE_STA_LORA:
                    
                    setting.r.sta_lora = !setting.r.sta_lora;
                    save_setting();
                    device.usb->printf("$USB %x %d", USB_CHANGE_STA_LORA, setting.r.sta_lora);
                    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB CHANGE STA LORA: %d", setting.r.sta_lora);
                    
                    break;
                case USB_SCAN_WIFI:
                    c = USB_SCAN_WIFI;
                    if(setting.r.wifi == 1) {
                        wifi_sta_info_str info = scan_wifi_str();
                        device.usb->printf("$USB %c %s $END", c, info.buf);
                        CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB SCAN WIFI");
                    }
                    break;
                case USB_CONNECT_WIFI:
                    c = USB_CONNECT_WIFI;
                    if(setting.r.wifi == 1) {
                        wifi_sta_info info = {};
                        sscanf((char*)&data[7], "%s %s", info.ssid, info.pass);
                        disconnect_wifi();
                        bool ret = connect_wifi(&info);
                        vTaskDelay(1000/portTICK_PERIOD_MS);
                        if(ret) {
                            strcpy(sys.wifi_info.ssid, info.ssid);
                            strcpy(sys.wifi_info.pass, info.pass);
                            save_wifi_sta_info();
                            CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB CONNECT WIFI SUCCESS");
                        }
                        device.usb->printf("$USB %c %d $END\n", c, ret);
                        CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB CONNECT WIFI");
                    }
                    break;
#if defined(DEBUG_USB) && DEBUG_USB == 1
                case USB_SIGNATURE_FIRMWARE:
                    r = sign_firmware((data[7] == 0x20) ? true : false);
                    device.usb->printf("$USB %d Sign Firmware\n", r);
                    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB SIGN FIRMWARE");
                    break;

                case USB_REMOVE_SIGNATURE_FIRMWARE:
                    r = remove_sign_firmware();
                    device.usb->printf("$USB %d Remove Sign Firmware\n", r);
                    CDT_DEBUG(INFO_LOG, USB_SERVICE_TAG, "USB REMOVE SIGN FIRMWARE");
                    break;
#endif
                default:
                    break;
                }
            }

        }

        vTaskDelay(1000/portTICK_PERIOD_MS);
    }
    
}