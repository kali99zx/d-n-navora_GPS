# navora_GPS
dự án GPS_ cho_xe_đạp
Bo mạch đích: ES3C28P (2.8" ILI9341V + FT6336G + SDIO 1-bit + ESP32-S3 N16R8 16MB Flash / 8MB OPI PSRAM)
Tự động dò & kiểm tra kết nối GPS: Tự dò RX-onlyan toàn trên 4 chân ( IO44, IO14, IO43, IO21) qua 5 baud ( 9600.. 115200), hỗ trợ UBX & NMEA ( GP/GN/GA/GB/GL/BD). Nhấn nút GPS trên màn hình để kiểm tra trạng thái kết nối dây ( 0 bytevs đã kết nối), chân IO, baud, số câu NMEA/UBX, số vệ tinh Sử dụng/Thấy và dB.
Tương tự trực tiếp: Gói bản đồ /nav_map_<tỉnh>từ https://esp32nav.thomas-vu.net/ban-do.html và Bluetooth NavESP
