# Đặc Thù Công Dụng & Đối Tượng Mục Tiêu (Target Customers)

## 3. Trạng thái hiện thực trong firmware

- Gia đình: hiệu ứng Candle, Auto Off và thao tác nút vật lý đa cử chỉ đã được nối trong `main/app_driver.c`.
- Chùa chiền: preset Halo vàng, độ sáng giới hạn/gamma và schedule RainMaker đã được hỗ trợ; lịch Âm vẫn do app/backend quy đổi sang lịch Dương.
- Nhà thờ: fade/gamma và các tham số Effect/Speed/Auto Off có thể dùng cho scene/group RainMaker; việc bật Scenes phụ thuộc API phiên RainMaker đã cài và cần xác nhận khi build.


- **BLE Provisioning + QR Code**: Người dùng / ban quản lý chùa, nhà thờ chỉ cần quét QR trên điện thoại để kết nối đèn vào Wi-Fi mà không cần cấu hình phức tạp.
- **ESP RainMaker Cloud + App**: Bật/tắt từ xa khi đi vắng (ví dụ đi công tác, du lịch vẫn thắp hương/bật đèn bàn thờ từ xa), chỉnh độ sáng, màu sắc theo nhóm nhiều đèn.
- **Offline Scheduling (`esp_rmaker_schedule`)**: Tự động bật/tắt đúng giờ hành lễ (sáng 5h, tối 18h) ngay cả khi nhà/chùa mất kết nối Internet (vì ESP32 lưu lịch cục bộ và đồng bộ SNTP).
- **Local Control (mDNS / HTTPS)**: Điều khiển tức thì trong mạng LAN khi rớt mạng Internet, không bị trễ.
- **Power Management (DFS + Light-sleep)**: Đèn bàn thờ thường cắm điện 24/7; khi tắt đèn, chip tự hạ xung và vào Light-sleep giúp giảm nhiệt, tăng tuổi thọ linh kiện nguồn.
- **2-Phase OTA & ESP Insights**: Đặc biệt quan trọng cho **chùa / nhà thờ** (lắp hàng chục đèn trên cao): cập nhật tính năng mới không cần tháo đèn, và theo dõi từ xa xem đèn nào yếu sóng Wi-Fi hoặc bị sập nguồn.

---

## 2. Đặc thù riêng cho từng đối tượng & tính năng nên bổ sung

### Gia đình (Dân dụng)
- **Thay thế nến/nhang điện tử an toàn**: Bổ sung hiệu ứng **ánh nến lập lòe tự nhiên** (Candlelight flicker nhẹ nhàng) và **tự động hẹn giờ tắt** (tránh nguy cơ cháy nổ như nến thật).
- **Thân thiện người lớn tuổi**: Giữ nút bấm vật lý / công tắc cảm ứng ngay trên chân đèn để ông bà không cần mở app vẫn bật/tắt và đổi chế độ sáng được.

### Chùa chiền (Phật giáo)
- **Màu sắc & Hiệu ứng**: Tông vàng ấm (2700K–3000K) cho trang nghiêm, hoặc hiệu ứng vòng hào quang (LED địa chỉ như WS2812B / SK6812 RGBWW chạy chuyển sắc chậm, êm).
- **Lịch Âm (Rằm / Mùng 1)**: Firmware ESP32 mặc định dùng lịch Dương (`esp_rmaker_schedule`), nên phần App di động / Backend có thể quy đổi ngày Rằm, Mùng 1, ngày Vía sang lịch Dương rồi đẩy lịch bật sáng hơn hoặc đổi hiệu ứng xuống ESP32.

### Nhà thờ (Thiên chúa giáo)
- **Điều khiển theo nhóm (Grouping / Scene)**: RainMaker hỗ trợ gom nhóm thiết bị (ví dụ: *Bàn thờ chính*, *Đài Đức Mẹ*, *Hành lang*) để bật đồng loạt theo từng khung giờ Thánh lễ.
- **Chiếu sáng kiến trúc (Dimming)**: Cần mức sáng mượt (Gamma correction) từ sáng dịu lúc cầu nguyện đến sáng rõ khi cử hành lễ.
