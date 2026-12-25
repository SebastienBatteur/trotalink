idf_component_register(
    SRCS "main.c" "applog.c" "history.c" "mainlink.c" "web.c" "net.c" "auth.c" "ghupdate.c" "bundle.c" "captive.c" "provision.c" "watchauth.c" "jlog.c" "quiet.c"
    INCLUDE_DIRS "."
    EMBED_TXTFILES "web/manifest.webmanifest" "web/icon.svg" "web/icon-mask.svg" "web/tlauth.js"
    EMBED_FILES "web/gen/index_fr.html.gz" "web/gen/index_en.html.gz" "web/gen/index_nl.html.gz" "web/gen/index_de.html.gz"
                "web/icon-192.png" "web/apple-touch-icon.png"
    PRIV_REQUIRES bt nvs_flash app_update esp_timer esp_event esp_driver_gpio esp_app_format bootloader_support
                  esp_wifi esp_netif esp_http_server esp_http_client mbedtls
                  link uartlink watchstep sha256 pageauth fwsign journal netfilter esp_partition lwip
)

# Filtre des paquets reçus pendant une mise à jour (quiet.c) : point d'entrée prévu par ESP-IDF.
idf_component_get_property(lwip_lib lwip COMPONENT_LIB)
target_compile_definitions(${lwip_lib} PRIVATE "ESP_IDF_LWIP_HOOK_FILENAME=\"quiet_hook.h\"")
target_include_directories(${lwip_lib} PRIVATE "${CMAKE_CURRENT_LIST_DIR}")
