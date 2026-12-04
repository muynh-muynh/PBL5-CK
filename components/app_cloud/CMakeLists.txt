idf_component_register(SRCS "app_cloud.c"
                       INCLUDE_DIRS "include"
                       REQUIRES espressif__esp_rainmaker espressif__rmaker_time_sync espressif__esp_schedule espressif__rmaker_system_ctrl)
