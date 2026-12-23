idf_component_register(SRCS "app_sync.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_wifi esp_common esp_timer nvs_flash app_storage)
