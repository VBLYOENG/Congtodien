#include <driver/system.h>
#include<service/lora_service.h>
#include <service/pzem_service.h>
#include <service/tft_service.h>
#include <service/sd_service.h>
#include <service/send_data_service.h>
#include <service/usb_control_service.h>
#include <hardware_config.h>
#include <project_config.h>

#define SYSTEM_TAG "SYSTEM_DEBUG"

void init_system() {
    SPI.begin(ETHERNET_SCK,ETHERNET_MISO,ETHERNET_MOSI);
    sys.sys_reg.system_reg = 0;
    sys.ram_total = ESP.getHeapSize();
    sprintf(sys.version, CDT_MODEL_NAME);
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);   
    init_nvram();
    setting.setting = get_byte_nvram("CDT", 0xFF);
    get_wifi_sta_info();
}
system_t* update_register() {
    if(!setting.r.wifi) {
        sys.sys_reg.r.wifi = 0;
    }
    if(!setting.r.eth) {
        sys.sys_reg.r.ethenet = 0;
    }
    if(!setting.r.sd) {
        sys.sys_reg.r.sd = 0;
    }
    xEventGroupSetBits(sync_system.sys_event, sys.sys_reg.system_reg);
    sys.sys_reg.system_reg = xEventGroupClearBits(sync_system.sys_event, ~sys.sys_reg.system_reg & 0xFFFF);
    CDT_DEBUG(INFO_LOG, SYSTEM_TAG, "System register: 0x%x", sys.sys_reg.system_reg);
    return &sys;
}

system_reg_t *get_system_reg() {
    sys.sys_reg.system_reg = xEventGroupGetBits(sync_system.sys_event);
    return &sys.sys_reg;
}

service_t *get_service(uint8_t task_id) {
    for (uint8_t i = 0; i < MAX_SERVICE; i++)
    {
        if(system_service.service[i].task_id == task_id) {
            return &system_service.service[i];
        }
    }
    return NULL;
}

bool check_mac(uint8_t *mac) {
    return mac[0] + mac[1] + mac[2] + mac[3] + mac[4] + mac[5] != 0;
}

lora_info_t* create_lora_sta() {
    for(int i = 0; i < MAX_LORA_STA; i++) {
        if(!sys.list_sta[i].used) {
            return &sys.list_sta[i];
        }
    }
    return NULL;
}

lora_info_t* search_lora_sta(uint8_t *mac) {
    for(int i = 0; i < MAX_LORA_STA; i++) {
        if(sys.list_sta[i].used && !cmp_mac(sys.list_sta[i].mac, mac)) {
            return &sys.list_sta[i];
        }
    }
    return NULL;
}

bool cmp_mac(uint8_t *mac1, uint8_t *mac2) {
    return memcmp(mac1, mac2, 6) == 0;
}

setting_control_t* get_setting() {
    setting.setting = get_byte_nvram("CDT", 0xFF);
    return &setting;
}

void save_setting() {
    set_byte_nvram("CDT", setting.setting);
}

wifi_sta_info* get_wifi_sta_info() {
    strcpy(sys.wifi_info.ssid, get_string_nvram("STA_SSID").c_str());
    strcpy(sys.wifi_info.pass, get_string_nvram("STA_Pass").c_str());
    return &sys.wifi_info;
}
void save_wifi_sta_info() {
    set_sring_nvram("STA_SSID", String(sys.wifi_info.ssid));
    set_sring_nvram("STA_Pass", String(sys.wifi_info.pass));
}

void printHex(const uint8_t *data, size_t length) {
    for (size_t i = 0; i < length; i++) {
        // In mỗi byte dưới dạng 2 ký tự hex, đảm bảo luôn có 2 chữ số
        Serial.printf("0x%02X,", data[i]);
    }
}

system_t sys = {0};

// Dedicated SPI bus for the TFT. Arduino-ESP32 3.x bit-banged SPI is not
// driving this panel reliably, so use the hardware HSPI peripheral instead.
SPIClass tft_spi(HSPI);

device_t device = {
    .eth = {
        .eth = &Ethernet,
        .eth_client = EthernetClient()
    },
    .wifi = {
        .wifi = &WiFi,
        .wifi_client = WiFiClient()
    },
    .lora = {
        .lora = &LoRa,
        .spi = SPIClass()
    },
    .pzem = PZEM(PZEM_SERIAL, PZEM_RX_PIN, PZEM_TX_PIN),
    .rtc = RTC(Wire),
    .tft = tft_t(&tft_spi, TFT_CS, TFT_DC, TFT_RST),
    .usb = &Serial,
};

synchronize_system_t sync_system = {
    .sys_event = xEventGroupCreate(),
    .spi1_lan_sd = xSemaphoreCreateMutex(),
    .rtc = xSemaphoreCreateMutex(),
    .lcd = xSemaphoreCreateMutex(),
    .firebase = xSemaphoreCreateMutex(),
    .pzem = xSemaphoreCreateMutex()
};

system_service_t system_service = {
    .service = {
        {
            .task_id = PZEM_SERVICE,
            .queue = xQueueCreate(5, sizeof(pzem_service_instruction_t)), 
            .task = NULL
        },
        {
            .task_id = SEND_DATA_SERVICE, 
            .queue = xQueueCreate(20, sizeof(send_service_instruction_t)), 
            .task = NULL
        },
        {
            .task_id = DISPLAY_SERVICE, 
            .queue = xQueueCreate(20, sizeof(instruction_tft_t)), 
            .task = NULL
        },
        {
            .task_id = SD_SERVICE, 
            .queue = xQueueCreate(1, sizeof(sd_service_instruction_t)), 
            .task = NULL
        },
        {
            .task_id = LORA_SERVICE, 
            .queue = xQueueCreate(20, sizeof(lora_service_instruction_t)), 
            .task = NULL
        },
        {
            .task_id = SEND_HANDLE_LORA,
            .queue = xQueueCreate(20, sizeof(lora_service_instruction_t)),
            .task = NULL
        },
        {
            .task_id = MANAGER_HANDLE_LORA,
            .queue = xQueueCreate(20, sizeof(lora_service_instruction_t)),
            .task = NULL
        },
        {
            .task_id = STATUS_SYSTEM_SERVICE,
            .queue = NULL,
            .task = NULL
        },
        {
            .task_id = UPDATE_RTC_SERVICE,
            .queue = NULL,
            .task = NULL
        },
        {
            .task_id = USB_SERVICE,
            .queue = xQueueCreate(20, sizeof(usb_instruction_t)),
            .task = NULL
        }
    },
    .count = 9,
    .timer_read_sensor = xTimerCreate("pzem_timer", TIME_READ_SENSOR, true, NULL, (TimerCallbackFunction_t)[](TimerHandle_t xTimer) {
        service_t *service = get_service(PZEM_SERVICE);
        if(service->task) {
            xTaskNotifyGive(service->task);
        }
    }),
};

setting_control_t setting = {0};

uint32_t OEM_hash_key_h = 12345678;