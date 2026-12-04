idf_component_register(SRCS "app_pm.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_pm esp_driver_gpio esp_wifi esp_event)
