# AGENTS.md — Quy Tắc Kiến Trúc & Bảo Trì Dự Án `PBL5-CK` (Smart Altar Light)

Dự án **Smart Altar Light** (`D:\Document\PBL5-CK`) được xây dựng trên nền tảng **ESP-IDF v6.0.2** (mục tiêu `esp32c3` / `esp32s3`) theo kiến trúc module hóa cho 3 nhóm khách hàng mục tiêu được định nghĩa tại [`target-customer.md`](./target-customer.md).

Mọi lập trình viên và AI coding agent làm việc trong repository này **BẮT BUỘC** tuân thủ các quy tắc dưới đây.

---

## 1. Quy Tắc Tài Liệu Sống Theo Module (Mandatory Module `AGENTS.md` Sync)
- Mỗi module trong `main/` và `components/<module>/` đều có một tệp **`AGENTS.md`** đóng vai trò tài liệu ngữ cảnh ngắn gọn giúp cả **con người** lẫn **AI** nắm bắt nhanh bối cảnh, tệp thành phần và luồng hoạt động của module đó.
- **Quy tắc bắt buộc**: Bất kỳ khi nào **thêm mới, chỉnh sửa logic, thay đổi API, đổi cấu hình phụ thuộc hoặc bảo trì** một module nào, bạn **PHẢI cập nhật đồng thời tệp `AGENTS.md` của chính module đó** ngay trong cùng lần thay đổi.
- Nếu tạo thêm một module mới trong `components/`, phải tạo kèm `<module>/AGENTS.md` theo cấu trúc chuẩn:
  1. **Bối cảnh & Vai trò**
  2. **Thành phần tệp**
  3. **Luồng hoạt động**
  4. **Quy tắc cho Agent & Người phát triển**

---

## 2. Cấu Trúc Module Hiện Hành
- **Tầng điều phối ứng dụng**: [`main/AGENTS.md`](./main/AGENTS.md)
- **Các module nghiệp vụ (`components/`)**:
  - [`components/app_cloud/AGENTS.md`](./components/app_cloud/AGENTS.md) — RainMaker Cloud, Local Control (HTTP/HTTPS + mDNS), Schedule, SNTP & Google Home/Assistant
  - [`components/app_ota/AGENTS.md`](./components/app_ota/AGENTS.md) — OTA Upgrade & 2-Phase Rollback Diagnostics
  - [`components/app_pm/AGENTS.md`](./components/app_pm/AGENTS.md) — Power Management & Optimizer (DFS 40–160 MHz, Light-sleep, PM Lock, Wi-Fi PS)
  - [`components/app_insights/AGENTS.md`](./components/app_insights/AGENTS.md) — ESP Insights Remote Diagnostics (Shared MQTT + ELF Core Dump)
- **Các module phần cứng & kết nối nền (`components/`)**:
  - [`components/light_driver/AGENTS.md`](./components/light_driver/AGENTS.md) — WS2812B SPI2 DMA & LEDC PWM
  - [`components/button/AGENTS.md`](./components/button/AGENTS.md) — Physical Button HAL (`iot_button`)
  - [`components/app_storage/AGENTS.md`](./components/app_storage/AGENTS.md) — NVS Flash Storage
  - [`components/app_wifi/AGENTS.md`](./components/app_wifi/AGENTS.md) — Wi-Fi STA & BLE Provisioning
  - [`components/qrcode/AGENTS.md`](./components/qrcode/AGENTS.md) & [`components/wifi_provisioning/AGENTS.md`](./components/wifi_provisioning/AGENTS.md) — Shim tương thích ESP-IDF v6.0.2

---

## 3. Ranh Giới Module & Kiểm Chứng Biên Dịch
- Giữ ranh giới phụ thuộc một chiều: `main/` điều phối và nối callback xuống `components/`; các module nghiệp vụ trong `components/` không gọi ngược trực tiếp vào hàm trong `main/`.
- Sau mọi chỉnh sửa code hoặc `CMakeLists.txt` / `sdkconfig.defaults`, phải tự chạy build kiểm tra trước khi bàn giao:
  ```powershell
  idf.py -C D:\Document\PBL5-CK -B D:\Document\PBL5-CK\build build
  ```
- Không tạo lại `CMakePresets.json` với `${sourceDir}` để tránh xung đột với tham số `-B` của VS Code ESP-IDF.
