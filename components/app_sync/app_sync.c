#include <string.h>
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_mac.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "esp_now.h"
#include "app_storage.h"
#include "app_sync.h"

static const char *TAG = "app_sync";

/* Cặp đèn thờ dùng chung một kênh và một nhóm broadcast; MAC gốc của mỗi đèn
 * được lưu trong NVS sau lần ghép đôi đầu để bảo đảm chỉ hai đèn với nhau
 * (một ESP-NOW peer duy nhất theo MAC broadcast). */
#define APP_SYNC_NVS_KEY "sync_cfg"
#define APP_SYNC_NVS_VERSION 1U
#define APP_SYNC_PEER_TIMEOUT_MS 15000U   /* Không nghe thấy đèn kia trong 15s => coi như mất kết nối */
#define APP_SYNC_PAIR_TIMEOUT_MS 10000U   /* Chờ ACK ghép đôi tối đa 10s */
#define APP_SYNC_SEQ_WINDOW 32U           /* Bỏ gói trùng lặp với dãy seq 32 gói gần nhất */

typedef struct {
    uint16_t version;
    uint16_t size;
    uint8_t mode;
} app_sync_store_t;

typedef struct {
    app_sync_callbacks_t cb;
    app_sync_mode_t mode;
    app_sync_peer_state_t peer_state;
    uint32_t seq;
    int64_t last_seen_us;
    int64_t pair_start_us;
    uint32_t last_rx_seq;
    bool has_rx_seq;
    esp_now_peer_info_t peer;
} app_sync_ctx_t;

static app_sync_ctx_t s_ctx;
static bool s_init_done;

static void rx_cb(const esp_now_recv_info_t *info, const uint8_t *data, int len);
static void send_cb(const uint8_t *mac_addr, esp_now_send_status_t status);

static esp_err_t add_broadcast_peer(void)
{
    memset(&s_ctx.peer, 0, sizeof(s_ctx.peer));
    s_ctx.peer.channel = 0; /* Dùng kênh Wi-Fi hiện tại */
    s_ctx.peer.ifidx = WIFI_IF_STA;
    s_ctx.peer.encrypt = false;
    memcpy(s_ctx.peer.peer_addr, (uint8_t[ESP_NOW_ETH_ALEN]){0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}, ESP_NOW_ETH_ALEN);
    if (!esp_now_is_peer_exist(s_ctx.peer.peer_addr)) {
        return esp_now_add_peer(&s_ctx.peer);
    }
    return ESP_OK;
}

static bool check_seq(uint32_t seq)
{
    if (!s_ctx.has_rx_seq) {
        s_ctx.last_rx_seq = seq;
        s_ctx.has_rx_seq = true;
        return true;
    }
    /* Gói lặp lại (seq <= last_rx_seq và cách không quá window) bỏ qua */
    if (seq == s_ctx.last_rx_seq) return false;
    s_ctx.last_rx_seq = seq;
    return true;
}

static void handle_state_msg(const app_sync_state_msg_t *msg)
{
    if (!check_seq(msg->seq)) return;
    s_ctx.last_seen_us = esp_timer_get_time();
    if (s_ctx.peer_state == APP_SYNC_PEER_PAIRING || s_ctx.peer_state == APP_SYNC_PEER_NONE) {
        s_ctx.peer_state = APP_SYNC_PEER_PAIRED;
        if (s_ctx.cb.on_pair_status) s_ctx.cb.on_pair_status(s_ctx.peer_state);
    }
    if (s_ctx.mode == APP_SYNC_MODE_MIRROR && s_ctx.cb.on_mirror_state) {
        s_ctx.cb.on_mirror_state(msg);
    }
}

