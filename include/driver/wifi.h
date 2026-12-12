#ifndef _WIFI_H_
#define _WIFI_H_

#include <WiFi.h>
#include <string.h>
#include <list.h>
#include <project_config.h>
#include <project_debug.h>

#define WIFI_TAG "Wifi"

typedef struct {
    char ssid[32], pass[32];
    int rssi;
    wifi_auth_mode_t mode;
} wifi_sta_info;


typedef struct {
    WiFiClass *wifi;
    WiFiClient wifi_client;
} wifi_t;

typedef struct {
    char buf[1024];
    int size;
} wifi_sta_info_str;

void init_wifi();
bool connect_wifi(wifi_sta_info *wifi_pf);
bool disconnect_wifi();
bool off_wifi();
bool on_wifi();
bool sleep_wifi();
LIST *scan_wifi();
wifi_sta_info_str scan_wifi_str();
bool is_wifi_connected();

#endif