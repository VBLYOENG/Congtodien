file(GLOB_RECURSE FIREBASE_SRCS "src/*.cpp" "src/*.c")
file(GLOB_RECURSE FIREBASE_HEADERS "src/*.h")

set(FIREBASE_INCLUDE_DIRS "src")
foreach(header ${FIREBASE_HEADERS})
    get_filename_component(header_dir ${header} DIRECTORY)
    list(APPEND FIREBASE_INCLUDE_DIRS ${header_dir})
endforeach()
list(REMOVE_DUPLICATES FIREBASE_INCLUDE_DIRS)

idf_component_register(
    SRCS ${FIREBASE_SRCS}
    INCLUDE_DIRS ${FIREBASE_INCLUDE_DIRS}
    REQUIRES arduino
)

# Firebase-ESP-Client v4.4.17 defines readBytes() with a different signature
# than Arduino's Stream base class. GCC 14 reports this as an error because
# ESP-IDF enables -Werror; keep the library code unchanged.
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-overloaded-virtual)
