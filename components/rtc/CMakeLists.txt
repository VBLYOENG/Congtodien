file(GLOB RTC_SRCS "src/*.cpp")

idf_component_register(
    SRCS ${RTC_SRCS}
    INCLUDE_DIRS "src"
    REQUIRES arduino
)
