# navora_GPS
dự án GPS_ cho_xe_đạp
Bo mạch đích: ES3C28P (2.8" ILI9341V + FT6336G + SDIO 1-bit + ESP32-S3 N16R8 16MB Flash / 8MB OPI PSRAM)
Tự động dò & kiểm tra kết nối GPS: Tự dò RX-onlyan toàn trên 4 chân ( IO44, IO14, IO43, IO21) qua 5 baud ( 9600.. 115200), hỗ trợ UBX & NMEA ( GP/GN/GA/GB/GL/BD). Nhấn nút GPS trên màn hình để kiểm tra trạng thái kết nối dây ( 0 bytevs đã kết nối), chân IO, baud, số câu NMEA/UBX, số vệ tinh Sử dụng/Thấy và dB.
Tương tự trực tiếp: Gói bản đồ /nav_map_<tỉnh>từ https://esp32nav.thomas-vu.net/ban-do.html và Bluetooth NavESP


  # Trần Tiên Bản đồ offline Lâm Đồng 20 km
Dành cho Freenove ESP32-S3 Touch 2.8" / cấu hình ES3C28P (16 MB flash, 8 MB PSRAM). Tâm bản đồ: 11°41′10.4″B 108°20′11.3″Đ.

thân và dùng
Load firmware/tran-tien-map-es3c28p-full-v0.3.1.binqua USB-C tại 0x0 . Bản ứng dụng chỉ ở 0x10000 chỉ được sử dụng nếu bảng đã có bản đồ phân vùng chương trình cơ sở đúng.
Copy thư mục navora bên trong sd-card microSD FAT32 gốc. Tệp nằm ở /navora/lam-dong-20km.nvm. If đã sử dụng phiên bản v0.3.0, hãy giữ nguyên thẻ.
Đấu GPS TX → IO14 , GPS RX ← IO21 , GND chung; sử dụng NMEA 9600 baud. Firmware không đọc GPS từ cổng RXD/TXD riêng.
Mở Bản đồ để kéo/thu phóng. Chọn Địa điểm hoặc Chạm trên bản đồ, chờ GPS có vị trí trong vùng rồi nhấn Chỉ đường .
đèn qua rơ le
Sử dụng rơle mô-đun kích thước THẤP , có ngõ IN tương thích logic 3,3 V.
Đấu rơle IN → IO2 trên đầu cắm IO, cùng hàng IO14 và IO21. Đấu GND chung; cấp VCC theo mô-đun số. Không đưa ra 5 V vào IO2.
Chọn tab Đèn → Bật đèn hoặc Tắt đèn . Đổi tab không thay đổi trạng thái chuyển tiếp. Mỗi lần khởi động firmware, hãy cài đặt rơle về Tắt. Tính năng không cần GPS hoặc thẻ SD.
Freenove đầu cắm sơ đồ .

Tự xây dựng
Giải thích cả gói nén. Mở terminal tại thư mục sourcevà chạy pio runPlatformIO. Lần xây dựng đầu tiên cần có mạng để tải thư viện và chuỗi công cụ. Bản dựng sẵn xem bản đồ và tìm tuyến không cần Wi-Fi.

Xem source/OFFLINE_LAM_DONG.mdđể biết phạm vi dữ liệu, cách sử dụng và tạo gói từ Geofabrik. Không đính kèm file PBF toàn Việt Nam. Bản đồ dữ liệu: © Người đóng góp OpenStreetMap, ODbL 1.0; https://www.openstreetmap.org/copyright .

Bản đồ chương trình cơ sở và XiaoZhi tải thay thế nhau, không tải chung vào địa chỉ 0x0.


# Novara Trần Tiên (ES3C28P — nền tảng `esp32_nav` / NavESP)

Firmware dẫn đường xe máy xây dựng lại hoàn toàn trên nền **[quangvd917/esp32_nav](https://github.com/quangvd917/esp32_nav)** (ESP-IDF 5.5 + LVGL 9), tùy chỉnh trực tiếp cho bo mạch **ES3C28P 2.8" ESP32-S3 N16R8** (16 MB Flash, 8 MB OPI PSRAM).

## Tính năng chính
- **Bản đồ xoay mượt theo hướng đi (Heading-up / North-up):** ghép 3×3 tile LZ4 vào PSRAM 8 MB, xoay 1 lần không lộ đường nối, hỗ trợ chế độ Ngày/Đêm.
- **Tên đường tiếng Việt luôn đứng thẳng** (font Be Vietnam Pro nhúng sẵn), thanh dưới hiện tên đường đang đi, tự đổi zoom theo tốc độ.
- **Tương thích trực tiếp bản đồ & app NavESP:**
  - Chép trực tiếp các gói bản đồ tỉnh (`/nav_map_<tỉnh>`) từ **https://esp32nav.thomas-vu.net/ban-do.html** vào gốc thẻ microSD FAT32.
  - Kết nối Bluetooth (tên `NavESP`, UUID chuẩn `4e415600-ba5e-4c0d-8e2f-6a1b3c5d7e90`) với app iOS NavESP hoặc `tools/ble_test/send_route.py` để gửi tuyến đường chỉ dẫn rẽ từng bước.
  - Có nút **SIM** ngay trên màn hình để chạy giả lập dọc tuyến mẫu (kiểm tra bản đồ và chỉ đường không cần GPS/app).
- **Tự dò GPS 4 chân an toàn + Kiểm tra kết nối GPS trực tiếp:**
  - Giải phóng hoàn toàn UART0 (`GPIO43/44`) bằng `USB-Serial-JTAG`.
  - Tự dò chế độ chỉ đọc (`RX-only`, không xung đột TX kể cả khi cắm ngược dây) trên **IO44**, **IO14**, **IO43 (đảo)** và **IO21 (đảo)** qua các baud `9600 / 38400 / 115200 / 19200 / 57600`.
  - Hỗ trợ cả **UBX** (NEO-M8U, NEO-M8N) lẫn **NMEA** (NEO-6M, NEO-7M, NEO-8M, ATGM336H, BeiDou `$BD`).
  - Bấm nút **GPS** bên phải hoặc thanh trạng thái góc trên trái để xem **đã nối / chưa nối GPS (0 byte)**, chân IO phát hiện được, tốc độ baud, số câu hợp lệ, số vệ tinh **Dùng / Thấy (GSV)**, cường độ sóng **dB**, tọa độ, kèm nút **Dò lại**, **SIM**, **Đèn IO2**, **Đêm/Ngày**.

## Sơ đồ chân phần cứng `ES3C28P`

| Khối | Chân GPIO ES3C28P | Ghi chú |
|---|---|---|
| Màn hình ILI9341V 2.8" SPI2 | SCK `12`, MOSI `11`, MISO `13`, CS `10`, DC `46`, BL `45` (DC 100%, không PWM) | Ngang 320×240, đảo màu IPS |
| Cảm ứng điện dung FT6336G | SDA `16`, SCL `15`, RST `18`, INT `17` (I2C `0x38`) | Chạm kéo bản đồ mượt |
| Khe MicroSD (SDIO 1-bit) | CLK `38`, CMD `40`, D0 `39` | Thẻ FAT32, chép thư mục `nav_map_<tỉnh>` |
| GPS UART (tự dò 4 chân) | Jack UART `IO44`/`IO43` hoặc Jack IO `IO14`/`IO21` | Cắm chuẩn hay đảo TX/RX đều tự nhận |
| Relay đèn ngoài | `IO2` (Active LOW) | Bật/tắt từ bảng tiện ích trên màn hình |
| Đo pin ADC | `IO9` (chia áp 1/2) | Hiển thị `%` trên thanh trạng thái |
| Loa FM8002E Amp EN | `IO1` (kéo HIGH để tắt tiếng tránh ù) | |

## Nạp firmware hợp nhất (`merged`)

File firmware hợp nhất (đã gộp `bootloader.bin` tại `0x0` + `partitions.bin` tại `0x8000` + `firmware.bin` tại `0x10000`) nằm trong thư mục `releases/`:

- **`releases/novara-tran-tien-es3c28p-merged.bin`** — nạp trực tiếp tại offset **`0x0`**:

```bash
esptool.py --chip esp32s3 -p <COM_PORT> -b 921600 write_flash 0x0 releases/novara-tran-tien-es3c28p-merged.bin
```

*(Hoặc nạp qua trình duyệt bằng ESP Web Tool tại địa chỉ `0x0`, flash mode `DIO`, 16 MB).*

## Tự build từ mã nguồn (PlatformIO + ESP-IDF 5.5)

```bash
pio run -e es3c28p
```

## Giấy phép & Ghi công
- Xây dựng dựa trên **[quangvd917/esp32_nav](https://github.com/quangvd917/esp32_nav)** (giấy phép MIT, xem [LICENSE](LICENSE)).
- Font Be Vietnam Pro (SIL OFL) và dữ liệu OpenStreetMap (ODbL).
