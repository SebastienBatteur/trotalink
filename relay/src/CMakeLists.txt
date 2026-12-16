idf_component_register(
    SRCS "main.c" "applog.c" "history.c" "mainlink.c" "web.c" "net.c" "auth.c" "ghupdate.c" "bundle.c" "captive.c" "provision.c" "watchauth.c"
    INCLUDE_DIRS "."
    EMBED_TXTFILES "web/index.html" "web/manifest.webmanifest" "web/icon.svg" "web/icon-mask.svg" "web/tlauth.js"
    EMBED_FILES "web/icon-192.png" "web/apple-touch-icon.png"
    PRIV_REQUIRES bt nvs_flash app_update esp_timer esp_event esp_driver_gpio esp_app_format bootloader_support
                  esp_wifi esp_netif esp_http_server esp_http_client mbedtls
                  link uartlink watchstep sha256 pageauth fwsign
)
