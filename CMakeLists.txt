cmake_minimum_required(VERSION 3.16)

add_compile_options(-fdiagnostics-color=always)

# Prune unneeded ESP-IDF components to prevent GCC 15 ICE crash on esp_lcd and accelerate build
set(COMPONENTS main button app_storage light_driver app_wifi app_pm app_cloud app_sync app_ota app_insights esp_pm app_update)

set(PROJECT_VER "1.0.1")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(smart_altar_light)
