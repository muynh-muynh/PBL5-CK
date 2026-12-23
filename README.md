# PBL5-CK — Smart Altar Light (Đèn Bàn Thờ Thông Minh)

Hệ thống **Đèn Bàn Thờ Thông Minh** phát triển trên nền tảng **ESP32-C3 / ESP32-S3** và **ESP-IDF v6.0.2**, ứng dụng kiến trúc IoT công nghiệp từ dự án PBL5 cho 3 nhóm đối tượng: **Gia đình (Dân dụng)**, **Chùa chiền (Phật giáo)**, và **Nhà thờ (Thiên chúa giáo)** (chi tiết chiến lược tại [`target-customer.md`](./target-customer.md)).

---

## Tính năng cốt lõi

- **Cloud Control & Voice Assistant**: Kết nối **ESP RainMaker Cloud** (MQTT/TLS AWS IoT Core), hỗ trợ điều khiển từ xa qua app di động và tích hợp sẵn **Google Home / Google Assistant** thông qua thiết bị chuẩn `Lightbulb` (`Power`, `Brightness`, `Hue`, `Saturation`).
- **Hiệu ứng vòng LED (13 chế độ)**: `Static`, `Candle` (ánh nến lập lòe), `Halo` (hào quang hoa sen), `Breath` (nhịp thở thiền 6 lần/phút), `Rainbow` (cầu vồng xoay), `Wave` (sóng nước dâng lễ), `Bloom` (bung nở hoa sen), `Incense` (nếp khói trầm hương), `Aurora` (quang phổ Bắc Cực), `Vigil` (ánh thánh đường — Âu-Mỹ), `Fire` (lửa đom đóm), `Comet` (sao chổi bay), `Twinkle` (sao đêm lấp lánh) — tốc độ 1–10, gamma 2.2, trần công suất mặc định 60%; 10 preset nút nhấn bám phong tục Á, Âu-Mỹ và toàn cầu.
- **Đồng Bộ Đôi ESP-NOW (2 đèn thờ)**: hai ESP32-C3 ghép đôi qua broadcast ESP-NOW không cần router/Internet; 3 chế độ — **Độc lập**, **Mirror** (đèn B soi nguyên trạng thái đèn A: on/off/HSV/effect/speed/auto), **Nghi lễ** (bấm nút vật lý 1 đèn → 2 đài thắp/tắt cùng lúc); liveness 15 s, dedup seq, giữ cài đặt qua NVS.
- **Hẹn giờ tắt an toàn**: `AutoOffMin` 0–240 phút, bước 15; khi hết giờ đèn fade-out và báo cáo Power/AutoOffMin về cloud.
- **Web App / PWA điều khiển & Lịch Âm (`altar_webapp/`)**: Giao diện React 18 tối ưu cho iPhone/Android/PC với mô phỏng 8 LED, tính ngày Rằm/Mùng 1 Âm lịch Việt Nam, quản lý nhóm đèn và Chế độ Demo 1-chạm.
- **Preset nút nhấn cho người lớn tuổi**: một chạm bật/tắt, hai chạm xoay bốn preset (Candle/Halo/sáng lễ/dịu ban đêm), press repeat từ lần thứ ba xoay độ sáng 20/50/80/100%, giữ 8 giây để reset có cảnh báo đỏ.
- **Local Control**: Điều khiển tức thì trong mạng LAN qua HTTP/HTTPS + mDNS (`CONFIG_ESP_RMAKER_LOCAL_CTRL_AUTO_ENABLE=y`) ngay cả khi mất Internet.
- **BLE Provisioning & QR Code**: Cấp phát Wi-Fi lần đầu qua Bluetooth Low Energy (NimBLE) bằng cách quét mã QR trên terminal.
- **Offline Scheduling & SNTP**: Đồng bộ thời gian thực (`pool.ntp.org`) và lưu lịch bật/tắt cục bộ trên thiết bị.
- **2-Phase OTA & Rollback**: Cập nhật firmware từ xa qua RainMaker OTA kèm tự kiểm tra phần cứng/NVS/MQTT 2 pha, tự quay về bản cũ nếu bản mới lỗi.
- **Power Management & Optimizer**: Dynamic Frequency Scaling (`40–160 MHz`), FreeRTOS Tickless Idle Light-sleep, PM Lock theo trạng thái đèn, GPIO wakeup và Wi-Fi `WIFI_PS_MAX_MODEM`.
- **ESP Insights Remote Diagnostics**: Giám sát từ xa (Error/Warning/Event logs, Heap, Wi-Fi RSSI, ELF Core Dump lưu Flash) dùng chung kênh MQTT RainMaker (tiết kiệm 30–40 KB SRAM).

