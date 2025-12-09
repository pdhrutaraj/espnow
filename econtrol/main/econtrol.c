/*
  ESP-NOW setup web UI + LED toggle example (ESP-IDF v5.x)

  Flow:
  - If peer MAC not stored in NVS OR RESET button held at boot:
      -> Start WiFi AP "ESPNOW-SETUP"
      -> Serve simple HTTP page at 192.168.4.1 where user can:
         * View this device STA MAC
         * Enter peer MAC and submit
      -> On submit: save to NVS and restart
  - Otherwise:
      -> Start WiFi STA + ESP-NOW
      -> Add peer from NVS
      -> Button task: on push -> send "toggle" message
      -> on_data_recv: toggle LED when "toggle" message received

  Build with ESP-IDF v5.x (idf.py set-target esp32; idf.py build; idf.py flash monitor)
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "nvs_flash.h"
#include "nvs.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_err.h"

#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_event.h"

#include "esp_now.h"
#include "esp_mac.h"

#include "driver/gpio.h"
#include "esp_http_server.h"

#define TAG "espnow_setup"

// Pin/config
#define LED_GPIO        2
#define BTN_GPIO        0   // also used as "hold at boot to reset config"
#define NVS_NAMESPACE   "storage"
#define KEY_PEER_MAC    "peer_mac"

// simple message: 1 byte command (1 = toggle)
typedef struct {
    uint8_t cmd;
} __attribute__((packed)) msg_t;

static uint8_t peer_mac[6] = {0};
static bool have_peer_mac = false;

/* -------- NVS helpers -------- */
static bool load_peer_mac(uint8_t out_mac[6])
{
    nvs_handle_t h;
    esp_err_t r = nvs_open(NVS_NAMESPACE, NVS_READONLY, &h);
    if (r != ESP_OK) return false;
    size_t required = 6;
    r = nvs_get_blob(h, KEY_PEER_MAC, out_mac, &required);
    nvs_close(h);
    return (r == ESP_OK && required == 6);
}

static esp_err_t save_peer_mac(const uint8_t mac[6])
{
    nvs_handle_t h;
    esp_err_t r = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h);
    if (r != ESP_OK) return r;
    r = nvs_set_blob(h, KEY_PEER_MAC, mac, 6);
    if (r == ESP_OK) r = nvs_commit(h);
    nvs_close(h);
    return r;
}

static esp_err_t clear_peer_mac(void)
{
    nvs_handle_t h;
    esp_err_t r = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h);
    if (r != ESP_OK) return r;
    r = nvs_erase_key(h, KEY_PEER_MAC);
    if (r == ESP_OK) r = nvs_commit(h);
    nvs_close(h);
    return r;
}

