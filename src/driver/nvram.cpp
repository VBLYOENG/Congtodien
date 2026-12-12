#include <driver/nvram.h>
#include <driver/system.h>

void init_nvram() {
    sys.prefs.begin("CDT", false);
}

size_t set_byte_nvram(const char* key, uint8_t val) {
    return sys.prefs.putUChar(key, val);
}

uint8_t get_byte_nvram(const char* key, uint8_t default_val) {
    return sys.prefs.getUChar(key, default_val);
}

size_t set_sring_nvram(const char* key, String val) {
    return sys.prefs.putString(key, val);
}

String get_string_nvram(const char* key) {
    return sys.prefs.getString(key, "");
}

void distroy_nvram() {
    sys.prefs.end();
}