---

## Kiến trúc Module

Mỗi module đều có tệp `AGENTS.md` riêng mô tả bối cảnh, tệp thành phần và luồng hoạt động (xem quy tắc tại [`AGENTS.md`](./AGENTS.md)).

```text
PBL5-CK/
├── main/                       # Tầng điều phối ứng dụng & driver nút nhấn/LED
├── altar_webapp/               # Giao diện Web App / PWA React 18 + Lịch Âm + Proxy RainMaker
├── components/
│   ├── app_cloud/              # RainMaker Cloud, Local Control, Schedules, SNTP
│   ├── app_sync/               # Đồng bộ 2 đèn thờ qua ESP-NOW (Mirror / Nghi lễ)
│   ├── app_ota/                # OTA Upgrade & 2-Phase Rollback Diagnostics
│   ├── app_pm/                 # Power Management (DFS, Light-sleep, PM Lock, Wi-Fi PS)
│   ├── app_insights/           # ESP Insights (Shared MQTT + Core Dump)
│   ├── light_driver/           # Driver WS2812B SPI2 DMA & PWM LEDC
│   ├── button/                 # HAL nút nhấn vật lý chống dội (iot_button)
│   ├── app_storage/            # NVS Flash Storage
│   ├── app_wifi/               # Wi-Fi STA & BLE NimBLE Provisioning
│   ├── qrcode/                 # Shim QR Code cho ESP-IDF v6.0.2
│   └── wifi_provisioning/      # Shim network_provisioning cho ESP-IDF v6.0.2
├── partitions.csv              # Bảng phân vùng 4MB (ota_0, ota_1, fctry, coredump)
├── sdkconfig.defaults          # Cấu hình mặc định (PM, OTA, Local Control, Insights)
├── target-customer.md          # Chiến lược đặc thù cho 3 đối tượng mục tiêu
└── AGENTS.md                   # Quy tắc kiến trúc & đồng bộ tài liệu module
```

---

## Bảng phân vùng Flash (4MB)

| Phân vùng | Loại | Kích thước | Mục đích |
| :--- | :--- | :---: | :--- |
| `sec_cert` | `0x3F` | 12 KB | Chứng chỉ bảo mật thiết bị |
| `nvs` | `data/nvs` | 24 KB | Lưu Wi-Fi & thông số hệ thống |
| `otadata` | `data/ota` | 8 KB | Trạng thái chọn slot boot OTA |
| `phy_init` | `data/phy` | 4 KB | Dữ liệu hiệu chuẩn RF |
| `ota_0` | `app/ota_0` | 1920 KB | Firmware chính Slot 0 |
| `ota_1` | `app/ota_1` | 1920 KB | Firmware dự phòng/OTA Slot 1 |
| `fctry` | `data/nvs` | 24 KB | Thông tin xuất xưởng (Factory NVS) |
| `coredump` | `data/coredump` | 64 KB | Lưu ELF Core Dump khi xảy ra Crash |

---

## Đấu dây & phần cứng

Với vòng WS2812 8 bóng: nối GPIO4 qua điện trở khoảng 330 Ω tới DIN; đặt tụ khoảng 1000 µF giữa 5V và GND sát vòng LED; nối chung GND giữa nguồn vòng và ESP32. Nếu tín hiệu 3.3V chập chờn, khuyến nghị bộ chuyển mức 3.3V→5V như 74HCT125. Tám LED trắng toàn phần có thể đạt khoảng 480 mA, vì vậy dùng nguồn 5V tối thiểu 1A. Cấp nguồn vòng qua chân 5V, không cấp vòng LED từ chân 3V3 của ESP32.

---

## Hướng dẫn Build & Flash (ESP-IDF v6.0.2)

1. Chọn chip mục tiêu (ví dụ `esp32c3` hoặc `esp32s3`):
   ```powershell
   idf.py set-target esp32c3
   ```
2. Biên dịch firmware:
   ```powershell
   idf.py build
   ```
3. Nạp firmware và mở Serial Monitor:
   ```powershell
   idf.py -p COM3 flash monitor
   ```

---

## Chạy giao diện Web điều khiển (`altar_webapp/`)

Chạy máy chủ Python nội bộ (không cần cài thêm thư viện ngoài):
```powershell
python altar_webapp/server.py
```
Sau đó mở `http://localhost:8080` trên máy tính (hoặc `http://<IP-LAN>:8080` trên điện thoại cùng Wi-Fi). Có thể đăng nhập bằng tài khoản ESP RainMaker hoặc bấm **Chế độ Demo** để xem giao diện ngay.
