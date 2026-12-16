idf_component_register(SRCS "fwsign.c" INCLUDE_DIRS "include"
                       REQUIRES esp_partition
                       PRIV_REQUIRES sha256 app_update bootloader_support mbedtls log)
