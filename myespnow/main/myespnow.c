// Copyright © 2025 Prakash Dhrutaraj
// pdhrutaraj@gmail.com
// +92-9820856498
// All Rights Reserved

#include <stdio.h>
#include <string.h>
#include "esp_wifi.h"
#include "esp_mac.h"
#include "esp_now.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
//chip A:
//STA MAC: 14:33:5C:03:15:64
//static uint8_t peer_mac[6] = {0x14,0x33,0x5C,0x03,0x15,0x64};  // CHANGE to other ESP MAC
//chip B:
//STA MAC: 8C:4F:00:12:4C:DC
static uint8_t peer_mac[6] = {0x8C,0x4F,0x00,0x12,0x4C,0xDC};  // CHANGE to other ESP MAC

//-------------------------------------------------------
// RX Callback (IDF 5.x API)
//-------------------------------------------------------
static void on_data_recv(const esp_now_recv_info_t *recv_info,
                         const uint8_t *data, int data_len)
{
    printf("\n--- ESP-NOW RX ---\n");

    // RSSI now via pointer (IDF5)
    int rssi = recv_info->rx_ctrl->rssi;

    printf("From: %02X:%02X:%02X:%02X:%02X:%02X\n",
           recv_info->src_addr[0], recv_info->src_addr[1],
           recv_info->src_addr[2], recv_info->src_addr[3],
           recv_info->src_addr[4], recv_info->src_addr[5]);

    printf("RSSI: %d dBm\n", rssi);

    printf("Data (%d bytes): %.*s\n", data_len, data_len, data);
}

//-------------------------------------------------------
// TX Callback (IDF 5.x API)
//-------------------------------------------------------
static void on_data_sent(const wifi_tx_info_t *info, esp_now_send_status_t status)
{
    const uint8_t *mac = info->des_addr;   // IDF5 field

    printf("\n--- ESP-NOW TX STATUS ---\n");
    printf("To: %02X:%02X:%02X:%02X:%02X:%02X ",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    printf("Status: %s\n", status == ESP_NOW_SEND_SUCCESS ? "SUCCESS" : "FAIL");
}

//-------------------------------------------------------
static void tx_task(void *arg)
{
    while (1) {
        const char *msg = "Hello from ESP32 A!";
        esp_now_send(peer_mac, (const uint8_t*)msg, strlen(msg));
        vTaskDelay(pdMS_TO_TICKS(2000));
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

    // Init ESP-NOW
    esp_now_init();

    // Register callbacks
    esp_now_register_recv_cb(on_data_recv);
    esp_now_register_send_cb(on_data_sent);

    // Add peer
    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, peer_mac, 6);
    peer.channel = 0;
    peer.ifidx = WIFI_IF_STA;

    esp_now_add_peer(&peer);

    // Start TX task
    xTaskCreate(tx_task, "tx_task", 4096, NULL, 5, NULL);
}

