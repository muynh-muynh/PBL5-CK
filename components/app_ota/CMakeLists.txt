idf_component_register(SRCS "app_ota.c"
                       INCLUDE_DIRS "include"
                       EMBED_TXTFILES "server.crt"
                       REQUIRES espressif__esp_rainmaker app_storage app_update esp_event)
