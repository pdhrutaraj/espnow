// main.c
// ESP-IDF v5.5.1 — ILI9341 (320x240) + XPT2046 + LVGL + ESP-NOW
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "nvs_flash.h"
#include "nvs.h"

#include "esp_log.h"
#include "esp_err.h"

#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_event.h"

#include "esp_now.h"
#include "esp_mac.h"

#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_timer.h"

#include "lvgl.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_ili9341.h"
#include "esp_lcd_touch.h"
#include "esp_lcd_touch_xpt2046.h"

#define TAG "ESPTOUCH"

#define LED_GPIO        12
#define RESET_BTN_GPIO  0
#define NVS_NAMESPACE   "storage"
#define KEY_PEER_MAC    "peer_mac"

/* SPI pins - adjust to your wiring */
#define PIN_NUM_MOSI 23
#define PIN_NUM_MISO 19
#define PIN_NUM_CLK  18

/* ILI9341 pins */
#define PIN_LCD_CS   5
#define PIN_LCD_DC   2
#define PIN_LCD_RST  4
#define PIN_LCD_BL   21

/* XPT2046 pins */
#define PIN_TOUCH_CS 15
#define PIN_TOUCH_IRQ 27

/* Display size for ILI9341 320x240 (landscape) */
#define DISP_HOR_RES 320
#define DISP_VER_RES 240

/* global handles */
static esp_lcd_panel_handle_t g_panel = NULL;
static esp_lcd_touch_handle_t g_touch = NULL;

/* ---------- NVS helpers ---------- */
static bool load_peer_mac(uint8_t out_mac[6])
{
    nvs_handle_t h;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &h) != ESP_OK) return false;
    size_t len = 6;
    esp_err_t r = nvs_get_blob(h, KEY_PEER_MAC, out_mac, &len);
    nvs_close(h);
    return (r == ESP_OK && len == 6);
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

/* ---------- LVGL flush (uses esp_lcd_panel_draw_bitmap) ---------- */
static void lv_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p)
{
    if (!g_panel) {
        lv_disp_flush_ready(drv);
        return;
    }
    // area coordinates are inclusive
    int x1 = area->x1;
    int y1 = area->y1;
    int x2 = area->x2;
    int y2 = area->y2;
    // draw bitmap
    esp_err_t ret = esp_lcd_panel_draw_bitmap(g_panel, x1, y1, x2 + 1, y2 + 1, color_p);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "esp_lcd_panel_draw_bitmap failed: %s", esp_err_to_name(ret));
    }
    lv_disp_flush_ready(drv);
}

/* ---------- LVGL touch read callback (polls esp_lcd_touch) ---------- */
static void lv_touch_read(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    data->state = LV_INDEV_STATE_REL;
    data->point.x = 0;
    data->point.y = 0;

    if (!g_touch) return;

    esp_lcd_touch_state_t s;
    if (esp_lcd_touch_read(g_touch, &s, 0) == ESP_OK && s.num > 0) {
        // s.points[0] contains x/y in 0..x_max-1
        data->state = LV_INDEV_STATE_PR;
        data->point.x = s.points[0].x;
        data->point.y = s.points[0].y;
    }
}

