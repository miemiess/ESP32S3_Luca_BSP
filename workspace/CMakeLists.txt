cmake_minimum_required(VERSION 3.16)

# Each BSP is a local component. The workspace's own dependency cache stays separate.
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../managed_components")
file(GLOB bsp_build_files CONFIGURE_DEPENDS RELATIVE "${EXTRA_COMPONENT_DIRS}"
     "${EXTRA_COMPONENT_DIRS}/*/CMakeLists.txt")
set(COMPONENTS main)
foreach(bsp_build_file IN LISTS bsp_build_files)
    get_filename_component(bsp_name "${bsp_build_file}" DIRECTORY)
    list(APPEND COMPONENTS "${bsp_name}")
endforeach()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
if(NOT IDF_TARGET STREQUAL "esp32s3")
    message(FATAL_ERROR "This workspace targets esp32s3. Run idf.py set-target esp32s3.")
endif()
project(ESP32S3_Luca_BSP)
