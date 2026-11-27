# Trần Tiên v0.3.1 · Bản đồ offline Lâm Đồng 20 km

Dành cho Freenove ESP32-S3 Touch 2.8″ / cấu hình ES3C28P (16 MB flash, 8 MB PSRAM).
Tâm bản đồ: 11°41′10.4″N 108°20′11.3″E.

## Nạp và dùng

1. Nạp `firmware/tran-tien-map-es3c28p-full-v0.3.1.bin` qua USB-C tại **0x0**.
   Bản app-only ở **0x10000** chỉ dùng nếu board đã có đúng phân vùng firmware bản đồ.
2. Chép thư mục `navora` **bên trong** `sd-card` ra gốc microSD FAT32.
   File nằm tại `/navora/lam-dong-20km.nvm`. Nếu đã dùng bản v0.3.0, giữ nguyên thẻ.
3. Đấu **GPS TX → IO14**, **GPS RX ← IO21**, GND chung; dùng NMEA 9600 baud.
   Firmware không đọc GPS từ cổng RXD/TXD riêng.
4. Mở **Bản đồ** để kéo/zoom. Chọn **Địa điểm** hoặc chạm trên bản đồ,
   chờ GPS có vị trí trong vùng, rồi bấm **Chỉ đường**.

## Bật/tắt đèn qua relay

- Dùng module relay **kích LOW**, có ngõ IN tương thích logic 3,3 V.
- Đấu **relay IN → IO2** trên đầu cắm `IO`, cùng hàng IO14 và IO21.
  Đấu GND chung; cấp VCC theo thông số module. Không đưa 5 V vào IO2.
- Chọn tab **Đèn** → **Bật đèn** hoặc **Tắt đèn**. Đổi tab không đổi trạng thái relay.
  Mỗi lần khởi động firmware đặt relay về Tắt. Tính năng không cần GPS hoặc thẻ SD.

[Sơ đồ đầu cắm Freenove](https://docs.freenove.com/projects/fnk0104/en/latest/_images/Preface02.png).

## Tự build

Giải nén cả gói. Mở terminal tại thư mục `source` và chạy `pio run` với
PlatformIO. Lần đầu build cần mạng để tải thư viện và toolchain. Bản dựng sẵn
xem bản đồ và tìm tuyến không cần Wi-Fi.

Xem `source/OFFLINE_LAM_DONG.md` để biết phạm vi dữ liệu, cách dùng và tái tạo
gói từ Geofabrik. Không kèm file PBF toàn Việt Nam. Dữ liệu bản đồ:
© OpenStreetMap contributors, ODbL 1.0; https://www.openstreetmap.org/copyright.

Firmware bản đồ và XiaoZhi nạp thay thế nhau, không nạp chung vào địa chỉ 0x0.
