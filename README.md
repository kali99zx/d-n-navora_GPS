# navora_GPS
dự án GPS_ cho_xe_đạp
Bo mạch đích: ES3C28P (2.8" ILI9341V + FT6336G + SDIO 1-bit + ESP32-S3 N16R8 16MB Flash / 8MB OPI PSRAM)
Tự động dò & kiểm tra kết nối GPS: Tự dò RX-onlyan toàn trên 4 chân ( IO44, IO14, IO43, IO21) qua 5 baud ( 9600.. 115200), hỗ trợ UBX & NMEA ( GP/GN/GA/GB/GL/BD). Nhấn nút GPS trên màn hình để kiểm tra trạng thái kết nối dây ( 0 bytevs đã kết nối), chân IO, baud, số câu NMEA/UBX, số vệ tinh Sử dụng/Thấy và dB.
Tương tự trực tiếp: Gói bản đồ /nav_map_<tỉnh>từ https://esp32nav.thomas-vu.net/ban-do.html và Bluetooth NavESP


   Trần Tiên v0.3.1 · Bản đồ offline Lâm Đồng 20 km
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
