idf_component_register(SRCS "deye_core.c"
                    INCLUDE_DIRS "include"
                    EMBED_FILES "../version.txt"
                    REQUIRES esp_wifi esp_netif esp_http_server esp_websocket_server)