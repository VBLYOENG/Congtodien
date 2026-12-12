file(GLOB BUSIO_SRCS "*.cpp")

idf_component_register(
    SRCS ${BUSIO_SRCS}
    INCLUDE_DIRS "."
    REQUIRES arduino
)
