# The following five lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)

# Local C helper library (list.h) lives outside the ESP-IDF components tree.
set(EXTRA_COMPONENT_DIRS "lib/list_lib")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(codecongtodien)
