idf_component_register(SRCS "app_insights.c"
                       INCLUDE_DIRS "include"
                       REQUIRES espressif__esp_insights espressif__esp_rainmaker esp_event espressif__esp_diagnostics)
