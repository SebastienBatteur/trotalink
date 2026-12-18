idf_component_register(
    SRCS "main.c" "control.c" "settings.c" "ble_core.c" "ble_treadmill.c" "ble_footpod.c" "ble_hr.c"
         "relay_link.c" "remote.c" "console.c" "led.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES bt nvs_flash esp_event app_update esp_timer esp_driver_gpio esp_driver_usb_serial_jtag
                  bootloader_support esp_app_format esp_hw_support
                  ftms footpod safety pacer hrreg workout watchstep watchfollow link uartlink course essai sha256 profiles
)
