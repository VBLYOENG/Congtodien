#include <driver/firebase.h>
#include <driver/system.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

void networkConnection_eth() {}
void networkStatusRequestCallback_eth() {fb.fbdo.setNetworkStatus(true);}
void networkConnection_wifi() {}
void networkStatusRequestCallback_wifi() {fb.fbdo.setNetworkStatus(true);}


void update_client() {
    // xSemaphoreTake(sync_system.firebase, portMAX_DELAY);
    system_reg_t *reg = get_system_reg();
    if(reg->r.ethenet) {
        // CDT_DEBUG(INFO_LOG, )
        fb.fbdo.setGenericClient(&device.eth.eth_client, networkConnection_eth, networkStatusRequestCallback_eth);
    } else {
        fb.fbdo.setGenericClient(&device.wifi.wifi_client, networkConnection_wifi, networkStatusRequestCallback_wifi);
    }
    // xSemaphoreGive(sync_system.firebase);
}

void update_config_firebase() {
    xSemaphoreTake(sync_system.firebase, portMAX_DELAY);
    firebase_config_t *cf = &sys.fb_config;
    if(strlen(cf->api_key) && strlen(cf->email) && strlen(cf->password) && strlen(cf->url)) {
        fb.config.api_key = cf->api_key;
        fb.auth.user.email = cf->email;
        fb.auth.user.password = cf->password;
        fb.config.database_url = cf->url;
    } else {
        fb.config.api_key = API_KEY;
        fb.auth.user.email = USER_EMAIL;
        fb.auth.user.password = USER_PASSWORD;
        fb.config.database_url = DATABASE_URL;
    }
    xSemaphoreGive(sync_system.firebase);
}
bool init_firebase() {
    update_config_firebase();
    
    fb.fbdo.setResponseSize(8192);
    fb.config.token_status_callback = tokenStatusCallback;
    fb.config.max_token_generation_retry = 5;
    fb.fbdo.setBSSLBufferSize(2048, 1024);
    update_client();
    fb.firebase->setFloatDigits(4);
    fb.firebase->reconnectNetwork(true);
    fb.firebase->reconnectWiFi(true);
    return true;
}

bool send_data_to_firebase(char *path, char *data) {
    FirebaseJson json;
    json.setJsonData(data);
    firebase_config_t *cf = &sys.fb_config;
    char path_val[128];
    xSemaphoreTake(sync_system.firebase, portMAX_DELAY);
    update_client();
    if(!fb.firebase->ready()) {
        firebase_config_t *cf = &sys.fb_config;
        if(strlen(cf->api_key) && strlen(cf->email) && strlen(cf->password) && strlen(cf->url)) {
            fb.config.api_key = cf->api_key;
            fb.auth.user.email = cf->email;
            fb.auth.user.password = cf->password;
            fb.config.database_url = cf->url;
        } else {
            fb.config.api_key = API_KEY;
            fb.auth.user.email = USER_EMAIL;
            fb.auth.user.password = USER_PASSWORD;
            fb.config.database_url = DATABASE_URL;
        }
        system_reg_t *reg = get_system_reg();
        update_register();
        fb.firebase->begin(&fb.config, &fb.auth);
        strcpy(cf->usid, fb.auth.token.uid.c_str());
    }
    if(fb.firebase->ready()) {
        // if(strlen(cf->usid) == 0) {
        //     return false;
        // }
        // sprintf(path_val, "/%s", cf->usid, path);
        
        bool ret = fb.firebase->RTDB.setJSON(&fb.fbdo, path, &json);
        json.clear();
        xSemaphoreGive(sync_system.firebase);
        return ret;
    } else {
        xSemaphoreGive(sync_system.firebase);
        return false;
    }
}

info_get_server_t get_info_from_firebase(char *path) {
    info_get_server_t info;
    char path_val[64];
    xSemaphoreTake(sync_system.firebase, portMAX_DELAY);
    if(!fb.firebase->ready()) {
        update_config_firebase();
        system_reg_t *reg = get_system_reg();
        update_register();
        fb.firebase->begin(&fb.config, &fb.auth);
    }
    if(fb.firebase->ready()) {
        sprintf(path_val, "%s/time_rst", path);
        fb.firebase->RTDB.getString(&fb.fbdo, path_val , info.time_reset_pzem);
        sprintf(path_val, "%s/version", path);
        fb.firebase->RTDB.getString(&fb.fbdo, path_val , info.version);
    }
    xSemaphoreGive(sync_system.firebase);
    return info;
}

firebase_t fb = {
    .firebase = &Firebase,
    .fbdo = FirebaseData(),
    .auth = FirebaseAuth(),
    .config = FirebaseConfig()
};