/* ---------- LVGL + Panel + Touch init ---------- */
static void lvgl_display_touch_init(void)
{
    // initialize LVGL core
    lv_init();

    // initialize SPI bus for panel and touch (shared)
    spi_bus_config_t buscfg = {
        .miso_io_num = PIN_NUM_MISO,
        .mosi_io_num = PIN_NUM_MOSI,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = DISP_HOR_RES * DISP_VER_RES * 2 + 8,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));

    // create panel IO
    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = PIN_LCD_DC,
        .cs_gpio_num = PIN_LCD_CS,
        .pclk_hz = 40 * 1000 * 1000,
        .spi_mode = 0,
        .trans_queue_depth = 10,
    };
    esp_lcd_panel_io_handle_t io_handle = NULL;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io_config, &io_handle));

    // create ili9341 panel handle
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = PIN_LCD_RST,
        .color_space = ESP_LCD_COLOR_SPACE_RGB,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_ili9341(io_handle, &panel_config, &g_panel));

    // init panel
    ESP_ERROR_CHECK(esp_lcd_panel_reset(g_panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(g_panel));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(g_panel, true));

    // backlight pin
    gpio_config_t bl_cfg = {
        .pin_bit_mask = (1ULL << PIN_LCD_BL),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&bl_cfg);
    gpio_set_level(PIN_LCD_BL, 1);

    // register LVGL display driver
    static lv_disp_draw_buf_t draw_buf;
    static lv_color_t *buf1 = NULL;
    buf1 = heap_caps_malloc(DISP_HOR_RES * 40 * sizeof(lv_color_t), MALLOC_CAP_DMA);
    lv_disp_draw_buf_init(&draw_buf, buf1, NULL, DISP_HOR_RES * 40);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = DISP_HOR_RES;
    disp_drv.ver_res = DISP_VER_RES;
    disp_drv.flush_cb = lv_flush_cb;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);

    // ---- Touch: create touch controller (XPT2046) ----
    // Create a panel IO for touch (uses same SPI bus but different CS)
    esp_lcd_panel_io_spi_config_t tp_io_cfg = {
        .dc_gpio_num = -1,
        .cs_gpio_num = PIN_TOUCH_CS,
        .pclk_hz = 2 * 1000 * 1000,
        .spi_mode = 0,
        .trans_queue_depth = 4,
    };
    esp_lcd_panel_io_handle_t tp_io = NULL;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &tp_io_cfg, &tp_io));

    esp_lcd_touch_config_t touch_cfg = {
        .x_max = DISP_HOR_RES,
        .y_max = DISP_VER_RES,
        .int_gpio_num = PIN_TOUCH_IRQ,
        .rst_gpio_num = -1,
    };
    ESP_ERROR_CHECK(esp_lcd_touch_new_controller_xpt2046(tp_io, &touch_cfg, &g_touch));

    // register LVGL input device
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = lv_touch_read;
    lv_indev_drv_register(&indev_drv);

    // create LVGL tick timer (1 ms)
    const esp_timer_create_args_t lv_tick_args = {
        .callback = [](void*){
            lv_tick_inc(1);
        },
        .name = "lv_tick"
    };
    esp_timer_handle_t lv_tick_timer;
    ESP_ERROR_CHECK(esp_timer_create(&lv_tick_args, &lv_tick_timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(lv_tick_timer, 1000)); // 1 ms
}

/* ---------- UI helpers (same as you had) ---------- */
static lv_obj_t *ta_mac;
static lv_obj_t *lbl_status;
static uint8_t this_peer_mac[6];

static void format_mac_str(const uint8_t mac[6], char *out, int outlen)
{
    snprintf(out, outlen, "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

static bool parse_mac_str(const char *s, uint8_t mac[6])
{
    int v[6];
    if (sscanf(s, "%x:%x:%x:%x:%x:%x", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]) != 6) return false;
    for (int i = 0; i < 6; ++i) mac[i] = (uint8_t)v[i];
    return true;
}

static void save_button_cb(lv_event_t *e)
{
    const char *txt = lv_textarea_get_text(ta_mac);
    uint8_t mac[6];
    if (!parse_mac_str(txt, mac)) {
        lv_label_set_text(lbl_status, "Bad MAC format");
        return;
    }
    if (save_peer_mac(mac) != ESP_OK) {
        lv_label_set_text(lbl_status, "Save failed");
        return;
    }
    lv_label_set_text(lbl_status, "Saved. Rebooting...");
    vTaskDelay(pdMS_TO_TICKS(700));
    esp_restart();
}

static void ui_show_setup(void)
{
    lv_scr_act()->user_data = NULL;
    lv_obj_clean(lv_scr_act());

    lv_obj_t *lbl = lv_label_create(lv_scr_act());
    lv_label_set_text(lbl, "Enter Peer MAC (AA:BB:...):");
    lv_obj_align(lbl, LV_ALIGN_TOP_MID, 0, 8);

    ta_mac = lv_textarea_create(lv_scr_act());
    lv_obj_set_width(ta_mac, 220);
    lv_textarea_set_placeholder_text(ta_mac, "AA:BB:CC:DD:EE:FF");
    lv_obj_align(ta_mac, LV_ALIGN_CENTER, 0, -10);

    lv_obj_t *btn = lv_btn_create(lv_scr_act());
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 40);
    lv_obj_t *b_label = lv_label_create(btn);
    lv_label_set_text(b_label, "SAVE");
    lv_obj_add_event_cb(btn, save_button_cb, LV_EVENT_CLICKED, NULL);

    lbl_status = lv_label_create(lv_scr_act());
    lv_label_set_text(lbl_status, "");
    lv_obj_align(lbl_status, LV_ALIGN_CENTER, 0, 80);

    uint8_t my_mac[6];
    esp_read_mac(my_mac, ESP_MAC_WIFI_STA);
    char mymacs[32];
    format_mac_str(my_mac, mymacs, sizeof(mymacs));
    lv_obj_t *hint = lv_label_create(lv_scr_act());
    lv_label_set_text_fmt(hint, "This device STA MAC: %s", mymacs);
    lv_obj_align(hint, LV_ALIGN_TOP_MID, 0, 36);
}

