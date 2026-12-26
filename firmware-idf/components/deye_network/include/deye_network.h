#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize Deye Network components
 * 
 * @return esp_err_t 
 */
esp_err_t deye_network_init(void);

/**
 * @brief Start HTTP server
 * 
 * @return esp_err_t 
 */
esp_err_t deye_http_server_start(void);

/**
 * @brief Start WebSocket server
 * 
 * @return esp_err_t 
 */
esp_err_t deye_websocket_server_start(void);

#ifdef __cplusplus
}
#endif