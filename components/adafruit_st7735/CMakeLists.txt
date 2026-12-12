file(GLOB ST7735_SRCS "*.cpp" "*.c")

idf_component_register(
    SRCS ${ST7735_SRCS}
    INCLUDE_DIRS "."
    REQUIRES arduino adafruit_gfx adafruit_busio
)
