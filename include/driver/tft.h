#ifndef _TFT_H_
#define _TFT_H_

#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <freertos/event_groups.h>

#define TFT_WIDTH 160
#define TFT_HEIGHT 128

typedef Adafruit_ST7735 tft_t;

extern SPIClass tft_spi;

bool init_tft();
void draw_text(String text, uint16_t color, uint8_t x, uint8_t y, uint8_t textSize);
void draw_bitmap(int16_t x, int16_t y, const uint16_t bitmap[], int16_t w, int16_t h);
void draw_bitmap(int16_t x, int16_t y, const uint8_t bitmap[], int16_t w, int16_t h);
void fill_screen(uint16_t color);
void set_cursor(int16_t x, uint16_t y);
void set_text_color(uint16_t color);
void set_text_size(uint8_t size);
void set_text_wrap(uint8_t wrap);
void fill_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);

#endif