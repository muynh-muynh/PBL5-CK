#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Cặp đèn thờ giao tiếp ESP-NOW: broadcast trạng thái (lắng nghe cả 2 chiều)
 * và lệnh "nghi lễ" điều khiển đèn còn lại. */

typedef enum {
    APP_SYNC_MODE_INDEPENDENT = 0, /* Đèn hoạt động độc lập */
    APP_SYNC_MODE_MIRROR,          /* Đèn A đổi gì, đèn B đổi nấy (đồng bộ trạng thái) */
    APP_SYNC_MODE_RITUAL,          /* Chế độ nghi lễ: trạng thái riêng, nhận lệnh đôi */
} app_sync_mode_t;

typedef enum {
    APP_SYNC_PEER_NONE = 0,
    APP_SYNC_PEER_PAIRING,  /* Đang đợi đèn kia phản hồi */
    APP_SYNC_PEER_PAIRED,   /* Đã ghép đôi 2 chiều */
} app_sync_peer_state_t;

typedef struct {
    bool on;
    uint8_t effect;
    uint8_t speed;
    uint16_t hue;
    uint8_t saturation;
    uint8_t brightness;
    uint16_t auto_off_min;
    uint16_t auto_on_min;
    uint32_t seq;      /* Tăng dần, dùng để bỏ gói trùng */
} app_sync_state_msg_t;

typedef enum {
    APP_SYNC_CMD_PAIR = 0,
    APP_SYNC_CMD_PAIR_ACK,
    APP_SYNC_CMD_STATE,
    APP_SYNC_CMD_MIRROR_LIGHT_ON,    /* Lệnh đôi: thắp cùng lúc */
    APP_SYNC_CMD_MIRROR_LIGHT_OFF,   /* Lệnh đôi: tắt cùng lúc */
    APP_SYNC_CMD_UNPAIR,
} app_sync_cmd_t;

typedef struct {
    uint8_t cmd;
    uint8_t seq;
    uint8_t effect;      /* Cho lệnh đổi hiệu ứng / brightness theo */
    uint8_t brightness;
    uint16_t hue;
    uint8_t saturation;
} app_sync_cmd_msg_t;

typedef struct {
    void (*on_mirror_state)(const app_sync_state_msg_t *state); /* Nhận trạng thái mirror từ đèn kia */
    void (*on_ritual_light)(bool on);                           /* Nhận lệnh đôi bật/tắt */
    void (*on_ritual_effect)(uint8_t effect, uint8_t speed);    /* Nhận lệnh đôi đổi hiệu ứng */
    void (*on_pair_status)(app_sync_peer_state_t peer_state);   /* Thay đổi trạng thái ghép đôi */
} app_sync_callbacks_t;

esp_err_t app_sync_init(const app_sync_callbacks_t *callbacks);
esp_err_t app_sync_deinit(void);
esp_err_t app_sync_set_mode(app_sync_mode_t mode);
app_sync_mode_t app_sync_get_mode(void);
app_sync_peer_state_t app_sync_get_peer_state(void);
bool app_sync_is_paired(void);
esp_err_t app_sync_broadcast_state(const app_sync_state_msg_t *state);
esp_err_t app_sync_send_ritual_light(bool on);
esp_err_t app_sync_send_ritual_effect(uint8_t effect, uint8_t speed);
esp_err_t app_sync_start_pairing(void);
esp_err_t app_sync_unpair(void);

#ifdef __cplusplus
}
#endif
