file(GLOB_RECURSE APP_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/../src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../src/*.cpp"
)

idf_component_register(
    SRCS ${APP_SOURCES}
    INCLUDE_DIRS
        "."
        "../include"
        "../include/commons"
        "../include/crypt"
        "../include/service"
        "../src"
        "../src/crypt"
        "../src/service"
    REQUIRES
        arduino
        ethernet_arduino
        list_lib
        pzem004tv30
        rtc
        lora
        adafruit_gfx
        adafruit_st7735
        adafruit_busio
        firebase_esp_client
        mbedtls
)

# Firebase-ESP-Client v4.4.17 defines readBytes() with a different signature
# than Arduino's Stream base class. GCC 14 reports this as an error because
# ESP-IDF enables -Werror. The app includes the Firebase headers directly, so
# suppress the warning here as well without changing application logic.
target_compile_options(${COMPONENT_LIB} PRIVATE
    -Wno-error=format-truncation
    -Wno-error=format-overflow
    -Wno-error=format-extra-args
    -Wno-error=format
    -Wno-error=maybe-uninitialized
    -Wno-error=uninitialized
    -Wno-error=switch
    -Wno-error=restrict
    -Wno-overloaded-virtual
)