#include <driver/wifi.h>
#include <string.h>
#include <WiFi.h>
#include <list.h>
#include <driver/system.h>

void wifi_event(WiFiEvent_t event) {
    WiFiClass *wifi = device.wifi.wifi;
    switch (event) {
        case ARDUINO_EVENT_WIFI_READY:              CDT_DEBUG(INFO_LOG, WIFI_TAG, "WiFi interface ready"); break;
        case ARDUINO_EVENT_WIFI_SCAN_DONE:          CDT_DEBUG(INFO_LOG, WIFI_TAG, "Completed scan for access points"); break;
        case ARDUINO_EVENT_WIFI_STA_START:          CDT_DEBUG(INFO_LOG, WIFI_TAG, "WiFi client started"); break;
        case ARDUINO_EVENT_WIFI_STA_STOP:           CDT_DEBUG(INFO_LOG, WIFI_TAG, "WiFi clients stopped"); break;
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:      CDT_DEBUG(INFO_LOG, WIFI_TAG, "Connected to access point"); break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:   /*CDT_DEBUG(INFO_LOG, WIFI_TAG, "Disconnected from WiFi access point");*/ break;
        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
            uint32_t ip = (uint32_t) wifi->localIP();
            CDT_DEBUG(INFO_LOG, WIFI_TAG, "Wifi IP address: %d:%d:%d:%d",
                (ip>>0)&0xFF, (ip>>8)&0xFF, (ip>>16)&0xFF, (ip>>24)&0xFF);
            break;
    };
}

void init_wifi() {
    WiFiClass *wifi = device.wifi.wifi;
    // WiFi.disconnect();
    // wifi->mode(WIFI_STA);
    wifi->setSleep(WIFI_PS_MIN_MODEM);
    wifi->onEvent(wifi_event);
    wifi->macAddress(sys.mac);
}

bool connect_wifi(wifi_sta_info *wifi_pf) {
    WiFiClass *wifi = device.wifi.wifi;
    get_wifi_sta_info();
    CDT_DEBUG(INFO_LOG, "Wifi", "SSID: %s", wifi_pf->ssid);
    CDT_DEBUG(INFO_LOG, "Wifi", "Pass: %s", wifi_pf->pass);
    // if(strlen(wifi_pf->ssid) > 0 && strlen(wifi_pf->pass) > 0) {
    //     for(int i = 0; i < 10 && wifi->status() != WL_CONNECTED; i++) {
    //         wifi->begin(wifi_pf->ssid, wifi_pf->pass);
    //         vTaskDelay(1000/portTICK_PERIOD_MS);
    //     }
    // } else 
    //{
        // Call begin() only once. Calling it repeatedly while the station is
        // connecting makes the Arduino core return ESP_ERR_WIFI_STATE.
        if (wifi->status() != WL_CONNECTED) {
            wifi->begin(DEFAULT_WIFI_SSID, DEFAULT_WIFI_PASS);
        }
        for(int i = 0; i < 10 && wifi->status() != WL_CONNECTED; i++) {
            vTaskDelay(1000/portTICK_PERIOD_MS);
        }
    //}
    // Do NOT call reconnect() here: it disconnects an already established
    // link, so status_system_service sees WiFi as off and retries forever.
    if(wifi->status() == WL_CONNECTED) 
    {
        *(uint32_t*)sys.ip = (uint32_t)wifi->localIP();
        sys.sys_reg.r.wifi = 1;
        update_register();
        sys.wifi_info.rssi = wifi->RSSI();
        return true;
    } else {
        sys.sys_reg.r.wifi = 0;
        update_register();
        sys.wifi_info.rssi = -999;
        return false;
    }
}

bool disconnect_wifi() {
    WiFiClass *wifi = device.wifi.wifi;
    bool ret = wifi->disconnect(true);
    if(ret) {
        memset(sys.ip, 0, 4);
        sys.sys_reg.r.wifi = 0;
        update_register();
        return ret;
    }
    return ret;
}

bool off_wifi() {
    WiFiClass *wifi = device.wifi.wifi;
    bool ret = wifi->mode(WIFI_OFF);
    if(ret) {
        memset(sys.ip, 0, 4);
        sys.sys_reg.r.wifi = 0;
        update_register();
        return ret;
    }
    return ret;
}

bool on_wifi() {
    WiFiClass *wifi = device.wifi.wifi;
    return wifi->mode(WIFI_STA);
}

LIST *scan_wifi() {
    WiFiClass *wifi = device.wifi.wifi;
    LIST *list_wifi_sta_info;
    int n = wifi->scanNetworks();

    for(int i = 0; i < n; i++) {
        wifi_sta_info *info = (wifi_sta_info*)pvPortMalloc(sizeof(wifi_sta_info));
        strcpy(info->ssid, wifi->SSID(i).c_str());
        info->rssi = wifi->RSSI(i);
        info->mode = wifi->encryptionType(i);

        CDT_DEBUG(INFO_LOG, WIFI_TAG, "ssid:%s\nrssi:%d\nmode:%d\n", info->ssid, info->rssi, info->mode);
        NODE_LIST *node = (NODE_LIST*)pvPortMalloc(sizeof(NODE_LIST));
        node->data = (void*)info;
        list_add_tail(list_wifi_sta_info, node);
    }
    return list_wifi_sta_info;
}

wifi_sta_info_str scan_wifi_str() {
    WiFiClass *wifi = device.wifi.wifi;
    wifi_sta_info_str info;
    info.size = wifi->scanNetworks();
    // if(buff) vPortFree(buff);
    memset(info.buf, 0, sizeof(info.buf));
    for(int i = 0; i < info.size; i++) {
        sniprintf(info.buf, sizeof(info.buf), "%s %s",info.buf, wifi->SSID(i).c_str());
    }
    return info;
}

bool is_wifi_connected() {
    WiFiClass *wifi = device.wifi.wifi;
    return wifi->status() == WL_CONNECTED;
}
