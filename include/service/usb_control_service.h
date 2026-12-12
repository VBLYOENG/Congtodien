#ifndef _USB_CONTROL_SERVICE_H_
#define _USB_CONTROL_SERVICE_H_

#include <project_config.h>
#include <project_debug.h>
#include <driver/system.h>

#define USB_CONTROL_SERVICE_TAG "USB_CONTROL_SERVICE"

enum {
    USB_CONNECT                                 = 0x20,
    USB_DISCONNECT                              = 0x21,
    USB_DATA_SYSTEM                             = 0x22,
    USB_STATUS_SYSTEM                           = 0x23,
    USB_CONFIG_SYSTEM                           = 0x24,
    USB_WIFI_INFO                               = 0x25,
    USB_LORA_INFO                               = 0x26,
    USB_DATA_PZEM                               = 0x27,
    USB_ETH_INFO                                = 0x28,
    USB_SETTING_TIME                            = 0x29,
    USB_ECHO_TEXT                               = 0x2A,


    USB_SCAN_WIFI                               = 0x40,
    USB_CONNECT_WIFI                            = 0x41,
    USB_CHANGE_WIFI                             = 0x42,
    USB_CHANGE_ETH                              = 0x43,
    USB_SCAN_LORA                               = 0x44,
    USB_CONNECT_LORA                            = 0x45,
    USB_CHANGE_STA_LORA                         = 0x46,
    USB_CHANGE_AP_LORA                          = 0x47,
    USB_RESET_PZEM                              = 0x48,
    USB_SIGNATURE_FIRMWARE                      = 0x49,
    USB_REMOVE_SIGNATURE_FIRMWARE               = 0x4A,
} usb_instruction_type_t;

enum {
    USB_SEND                                    = 0x00,
    USB_RECEIVE                                 = 0x01,
} usb_type_t;

#pragma pack(1)
typedef struct {
    uint8_t task_id;
    uint8_t type;
    union {
        uint8_t ins[516];
        struct {
            uint8_t data[512];
            uint32_t size;
        } r;
    } data;
} usb_instruction_t;
#pragma pack()

void printHex(const uint8_t *data, size_t length);
bool hexToBytes(const char *hex_str, uint8_t *byte_array, size_t byte_array_len);
void usb_control_service(void *pv);

#endif