/* ---------- Utilities ---------- */
static void format_mac(const uint8_t mac[6], char *out /* >=18 */)
{
    sprintf(out, "%02X:%02X:%02X:%02X:%02X:%02X",
            mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

/* parse string like AA:BB:CC:DD:EE:FF (case-insensitive) */
static bool parse_mac(const char *s, uint8_t mac[6])
{
    if (!s) return false;
    int vals[6];
    int count = sscanf(s, "%x:%x:%x:%x:%x:%x",
                       &vals[0], &vals[1], &vals[2],
                       &vals[3], &vals[4], &vals[5]);
    if (count != 6) return false;
    for (int i = 0; i < 6; ++i) {
        if (vals[i] < 0 || vals[i] > 0xFF) return false;
        mac[i] = (uint8_t)vals[i];
    }
    return true;
}

/* ---------- HTTP server handlers (AP setup mode) ---------- */

/* GET /  -> return simple HTML with this device STA MAC and a form */
static esp_err_t root_get_handler(httpd_req_t *req)
{
    uint8_t my_mac[6];
    esp_read_mac(my_mac, ESP_MAC_WIFI_STA);
    char macs[32];
    format_mac(my_mac, macs);
//Device-A Setup
//Device-B Setup on http interface
    const char *page_fmt =
        "<!doctype html><html><head><meta charset='utf-8'><title>ESP-NOW Setup</title></head>"
        "<body><h2>Device-B Setup</h2>"
        "<p>This device STA MAC: <b>%s</b></p>"
        "<p>Enter peer MAC (format AA:BB:CC:DD:EE:FF) and submit.</p>"
        "<form method='POST' action='/setmac'>"
        "Peer MAC: <input name='mac' maxlength='17' placeholder='AA:BB:CC:DD:EE:FF' required>"
        "<br><br><input type='submit' value='Save & Reboot'></form>"
        "<p>Hold reset button (GPIO0) at power-on to clear stored config.</p>"
        "</body></html>";

    char page[512];
    snprintf(page, sizeof(page), page_fmt, macs);
    httpd_resp_send(req, page, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

/* POST /setmac -> store mac and reboot */
static esp_err_t setmac_post_handler(httpd_req_t *req)
{
    // read up to 100 bytes of body
    char buf[128];
    int ret = httpd_req_recv(req, buf, sizeof(buf) - 1);
    if (ret <= 0) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }
    buf[ret] = '\0';

    // body is URL-encoded like: mac=AA%3ABB... or mac=AA:BB...
    // find "mac=" and then decode simple %-encoding for ':' if needed
    char *p = strstr(buf, "mac=");
    if (!p) {
        httpd_resp_sendstr(req, "Bad request");
        return ESP_FAIL;
    }
    p += 4; // move past "mac="
    // replace + with space (not needed) and decode %3A to ':'
    // simple decoder: produce a clean copy with %XX decoded
    char clean[32]; int ci = 0;
    for (int i = 0; p[i] != '\0' && ci < (int)sizeof(clean)-1; ++i) {
        if (p[i] == '%') {
            if (isxdigit((unsigned char)p[i+1]) && isxdigit((unsigned char)p[i+2])) {
                char hex[3] = { p[i+1], p[i+2], 0 };
                int val = (int)strtol(hex, NULL, 16);
                clean[ci++] = (char)val;
                i += 2;
            } else {
                // malformed, skip
            }
        } else if (p[i] == '+') {
            clean[ci++] = ' ';
        } else if (p[i] == '&') {
            break; // next field
        } else {
            clean[ci++] = p[i];
        }
    }
    clean[ci] = '\0';

    // Trim whitespace
    char *start = clean;
    while (*start && isspace((unsigned char)*start)) start++;
    char *end = start + strlen(start) - 1;
    while (end > start && isspace((unsigned char)*end)) { *end = '\0'; end--; }

    uint8_t newmac[6];
    if (!parse_mac(start, newmac)) {
        httpd_resp_sendstr(req, "Bad MAC format. Use AA:BB:CC:DD:EE:FF");
        return ESP_OK;
    }

    if (save_peer_mac(newmac) != ESP_OK) {
        httpd_resp_sendstr(req, "Failed to save MAC to NVS");
        return ESP_FAIL;
    }

    httpd_resp_sendstr(req, "Saved! Rebooting...");
    vTaskDelay(pdMS_TO_TICKS(800));
    esp_restart();
    return ESP_OK;
}

static httpd_uri_t uri_get = {
    .uri = "/",
    .method = HTTP_GET,
    .handler = root_get_handler,
    .user_ctx = NULL
};

static httpd_uri_t uri_post = {
    .uri = "/setmac",
    .method = HTTP_POST,
    .handler = setmac_post_handler,
    .user_ctx = NULL
};

static httpd_handle_t start_webserver(void)
{
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server = NULL;
    if (httpd_start(&server, &cfg) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start HTTP server");
        return NULL;
    }
    httpd_register_uri_handler(server, &uri_get);
    httpd_register_uri_handler(server, &uri_post);
    ESP_LOGI(TAG, "HTTP server started");
    return server;
}

/* ---------- WiFi AP mode (setup) ---------- */
static void start_wifi_ap(void)
{
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));

    wifi_config_t ap_cfg = {
        .ap = {
            //.ssid = "Device-A-SETUP",//change accordingly
            .ssid = "Device-B-SETUP",
            .ssid_len = 0,
            .channel = 1,
            .password = "12345678",
            .max_connection = 4,
            .authmode = WIFI_AUTH_WPA_WPA2_PSK
        }
    };
    if (strlen((const char*)ap_cfg.ap.password) == 0) {
        ap_cfg.ap.authmode = WIFI_AUTH_OPEN;
    }
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap_cfg));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "AP started. Connect to SSID: %s (pw: %s) and open http://192.168.4.1",
             ap_cfg.ap.ssid, ap_cfg.ap.password);
}

/* ---------- ESP-NOW Mode (normal run) ---------- */