static void handle_cmd_msg(const uint8_t *mac, const app_sync_cmd_msg_t *msg)
{
    (void)mac;
    switch (msg->cmd) {
    case APP_SYNC_CMD_PAIR:
        /* Đèn kia muốn ghép đôi: ACK lại để 2 chiều xác nhận */
        app_sync_cmd_msg_t ack = {.cmd = APP_SYNC_CMD_PAIR_ACK, .seq = (uint8_t)(s_ctx.seq++ & 0xFFU)};
        esp_now_send(s_ctx.peer.peer_addr, (const uint8_t *)&ack, sizeof(ack));
        s_ctx.last_seen_us = esp_timer_get_time();
        if (s_ctx.peer_state != APP_SYNC_PEER_PAIRED) {
            s_ctx.peer_state = APP_SYNC_PEER_PAIRED;
            if (s_ctx.cb.on_pair_status) s_ctx.cb.on_pair_status(s_ctx.peer_state);
        }
        break;
    case APP_SYNC_CMD_PAIR_ACK:
        if (s_ctx.peer_state == APP_SYNC_PEER_PAIRING) {
            s_ctx.peer_state = APP_SYNC_PEER_PAIRED;
            s_ctx.last_seen_us = esp_timer_get_time();
            if (s_ctx.cb.on_pair_status) s_ctx.cb.on_pair_status(s_ctx.peer_state);
        }
        break;
    case APP_SYNC_CMD_STATE:
        /* Gói state bọc trong cmd_msg: khong dùng, giữ lại cho tương lai */
        break;
    case APP_SYNC_CMD_MIRROR_LIGHT_ON:
    case APP_SYNC_CMD_MIRROR_LIGHT_OFF:
        if (s_ctx.mode == APP_SYNC_MODE_RITUAL && s_ctx.cb.on_ritual_light) {
            s_ctx.cb.on_ritual_light(msg->cmd == APP_SYNC_CMD_MIRROR_LIGHT_ON);
        }
        break;
    case APP_SYNC_CMD_UNPAIR:
        s_ctx.peer_state = APP_SYNC_PEER_NONE;
        s_ctx.has_rx_seq = false;
        if (s_ctx.cb.on_pair_status) s_ctx.cb.on_pair_status(s_ctx.peer_state);
        break;
    default:
        break;
    }
}

static void rx_cb(const esp_now_recv_info_t *info, const uint8_t *data, int len)
{
    if (!data || len < 1) return;
    if (len == (int)sizeof(app_sync_state_msg_t)) {
        app_sync_state_msg_t msg;
        memcpy(&msg, data, sizeof(msg));
        handle_state_msg(&msg);
    } else if (len == (int)sizeof(app_sync_cmd_msg_t)) {
        app_sync_cmd_msg_t msg;
        memcpy(&msg, data, sizeof(msg));
        handle_cmd_msg(info->src_addr, &msg);
    }
}

static void send_cb(const uint8_t *mac_addr, esp_now_send_status_t status)
{
    (void)mac_addr;
    (void)status; /* Broadcast không ACK nên chỉ log khi cần */
}

static void poll_pair_timeout(void)
{
    int64_t now = esp_timer_get_time();
    if (s_ctx.peer_state == APP_SYNC_PEER_PAIRING &&
        now - s_ctx.pair_start_us > (int64_t)APP_SYNC_PAIR_TIMEOUT_MS * 1000LL) {
        s_ctx.peer_state = APP_SYNC_PEER_NONE;
        if (s_ctx.cb.on_pair_status) s_ctx.cb.on_pair_status(s_ctx.peer_state);
    }
}

static void poll_peer_liveness(void)
{
    if (s_ctx.peer_state != APP_SYNC_PEER_PAIRED) return;
    if (esp_timer_get_time() - s_ctx.last_seen_us > (int64_t)APP_SYNC_PEER_TIMEOUT_MS * 1000LL) {
        s_ctx.peer_state = APP_SYNC_PEER_NONE;
        if (s_ctx.cb.on_pair_status) s_ctx.cb.on_pair_status(s_ctx.peer_state);
    }
}

esp_err_t app_sync_init(const app_sync_callbacks_t *callbacks)
{
    if (!callbacks) return ESP_ERR_INVALID_ARG;
    if (s_init_done) return ESP_OK;
    memset(&s_ctx, 0, sizeof(s_ctx));
    s_ctx.cb = *callbacks;
    s_ctx.mode = APP_SYNC_MODE_INDEPENDENT;
    s_ctx.peer_state = APP_SYNC_PEER_NONE;

    app_sync_store_t stored = {0};
    if (app_storage_get(APP_SYNC_NVS_KEY, &stored, sizeof(stored)) == ESP_OK &&
        stored.version == APP_SYNC_NVS_VERSION && stored.size == sizeof(stored) &&
        stored.mode <= APP_SYNC_MODE_RITUAL) {
        s_ctx.mode = (app_sync_mode_t)stored.mode;
    }

    esp_err_t err = esp_now_init();
    if (err == ESP_ERR_ESPNOW_INTERNAL) err = ESP_OK;
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_now_init failed: %s", esp_err_to_name(err));
        return err;
    }
    err = esp_now_register_recv_cb(rx_cb);
    if (err != ESP_OK) return err;
    err = esp_now_register_send_cb(send_cb);
    if (err != ESP_OK) return err;
    err = add_broadcast_peer();
    if (err != ESP_OK) return err;

    s_init_done = true;
    ESP_LOGI(TAG, "ESP-NOW sync init, mode=%d", (int)s_ctx.mode);
    return ESP_OK;
}

