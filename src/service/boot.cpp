#include <service/boot.h>
#include <driver/lora.h>
#include <driver/pzem.h>
#include <driver/rtc.h>
#include <driver/sd.h>
#include <driver/tft.h>
#include <driver/wifi.h>
#include <driver/ethernet.h>
#include <driver/system.h>
#include <driver/firebase.h>
#include <commons/bitmap/sanslab.h>
#include <commons/bitmap/icon.h>
#include <crypt/sha.h>
#include <crypt/rsa.h>

#include <project_debug.h>

#define BOOT_TAG "BOOT"

// Draw logo on TFT screen
void draw_logo(void) {
    fill_screen(ST77XX_WHITE);
    draw_bitmap(40,0,sanslab,80,80);
    draw_text("CTD\n", ST77XX_ORANGE, 50, 80, 3);
}
// Draw background for home screen
void draw_background_home(void) {
    fill_rect(0, 0, TFT_WIDTH, 18, BACKGROUND_DOCK);
    fill_rect(0, 18, TFT_WIDTH, 92, ST7735_WHITE);
    fill_rect(0, 110, TFT_WIDTH, 18, BACKGROUND_DOCK);
    if(sys.sys_reg.r.ethenet) {
        draw_bitmap(0, 1, ethernet_icon, 16, 16);
    } else {
        if(sys.sys_reg.r.wifi) {
            draw_bitmap(0, 1, wifi_icon, 16, 16);
        } else {
            if(sys.ap.used) {
                draw_bitmap(0, 1, lora_icon, 16, 16);
            } else {
                draw_bitmap(0, 1, no_connect_icon, 16, 16);
            }
        }
    }
    if(sys.sys_reg.r.sd) {
        draw_bitmap(18, 1, micro_sd_icon, 16, 16);
    }
}
// Check sign firmware and hardware save in NVRAM
bool check_firmware() {
    bool status = false;
    message_t en, pl;
    rsa_t rsa;
    key_rsa_str_t key_str;
    key_rsa_t key;

    uint8_t input[38], hash[32];

    memcpy(input, OEM_HASH_KEY, 32);
    memcpy(&input[32], sys.mac, 6);
    sha256((uint8_t*)input, 38, hash);
#if defined(DEBUG_MODE) && DEBUG_MODE == 1
    Serial.printf("hash input: ");
    printHex(hash, 32);
    Serial.println();
#endif
// Init key
    init_rsa(&rsa);
    init_key_rsa(&key);
    free_key_rsa_str(&key_str);
    key_str.N.size = strlen((char*)FIRMWARE_MODULE_KEY);
    memcpy(key_str.N.buf, FIRMWARE_MODULE_KEY, key_str.N.size);
    key_str.D.size = strlen((char*)FIRMWARE_PUBLIC_KEY);
    memcpy(key_str.D.buf, FIRMWARE_PUBLIC_KEY, key_str.D.size);
    sprintf(key_str.E.buf, "010001");
    key_str.E.size = strlen(key_str.E.buf);
    convert_str_to_key(&key_str, &key, 1);
    CDT_DEBUG(INFO_LOG, BOOT_TAG, "key E: %s", key_str.E.buf);
    CDT_DEBUG(INFO_LOG, BOOT_TAG, "key N: %s", key_str.N.buf);
    CDT_DEBUG(INFO_LOG, BOOT_TAG, "key D: %s", key_str.D.buf);

    en.size = sys.prefs.getBytes("firmware_key", en.buff, 128); // read encrypt in nvram
    if(en.size > 128) {
        CDT_DEBUG(ERROR_LOG, BOOT_TAG, "Firmware key not found in nvram");
        return false;
    }
#if defined(DEBUG_MODE) && DEBUG_MODE == 1  // Print encrypt in nvram
    Serial.printf("encrypt: ");
    printHex(en.buff, en.size);
    Serial.println();
#endif
    status = decrypt_rsa(&rsa, &key, &en, &pl);
    if(!status) {
        CDT_DEBUG(ERROR_LOG, BOOT_TAG, "Firmware key error");
        return false;
    }
#if defined(DEBUG_MODE) && DEBUG_MODE == 1
    Serial.printf("plan: ");
    printHex(pl.buff, pl.size);
    Serial.println();
#endif
// check
    return !memcmp(pl.buff, hash, pl.size);
}
// Boot
void boot_system(void)
{
    bool ret = false;
    Serial.begin(115200);

    init_system();
    init_wifi();
    ret = init_tft();
    draw_logo();
    ret = true;
    CDT_DEBUG(INFO_LOG, BOOT_TAG, "Check firmware: %d", ret);
#if defined(DEBUG_MODE) && DEBUG_MODE == 0
    if(!ret) {
        draw_text("Signature error\n", ST77XX_ORANGE, 40, 106, 1);
    }
    
    while(!ret);
#endif
    draw_text("Secure by Sanslab\n", ST77XX_ORANGE, 30, 106, 1);
    ret = init_ethernet();
    if(ret || setting.r.wifi == 0) {
        connect_wifi(&sys.wifi_info);
    }
    // if(ret) {
    //     off_wifi();
    // }
    ret = init_sd();
    ret = init_lora();
    ret = init_rtc();
    

    ret = init_pzem();
    ret = init_firebase();
    draw_background_home();

}

