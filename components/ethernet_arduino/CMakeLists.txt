file(GLOB ETHERNET_SRCS "src/*.cpp" "src/utility/*.cpp")

idf_component_register(
    SRCS ${ETHERNET_SRCS}
    INCLUDE_DIRS "src" "src/utility"
    REQUIRES arduino
)
