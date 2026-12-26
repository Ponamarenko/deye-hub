idf_component_register(SRCS "deye_network.c"
                    INCLUDE_DIRS "include"
                    REQUIRES esp_wifi esp_netif esp_http_server esp_websocket_server)