esp_err_t app_sync_deinit(void)
{
    if (!s_init_done) return ESP_OK;
    esp_now_unregister_recv_cb();
    esp_now_unregister_send_cb();
    esp_now_del_peer(s_ctx.peer.peer_addr);
    esp_now_deinit();
    s_init_done = false;
    return ESP_OK;
}

esp_err_t app_sync_set_mode(app_sync_mode_t mode)
{
    if (mode > APP_SYNC_MODE_RITUAL) return ESP_ERR_INVALID_ARG;
    s_ctx.mode = mode;
    app_sync_store_t stored = {.version = APP_SYNC_NVS_VERSION, .size = sizeof(stored), .mode = (uint8_t)mode};
    esp_err_t err = app_storage_set(APP_SYNC_NVS_KEY, &stored, sizeof(stored));
    ESP_LOGI(TAG, "sync mode -> %d", (int)mode);
    return err;
}

app_sync_mode_t app_sync_get_mode(void) { return s_ctx.mode; }
app_sync_peer_state_t app_sync_get_peer_state(void) { return s_ctx.peer_state; }
bool app_sync_is_paired(void) { return s_ctx.peer_state == APP_SYNC_PEER_PAIRED; }

esp_err_t app_sync_broadcast_state(const app_sync_state_msg_t *state)
{
    if (!s_init_done || !state) return ESP_ERR_INVALID_STATE;
    app_sync_state_msg_t msg = *state;
    msg.seq = s_ctx.seq++;
    esp_err_t err = esp_now_send(s_ctx.peer.peer_addr, (const uint8_t *)&msg, sizeof(msg));
    poll_pair_timeout();
    poll_peer_liveness();
    return err;
}

esp_err_t app_sync_send_ritual_light(bool on)
{
    if (!s_init_done) return ESP_ERR_INVALID_STATE;
    app_sync_cmd_msg_t msg = {
        .cmd = (uint8_t)(on ? APP_SYNC_CMD_MIRROR_LIGHT_ON : APP_SYNC_CMD_MIRROR_LIGHT_OFF),
        .seq = (uint8_t)(s_ctx.seq++ & 0xFFU),
    };
    return esp_now_send(s_ctx.peer.peer_addr, (const uint8_t *)&msg, sizeof(msg));
}

esp_err_t app_sync_send_ritual_effect(uint8_t effect, uint8_t speed)
{
    if (!s_init_done) return ESP_ERR_INVALID_STATE;
    app_sync_cmd_msg_t msg = {
        .cmd = APP_SYNC_CMD_STATE,
        .seq = (uint8_t)(s_ctx.seq++ & 0xFFU),
        .effect = effect,
        .brightness = speed,
    };
    return esp_now_send(s_ctx.peer.peer_addr, (const uint8_t *)&msg, sizeof(msg));
}

esp_err_t app_sync_start_pairing(void)
{
    if (!s_init_done) return ESP_ERR_INVALID_STATE;
    s_ctx.peer_state = APP_SYNC_PEER_PAIRING;
    s_ctx.pair_start_us = esp_timer_get_time();
    app_sync_cmd_msg_t msg = {.cmd = APP_SYNC_CMD_PAIR, .seq = (uint8_t)(s_ctx.seq++ & 0xFFU)};
    return esp_now_send(s_ctx.peer.peer_addr, (const uint8_t *)&msg, sizeof(msg));
}

esp_err_t app_sync_unpair(void)
{
    if (!s_init_done) return ESP_ERR_INVALID_STATE;
    app_sync_cmd_msg_t msg = {.cmd = APP_SYNC_CMD_UNPAIR, .seq = (uint8_t)(s_ctx.seq++ & 0xFFU)};
    esp_err_t err = esp_now_send(s_ctx.peer.peer_addr, (const uint8_t *)&msg, sizeof(msg));
    s_ctx.peer_state = APP_SYNC_PEER_NONE;
    s_ctx.has_rx_seq = false;
    if (s_ctx.cb.on_pair_status) s_ctx.cb.on_pair_status(s_ctx.peer_state);
    return err;
}
