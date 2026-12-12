#ifndef _SYSTEM_H_
#define _SYSTEM_H_

#include <stdint.h>
#include <memory.h>
#include <freertos/FreeRTOS.h>
#include <freertos/event_groups.h>
#include "freertos/timers.h"
#include <driver/lora.h>
#include <driver/pzem.h>
#include <driver/rtc.h>
#include <driver/sd.h>
#include <driver/tft.h>
#include <driver/wifi.h>
#include <driver/ethernet.h>
#include <crypt/rsa.h>
#include <driver/nvram.h>

#define MAX_NUM_BUFF_LORA 20
#define TIME_DELAY_QUEUE 10/portTICK_PERIOD_MS

typedef enum {
    RSA = 1
} type_encrypt_t;

typedef struct 
{
    uint8_t mac[6];
} mac_t;

typedef union
{
    struct
    {
        uint8_t cpu     : 1;
        uint8_t rtc     : 1;
        uint8_t wifi    : 1;
        uint8_t ethenet : 1;
        uint8_t lora    : 1;
        uint8_t lcd     : 1;
        uint8_t sd      : 1;
        uint8_t pzem    : 1;
        uint8_t usb     : 1;
        uint8_t usb_folow_lora: 1;
        uint8_t reserved: 6;
    } r;
    
    uint16_t system_reg;
} system_reg_t;

typedef struct {
    char api_key[64];
    char email[64];
    char password[64];
    char url[128];
    char usid[64];
} firebase_config_t;


typedef struct {
    uint8_t mac[6];
    uint8_t used;
    uint32_t time;
    rsa_t rsa;
    key_rsa_t key;
    key_rsa_str_t key_str;
} lora_info_t;

typedef struct {
    system_reg_t sys_reg;
    char version[9];
    uint8_t mac[6];
    uint8_t ip[4];
    uint32_t ram_used;
    uint32_t ram_total;
    wifi_sta_info wifi_info;
    //char time_reset_pzem[26]; // dd-mm-yyyy

    // buff_lora_t buff;
    uint32_t time_usb;
    lora_info_t list_sta[MAX_LORA_STA];
    lora_info_t ap;
    firebase_config_t fb_config;
    Preferences prefs;
} system_t;

typedef struct {
    ethernet_t eth;
    wifi_t wifi;
    LORA lora;
    PZEM pzem;
    RTC rtc;
    tft_t tft;
    HardwareSerial *usb;
} device_t;

typedef struct {
    EventGroupHandle_t sys_event;
    SemaphoreHandle_t spi1_lan_sd;
    SemaphoreHandle_t rtc;
    SemaphoreHandle_t lcd;
    SemaphoreHandle_t firebase;
    SemaphoreHandle_t pzem;
} synchronize_system_t;

typedef struct {
    char name[16];
    uint8_t task_id;
    QueueHandle_t queue;
    TaskHandle_t task;
} service_t;

typedef union {
    struct {
        uint8_t wifi        :1;
        uint8_t eth         :1;
        uint8_t sta_lora    :1;
        uint8_t ap_lora     :1;
        uint8_t send_data   :1;
        uint8_t sd          :1;
        uint8_t reverted    :2;
    } r;
    uint8_t setting;
} setting_control_t;

enum {
    PZEM_SERVICE = 1,
    SEND_DATA_SERVICE = 2,
    DISPLAY_SERVICE = 3,
    SD_SERVICE = 4,
    LORA_SERVICE = 5,
    SEND_HANDLE_LORA = 6,
    MANAGER_HANDLE_LORA = 7,
    STATUS_SYSTEM_SERVICE = 8,
    UPDATE_RTC_SERVICE = 9,
    USB_SERVICE = 10,
} service_id_t;

typedef struct {
    service_t service[MAX_SERVICE];
    uint16_t count;
    TimerHandle_t timer_read_sensor;
} system_service_t;

void init_system();
system_t * update_register();
system_reg_t *get_system_reg();
service_t *get_service(uint8_t task_id);
bool check_mac(uint8_t *mac);
lora_info_t* create_lora_sta();
lora_info_t* search_lora_sta(uint8_t *mac);
bool cmp_mac(uint8_t *mac1, uint8_t *mac2);
void printHex(const uint8_t *data, size_t length);

setting_control_t* get_setting();
void save_setting();
wifi_sta_info* get_wifi_sta_info();
void save_wifi_sta_info();

extern synchronize_system_t sync_system;
extern system_t sys;
extern device_t device;
extern system_service_t system_service;
extern uint32_t OEM_hash_key_h;
extern setting_control_t setting;
#endif