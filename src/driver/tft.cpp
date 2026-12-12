#include <driver/tft.h>
#include <hardware_config.h>
#include <driver/system.h>

#define TFT_TAG "TFT"

bool init_tft() {
    tft_t *tft = &device.tft;
    tft_spi.begin(TFT_SCK, -1, TFT_MOSI);
    tft->initR(INITR_BLACKTAB);        // Initialize ST7735R screen
    tft->setSPISpeed(10000000);        // Safe speed for ST7735 after init
    tft->setRotation(3);
    sys.sys_reg.r.lcd = 1;
    update_register();
    CDT_DEBUG(WARNING_LOG, TFT_TAG, "TFT initialized");
    return true;
} 

void draw_text(String text, uint16_t color, uint8_t x, uint8_t y, uint8_t textSize) {
    xSemaphoreTake(sync_system.lcd, portMAX_DELAY);
    tft_t *tft = &device.tft;
    tft->setCursor(x, y);
    tft->setTextColor(color);
    tft->setTextSize(textSize);
    tft->setTextWrap(true);
    tft->print(text);
    xSemaphoreGive(sync_system.lcd);
}  

void draw_bitmap(int16_t x, int16_t y, const uint16_t bitmap[], int16_t w, int16_t h) {
    xSemaphoreTake(sync_system.lcd, portMAX_DELAY);
    device.tft.drawRGBBitmap(x, y, bitmap, w, h);
    xSemaphoreGive(sync_system.lcd);
}

void draw_bitmap(int16_t x, int16_t y, const uint8_t bitmap[], int16_t w, int16_t h) {
    xSemaphoreTake(sync_system.lcd, portMAX_DELAY);
    device.tft.drawBitmap(x, y, bitmap, w, h, ST7735_BLACK);
    xSemaphoreGive(sync_system.lcd);
}

void fill_screen(uint16_t color) {
    xSemaphoreTake(sync_system.lcd, portMAX_DELAY);
    device.tft.fillScreen(color);
    xSemaphoreGive(sync_system.lcd);
}

void set_cursor(int16_t x, uint16_t y) {
    xSemaphoreTake(sync_system.lcd, portMAX_DELAY);
    device.tft.setCursor(x,y);
    xSemaphoreGive(sync_system.lcd);
}

void set_text_color(uint16_t color) {
    xSemaphoreTake(sync_system.lcd, portMAX_DELAY);
    device.tft.setTextColor(color);
    xSemaphoreGive(sync_system.lcd);
}

void set_text_size(uint8_t size) {
    xSemaphoreTake(sync_system.lcd, portMAX_DELAY);
    device.tft.setTextSize(size);
    xSemaphoreGive(sync_system.lcd);
}

void set_text_wrap(uint8_t wrap) {
    xSemaphoreTake(sync_system.lcd, portMAX_DELAY);
    device.tft.setTextWrap(wrap);
    xSemaphoreGive(sync_system.lcd);
}

void fill_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    xSemaphoreTake(sync_system.lcd, portMAX_DELAY);
    device.tft.fillRect(x,y,w,h,color);
    xSemaphoreGive(sync_system.lcd);
}