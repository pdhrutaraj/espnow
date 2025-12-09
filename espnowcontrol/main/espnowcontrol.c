#include <stdio.h>
#include <string.h>
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_now.h"
#include "nvs_flash.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LED_GPIO   2
#define BTN_GPIO   0

// CHANGE THIS TO THE OTHER ESP32’s MAC!!!
// chip A:
//STA MAC: 14:33:5C:03:15:64

//chip B:
//STA MAC: 8C:4F:00:12:4C:DC
//for B flash uncomment A
static uint8_t peer_mac[6] = {0x14,0x33,0x5C,0x03,0x15,0x64}; //A
//for A flash uncomment B
//static uint8_t peer_mac[6] = {0x8C,0x4F,0x00,0x12,0x4C,0xDC}; //B

typedef struct {
    uint8_t cmd;   // 1 = toggle LED
} message_t;

static void on_data_recv(const esp_now_recv_info_t *info,
                         const uint8_t *data, int len)
{
    if (len != sizeof(message_t)) return;

    message_t msg;
    memcpy(&msg, data, len);

    if (msg.cmd == 1) {
        gpio_set_level(LED_GPIO, !gpio_get_level(LED_GPIO));
        printf("RX: Toggle command received. LED now %d\n",
               gpio_get_level(LED_GPIO));
    }
}

static void on_data_sent(const wifi_tx_info_t *info, esp_now_send_status_t status)
{
    printf("TX to %02X:%02X:%02X:%02X:%02X:%02X → %s\n",
        info->des_addr[0], info->des_addr[1], info->des_addr[2],
        info->des_addr[3], info->des_addr[4], info->des_addr[5],
        status == ESP_NOW_SEND_SUCCESS ? "OK" : "FAIL");
}

void button_task(void *arg)
{
    int last_state = 1;

    while (1) {
        int state = gpio_get_level(BTN_GPIO);

        if (state == 0 && last_state == 1) {   // falling edge
            printf("Button pressed → sending command\n");

            message_t msg = { .cmd = 1 };
            esp_now_send(peer_mac, (uint8_t*)&msg, sizeof(msg));
        }

        last_state = state;
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void app_main(void)
{
    nvs_flash_init();
    esp_netif_init();
    esp_event_loop_create_default();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_start();

    // GPIO
    gpio_config_t io = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << LED_GPIO
    };
    gpio_config(&io);

    gpio_config_t btn = {
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = 1,
        .pin_bit_mask = 1ULL << BTN_GPIO
    };
    gpio_config(&btn);

    // ESP-NOW
    esp_now_init();
    esp_now_register_recv_cb(on_data_recv);
    esp_now_register_send_cb(on_data_sent);

    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, peer_mac, 6);
    peer.ifidx = WIFI_IF_STA;
    peer.channel = 0;
    esp_now_add_peer(&peer);

    // Create monitoring task
    xTaskCreate(button_task, "button_task", 4096, NULL, 5, NULL);
}

