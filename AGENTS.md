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
- **Giao diện Web điều khiển (React PWA + Lịch Âm)**: [`altar_webapp/AGENTS.md`](./altar_webapp/AGENTS.md)
- **Các module nghiệp vụ (`components/`)**:
  - [`components/app_cloud/AGENTS.md`](./components/app_cloud/AGENTS.md) — RainMaker Cloud, Local Control (HTTP/HTTPS + mDNS), Schedule, SNTP & Google Home/Assistant
  - [`components/app_sync/AGENTS.md`](./components/app_sync/AGENTS.md) — Đồng bộ 2 đèn thờ qua ESP-NOW (Mirror/Nghi lễ/Độc lập), pairing broadcast & lệnh đôi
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

## 4. Trạng thái triển khai Smart Altar Light
- `light_driver` đã sở hữu state HSV, gamma/trần công suất, effect engine và lưu NVS debounce.
- `app_cloud` giữ Lightbulb chuẩn và thêm Effect/Speed/AutoOffMin/AutoOnMin qua callback một chiều (đồng bộ với `altar_webapp/`).
- `altar_webapp/` cung cấp giao diện React 18 PWA + Lịch Âm Việt Nam (Rằm/Mùng 1) gọi ESP RainMaker REST API v1 qua reverse proxy `server.py`.
- `main` khôi phục state thật trước khi tạo cloud, xử lý preset/nút 8 giây/auto-off/PM lock.
- Không sửa `managed_components/`, không đổi tên shim `qrcode` hoặc `wifi_provisioning`.

## 5. Ranh Giới Module & Kiểm Chứng Biên Dịch
- Giữ ranh giới phụ thuộc một chiều: `main/` điều phối và nối callback xuống `components/`; các module nghiệp vụ trong `components/` không gọi ngược trực tiếp vào hàm trong `main/`.
- Vì người phát triển sẽ build ở môi trường ESP-IDF riêng, phiên triển khai này chỉ rà soát tĩnh; khi có toolchain cần chạy:
  ```powershell
  idf.py -C D:\Document\PBL5-CK -B D:\Document\PBL5-CK\build build
  ```
- Không tạo lại `CMakePresets.json` với `${sourceDir}` để tránh xung đột với tham số `-B` của VS Code ESP-IDF.
