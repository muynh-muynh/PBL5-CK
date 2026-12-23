# AGENTS.md — `components/app_sync/` (ESP-NOW Two-Lamp Sync)

## 1. Bối cảnh & Vai trò
`app_sync` kết nối đồng bộ **hai đèn thờ độc lập** (2 × ESP32-C3) qua **ESP-NOW** (Wi-Fi radio, không cần AP/router). Module cung cấp:
- **Pairing broadcast**: đèn nào gửi gói `PAIR` trước thì cả hai tự nhận nhau qua MAC broadcast (`FF:FF:FF:FF:FF:FF`, không mã hoá) và đánh dấu "Đã ghép đôi".
- **Mirror mode**: khi bật, đèn chủ gửi trạng thái (HSV, effect, speed, on/off, auto-off/on) → đèn kia áp dụng nguyên vẹn (giữ nhịp chung cho cả bàn thờ).
- **Ritual mode**: mỗi đèn giữ trạng thái riêng nhưng nhận **lệnh đôi**: bấm nút trên đèn A sẽ thắp/tắt *cùng lúc* trên đèn B — dùng khi nghi lễ cần 2 đài sáng cùng nhịp.
- **Independent mode**: tắt mọi phản hồi đồng bộ, đèn hoạt động như cũ.

## 2. Thành phần tệp
- `include/app_sync.h`: API mode/peer-state, struct `app_sync_state_msg_t` (12 B) và `app_sync_cmd_msg_t` (8 B), callback một chiều lên `main`.
- `app_sync.c`: init `esp_now` trên kênh Wi-Fi hiện tại, RX dispatch theo độ dài gói, seq dedup 32 gói, timeout pairing 10 s và liveness 15 s, lưu mode vào NVS qua `app_storage`.

## 3. Luồng hoạt động
`app_main` gọi `app_sync_init(callbacks)` sau `app_cloud_init` (khi Wi-Fi STA đã sẵn sàng về mặt driver, nhưng không cần kết nối Internet — ESP-NOW chạy cả khi offline). Khi người dùng chọn Mirror hoặc Ritual, `main` gọi `app_sync_set_mode()`; từ đó mỗi lần đèn đổi trạng thái, `main` gói snapshot và gọi `app_sync_broadcast_state()`. Rx callback xử lý: gói `state` → mirror; gói cmd `PAIR/PAIR_ACK` → đánh dấu paired; cmd `MIRROR_LIGHT_ON/OFF` → callback vào `app_driver_set_state()` ở chế độ Ritual.

## 4. Quy tắc cho Agent & Người phát triển
- Callback là một chiều từ `app_sync` → `main`; không gọi ngược vào driver/cloud từ trong module.
- Broadcast peer dùng kênh Wi-Fi STA đang có (`channel=0`), không encrypt — chỉ dùng trong LAN gia đình/chùa.
- Không tăng kích thước struct gói; giữ `state_msg` ≤ 16 B để ESP-NOW không phân mảnh.
- Timeout liveness (15 s) phải lớn hơn chu kỳ broadcast bình thường (`main` gửi ≥ mỗi 5 s khi mirror).