static void on_data_recv(const esp_now_recv_info_t *info, const uint8_t *data, int len)
{
    if (!info || !data || len < 1) return;
    // simple protocol: first byte = cmd (1 = toggle)
    uint8_t cmd = data[0];
    if (cmd == 1) {
        // toggle LED
        int cur = gpio_get_level(LED_GPIO);
        gpio_set_level(LED_GPIO, !cur);
        ESP_LOGI(TAG, "Received TOGGLE -> LED now %d", !cur);
    }
}

static void on_data_sent(const wifi_tx_info_t *info, esp_now_send_status_t status)
{
    const uint8_t *dst = info ? info->des_addr : NULL;
    if (dst) {
        ESP_LOGI(TAG, "Sent to %02X:%02X:%02X:%02X:%02X:%02X status=%s",
                 dst[0], dst[1], dst[2], dst[3], dst[4], dst[5],
                 status == ESP_NOW_SEND_SUCCESS ? "OK" : "FAIL");
    } else {
        ESP_LOGI(TAG, "Sent status=%s (no info)", status == ESP_NOW_SEND_SUCCESS ? "OK" : "FAIL");
    }
}

static void start_espnow_mode(const uint8_t peer[6])
{
    // init default wifi STA netif
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    // init esp-now
    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_recv_cb(on_data_recv));
    ESP_ERROR_CHECK(esp_now_register_send_cb(on_data_sent));

    esp_now_peer_info_t p = {0};
    memcpy(p.peer_addr, peer, 6);
    p.channel = 0;
    p.ifidx = WIFI_IF_STA;
    p.encrypt = false;

    esp_err_t r = esp_now_add_peer(&p);
    if (r == ESP_OK) {
        ESP_LOGI(TAG, "Peer added");
    } else if (r == ESP_ERR_ESPNOW_EXIST) {
        ESP_LOGI(TAG, "Peer already exists");
    } else {
        ESP_LOGW(TAG, "esp_now_add_peer failed: %s", esp_err_to_name(r));
    }
}

/* ---------- Button task: send toggle on press ---------- */
static void button_task(void *arg)
{
    int last = 1;
    while (1) {
        int level = gpio_get_level(BTN_GPIO);
        if (level == 0 && last == 1) { // falling edge
            // send toggle message
            if (have_peer_mac) {
                msg_t m = { .cmd = 1 };
                esp_err_t e = esp_now_send(peer_mac, (uint8_t*)&m, sizeof(m));
                if (e != ESP_OK) {
                    ESP_LOGW(TAG, "esp_now_send failed: %s", esp_err_to_name(e));
                } else {
                    ESP_LOGI(TAG, "Toggle sent");
                }
            } else {
                ESP_LOGW(TAG, "No peer MAC configured");
            }
            // basic debounce
            vTaskDelay(pdMS_TO_TICKS(200));
        }
        last = level;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

/* ---------- Main ---------- */
void app_main(void)
{
    ESP_LOGI(TAG, "Starting");

    // init NVS
    esp_err_t r = nvs_flash_init();
    if (r == ESP_ERR_NVS_NO_FREE_PAGES || r == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());
    } else {
        ESP_ERROR_CHECK(r);
    }

    // basic init
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // init GPIOs
    gpio_config_t io_led = {
        .pin_bit_mask = (1ULL<<LED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&io_led);
    gpio_set_level(LED_GPIO, 0);

    gpio_config_t io_btn = {
        .pin_bit_mask = (1ULL<<BTN_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = 1
    };
    gpio_config(&io_btn);

    // Check if reset button is held at boot -> clear NVS config
    int reset_held = (gpio_get_level(BTN_GPIO) == 0);
    if (reset_held) {
        ESP_LOGI(TAG, "Reset button held at boot: clearing stored peer MAC");
        clear_peer_mac();
        vTaskDelay(pdMS_TO_TICKS(300));
    }

    // try load peer mac
    if (load_peer_mac(peer_mac)) {
        have_peer_mac = true;
        ESP_LOGI(TAG, "Loaded peer MAC from NVS");
    } else {
        have_peer_mac = false;
        ESP_LOGI(TAG, "No peer MAC stored in NVS");
    }

    // If no peer MAC -> start AP + web UI
    if (!have_peer_mac) {
        start_wifi_ap();
        httpd_handle_t server = start_webserver();
        // server runs; block here forever (or until reboot after set)
        while (1) {
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }

    // else we have peer mac -> start espnow mode
    start_espnow_mode(peer_mac);

    // start button task
    xTaskCreate(button_task, "button_task", 4096, NULL, 5, NULL);

    // keep running
    while (1) vTaskDelay(pdMS_TO_TICKS(10000));
}

