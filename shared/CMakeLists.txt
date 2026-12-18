# Code shared by both firmwares (headers for the Core <-> Limbs link, etc.).
# This one file serves both build systems.

if(ESP_PLATFORM)
    # ESP-IDF build (core/). Becomes a component named "shared".
    # core/CMakeLists.txt adds this folder via EXTRA_COMPONENT_DIRS, and
    # core/main/CMakeLists.txt lists it under REQUIRES.
    idf_component_register(INCLUDE_DIRS "include")
else()
    # Pico SDK build (limbs/). Header-only interface library.
    # limbs/CMakeLists.txt pulls it in with add_subdirectory().
    add_library(sprk_shared INTERFACE)
    target_include_directories(sprk_shared INTERFACE ${CMAKE_CURRENT_LIST_DIR}/include)
endif()
