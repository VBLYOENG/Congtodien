#ifndef _HARDWARE_CONFIG_H_
#define _HARDWARE_CONFIG_H_

#define PZEM_SERIAL Serial2
#define PZEM_RX_PIN 16
#define PZEM_TX_PIN 17

#define SD_CS           15
#define SD_MOSI         23
#define SD_MISO         19
#define SD_SCK          18

#define TFT_CS          33
#define TFT_DC          25
#define TFT_MOSI        26
#define TFT_SCK         27
#define TFT_RST         32

#define LORA_FREQUENCY  915E6
#define LORA_CS         12
#define LORA_RST        0
#define LORA_IRQ        2
#define LORA_SCK        14
#define LORA_MISO       13
#define LORA_MOSI       4

#define ETHERNET_SCK    18
#define ETHERNET_MOSI   23
#define ETHERNET_MISO   19
#define ETHERNET_CS     5

#endif