static void toggle_cb(lv_event_t *e)
{
    uint8_t cmd = 1;
    esp_err_t err = esp_now_send(this_peer_mac, &cmd, 1);
    if (err != ESP_OK) ESP_LOGW(TAG, "esp_now_send failed: %s", esp_err_to_name(err));
    else ESP_LOGI(TAG, "Toggle sent");
}

static void ui_show_main(void)
{
    lv_obj_clean(lv_scr_act());
    lv_obj_t *btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(btn, 180, 60);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, -10);
    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, "TOGGLE REMOTE LED");
    lv_obj_add_event_cb(btn, toggle_cb, LV_EVENT_CLICKED, NULL);

    char peer_s[32];
    format_mac_str(this_peer_mac, peer_s, sizeof(peer_s));
    lv_obj_t *p = lv_label_create(lv_scr_act());
    lv_label_set_text_fmt(p, "Peer: %s", peer_s);
    lv_obj_align(p, LV_ALIGN_BOTTOM_MID, 0, -8);
}

/* ESP-NOW callbacks */
static void on_data_recv(const esp_now_recv_info_t *info, const uint8_t *data, int len)
{
    if (!info || !data || len < 1) return;
    if (data[0] == 1) {
        int cur = gpio_get_level(LED_GPIO);
        gpio_set_level(LED_GPIO, !cur);
        ESP_LOGI(TAG, "Received toggle -> LED %d", !cur);
    }
}

static void on_data_sent(const wifi_tx_info_t *info, esp_now_send_status_t status)
{
    const uint8_t *dst = info ? info->des_addr : NULL;
    if (dst) {
        ESP_LOGI(TAG, "Sent to %02X:%02X:%02X:%02X:%02X:%02X status=%s",
                 dst[0],dst[1],dst[2],dst[3],dst[4],dst[5],
                 status==ESP_NOW_SEND_SUCCESS?"OK":"FAIL");
    }
}

/* Start ESP-NOW with peer */
static void start_espnow_with_peer(const uint8_t peer[6])
{
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_recv_cb(on_data_recv));
    ESP_ERROR_CHECK(esp_now_register_send_cb(on_data_sent));

    esp_now_peer_info_t p = {0};
    memcpy(p.peer_addr, peer, 6);
    p.ifidx = WIFI_IF_STA;
    p.channel = 0;
    p.encrypt = false;
    esp_err_t r = esp_now_add_peer(&p);
    if (r == ESP_OK) ESP_LOGI(TAG, "Peer added");
    else if (r == ESP_ERR_ESPNOW_EXIST) ESP_LOGI(TAG, "Peer exists");
    else ESP_LOGW(TAG, "esp_now_add_peer: %s", esp_err_to_name(r));
}

/* app_main */
void app_main(void)
{
    ESP_LOGI(TAG, "Starting touchscreen ILI9341 + XPT2046 example");

    // NVS
    esp_err_t r = nvs_flash_init();
    if (r == ESP_ERR_NVS_NO_FREE_PAGES || r == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());
    } else {
        ESP_ERROR_CHECK(r);
    }

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // init LED and reset button
    gpio_config_t io_conf = {0};
    io_conf.pin_bit_mask = (1ULL << LED_GPIO);
    io_conf.mode = GPIO_MODE_OUTPUT;
    gpio_config(&io_conf);
    gpio_set_level(LED_GPIO, 0);

    gpio_config_t in_conf = {0};
    in_conf.pin_bit_mask = (1ULL << RESET_BTN_GPIO);
    in_conf.mode = GPIO_MODE_INPUT;
    in_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    gpio_config(&in_conf);

    bool reset_held = (gpio_get_level(RESET_BTN_GPIO) == 0);
    if (reset_held) {
        ESP_LOGI(TAG, "Reset held at boot: clearing saved peer MAC");
        clear_peer_mac();
        vTaskDelay(pdMS_TO_TICKS(200));
    }

    bool have_peer = load_peer_mac(this_peer_mac);

    // init display + touch + LVGL
    lvgl_display_touch_init();

    if (!have_peer) {
        ui_show_setup();
        // LVGL task loop: blocking here until user saves and restarts
        while (1) {
            lv_timer_handler();
            vTaskDelay(pdMS_TO_TICKS(5));
        }
    }

    // normal mode: ESP-NOW
    start_espnow_with_peer(this_peer_mac);
    ui_show_main();

    while (1) {
        lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

