# Code ESP-IDF seulement (dans src/ : exclu des tests PC).
idf_component_register(SRCS "src/uartlink.c" INCLUDE_DIRS "include"
                       REQUIRES link PRIV_REQUIRES esp_driver_uart app_update esp_timer fwsign)
