file(GLOB GFX_SRCS "*.cpp" "*.c")

idf_component_register(
    SRCS ${GFX_SRCS}
    INCLUDE_DIRS "."
    REQUIRES arduino adafruit_busio
)
