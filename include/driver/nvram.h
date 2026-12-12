#ifndef _NVRAM_H_
#define _NVRAM_H_

#include <Preferences.h>
#include <project_config.h>
#include <project_debug.h>

void init_nvram();
size_t set_byte_nvram(const char* key, uint8_t val);
uint8_t get_byte_nvram(const char* key, uint8_t default_val);
size_t set_sring_nvram(const char* key, String val);
String get_string_nvram(const char* key);

#endif