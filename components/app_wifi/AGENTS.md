# AGENTS.md — `components/app_wifi/` (Wi-Fi & BLE Provisioning)

## 1. Bối cảnh & Vai trò
`app_wifi` phụ trách khởi tạo stack mạng Wi-Fi, kết nối Access Point và cấp phát cấu hình mạng lần đầu (**Provisioning**) qua **Bluetooth Low Energy (NimBLE)** hoặc SoftAP kèm hiển thị mã **QR Code** ra terminal để người dùng quét bằng app ESP RainMaker.

## 2. Thành phần tệp
- `app_wifi.h`: Định nghĩa `app_wifi_pop_type_t` (`POP_TYPE_MAC`, `POP_TYPE_RANDOM`), hàm `app_wifi_init()` và `app_wifi_start()`.
- `app_wifi.c`: Quản lý vòng đời `network_provisioning` (thông qua shim `wifi_provisioning`), xử lý sự kiện `WIFI_EVENT` / `IP_EVENT_STA_GOT_IP`, và sinh mã QR payload theo chuẩn RainMaker.
- `Kconfig.projbuild`: Tùy chọn cấu hình cơ chế provisioning (BLE/SoftAP) và thời gian chờ.

## 3. Luồng hoạt động
1. `app_wifi_init()` khởi tạo `esp_netif`, `esp_event_loop` và Wi-Fi STA netif mặc định.
2. `app_wifi_start(POP_TYPE_RANDOM)` kiểm tra thiết bị đã có Wi-Fi credentials trong NVS hay chưa:
   - **Nếu chưa có**: Bật BLE NimBLE advertising, sinh mã PoP (Proof of Possession) và in QR Code ra log để app điện thoại quét.
   - **Nếu đã có**: Tự động kết nối lại Wi-Fi STA và chờ nhận IP (`IP_EVENT_STA_GOT_IP`) để `app_cloud` kết nối MQTT.

## 4. Quy tắc cho Agent & Người phát triển
- `app_wifi` dựa vào `components/wifi_provisioning/` và `components/qrcode/` để tương thích với ESP-IDF v6.0.2; không xóa 2 component shim đó.
- Khi thiết bị mất Wi-Fi trong môi trường chùa/nhà thờ rộng, `app_wifi.c` sẽ tự động retry kết nối theo event `WIFI_EVENT_STA_DISCONNECTED`.
