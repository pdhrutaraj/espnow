idf_component_register(
    SRCS "espnowtouch.c"
    INCLUDE_DIRS "."

    REQUIRES
        lvgl              # UI framework
        esp_lcd           # Common LCD abstraction
        esp_wifi          # For ESP-NOW
        esp_netif         # Required by ESP-NOW init
        esp_event
        esp_timer
        driver            # SPI + GPIO drivers

    PRIV_REQUIRES
        nvs_flash         # for saving peer MAC
)

