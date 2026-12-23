# AGENTS.md — `altar_webapp/` (Smart Altar Light React PWA Web App)

## 1. Bối cảnh & Vai trò
`altar_webapp/` là ứng dụng Web App / PWA riêng viết bằng **React 18 (ESM + `htm`)** phục vụ 3 nhóm đối tượng trong [`target-customer.md`](../target-customer.md) (**Gia đình**, **Chùa chiền**, **Nhà thờ**). Ứng dụng chạy mượt trên **Safari iPhone (hỗ trợ Add to Home Screen full-screen)**, Android và máy tính, giao tiếp trực tiếp với firmware ESP32-C3 thông qua **ESP RainMaker Cloud REST API v1**.

## 2. Thành phần tệp
- `index.html`, `manifest.json`, `icon.svg`, `styles.css`: Khung PWA hỗ trợ iOS Safe Area, icon Hoa Sen và giao diện tông Vàng Kim – Sơn Mài trang nghiêm.
- `js/app.js`: Giao diện React 18 gồm 4 phân khu (`Đèn Thờ`, `Lịch Âm`, `Không Gian`, `Thiết Bị`), bảng màu tâm linh đã cân chỉnh gamma phần cứng WS2812B (`Vàng Trầm` vs `Trắng Ấm` ~3000K tách biệt rõ), gửi lệnh đổi màu không lặp lại `Power: true` khi đèn đã bật, và bộ mô phỏng trực quan 8 hạt LED WS2812B thời gian thực.
- `js/lunar.js`: Thuật toán **Âm lịch Việt Nam (Hồ Ngọc Đức, UTC+7)** tính ngày Âm, Can Chi và quét tự động các ngày Sóc (Mùng 1), Vọng (Rằm 15) sắp tới.
- `js/rainmaker.js`: Client giao tiếp REST API ESP RainMaker (`/v1/login2`, `/v1/user/nodes`, `/v1/user/nodes/params`, `/v1/user/node_group`), đóng gói payload `Schedule` chuẩn `esp_rmaker_schedule.c` và hỗ trợ **Chế độ Demo 1-chạm**.
- `server.py` & `start_webapp.bat`: Máy chủ HTTP nội bộ bằng Python chuẩn (không cần cài thư viện ngoài) tích hợp Reverse Proxy `/rmaker/*` → `https://api.rainmaker.espressif.com/*` để tránh hoàn toàn lỗi CORS trên Safari iPhone.
- `vercel.json`: Cấu hình rewrite sẵn sàng deploy miễn phí lên Vercel (HTTPS điều khiển qua 4G/5G mọi nơi).

## 3. Luồng hoạt động
1. Người dùng chạy `python altar_webapp/server.py` trên máy tính (hoặc deploy lên Vercel) và mở link trên Safari iPhone.
2. Đăng nhập bằng tài khoản ESP RainMaker (cùng tài khoản đã quét QR BLE cấp Wi-Fi cho ESP32-C3) hoặc bật **Chế độ Demo**.
3. Khi đổi màu, độ sáng, hiệu ứng (`Static`, `Candle`, `Halo`, `Breath`, `Rainbow`), hẹn giờ tự tắt/tự bật (`AutoOffMin`, `AutoOnMin`, tối thiểu 1 phút) hoặc lưu lịch Rằm/Mùng 1, `rainmaker.js` gửi `PUT /v1/user/nodes/params` → AWS IoT MQTT → `app_cloud.c` trên ESP32-C3.

## 4. Quy tắc cho Agent & Người phát triển
- Giữ đồng bộ tên tham số (`Power`, `Brightness`, `Hue`, `Saturation`, `Effect`, `AutoOffMin`, `AutoOnMin`) với `components/app_cloud/include/app_cloud.h`.
- Khi tạo lịch `Schedule` đẩy xuống ESP32-C3, độ dài `id` bắt buộc `<= 8` ký tự theo giới hạn `MAX_ID_LEN` của `esp_rmaker_schedule.c`.
