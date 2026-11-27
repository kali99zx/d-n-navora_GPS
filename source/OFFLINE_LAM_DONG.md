# Trần Tiên 0.3.1 — Bản đồ Lâm Đồng 20 km

Dùng với ES3C28P ESP32-S3 16 MB flash / 8 MB PSRAM. Giữ GPS NMEA 9600 baud:
GPS TX → GPIO14, GPS RX ← GPIO21, GND chung.

Tâm gói: **11°41′10.4″N 108°20′11.3″E** (11.68622222, 108.33647222).
Dữ liệu vector và đồ thị được cắt theo bán kính 20 km trên hệ tọa độ phẳng địa phương.
Không cần điện thoại, kết nối BLE hay Wi-Fi để xem bản đồ hoặc tính tuyến.

## 1. Nạp và chuẩn bị thẻ

1. Nạp `tran-tien-map-es3c28p-full-v0.3.1.bin` tại `0x0`. Nếu thiết bị đã dùng đúng
   bảng phân vùng của firmware bản đồ, có thể nạp `tran-tien-map-es3c28p-app-v0.3.1.bin` tại `0x10000`.
   Không cần xóa toàn bộ flash trước khi nạp.
2. Giải nén gói SD vào **gốc thẻ microSD FAT32**, không đổi tên file:
   ```text
   SD:/
   └── navora/
       ├── lam-dong-20km.nvm
       └── lam-dong-20km.json
   ```
   Dữ liệu bản đồ không đổi so với v0.3.0; có thể giữ nguyên thẻ đang dùng.
   Firmware chỉ đọc file `.nvm`; JSON mô tả nguồn, vùng phủ và checksum.
   File `active.csv` nếu có vẫn dùng được, nhưng không bắt buộc.
3. Cắm thẻ rồi khởi động. Khi nạp đúng gói, board mở tab Bản đồ; serial
   115200 có dòng `[MAP] Đã nạp bản đồ offline 20 km`.
   Có thể xem vùng ở tâm ngay khi chưa có GPS.

## 2. Xem và chọn nơi đến

- **Kéo bản đồ** rồi nhấc tay để dịch vùng đang xem. Dùng **+ / −** để đổi
  giữa 5 mức zoom. **Về GPS** về vị trí hiện tại nếu GPS đang ở trong vùng.
- **Địa điểm** mở danh sách điểm có tên trong OpenStreetMap. Bấm **Loại**
  để đổi nhóm: khu dân cư, nhiên liệu, y tế, ăn uống, du lịch, trường học hoặc khác.
  Danh sách xếp theo khoảng cách tới tâm bản đồ lúc mở; bấm **Trước / Sau**
  để xem các trang. Hoặc chạm trực tiếp lên bản đồ để chọn một tọa độ.
- Chờ biểu tượng GPS hợp lệ, chọn điểm rồi bấm **Chỉ đường**. Board tính
  tuyến từ vị trí hiện tại. Tab **Dẫn đường** hiện hướng rẽ gần nhất, khoảng
  cách và ETA; tab **Bản đồ** hiện vệt tuyến màu xanh. Nếu đang dùng xe,
  dừng xe trước khi chạm màn hình.

## 3. Giới hạn dữ liệu và dẫn đường

- Gói chỉ bao phủ vòng 20 km. Cả hai đầu tuyến và đường nối phải nằm trong
  gói. Không có tuyến nếu không tìm được đường phù hợp sát điểm hoặc không
  có kết nối trong đồ thị. Phần cuối tuyến dừng ở điểm gần nhất trên đường
  đi được; không vẽ đường tắt từ đường vào chính xác cửa địa điểm.
- Dữ liệu lấy từ OSM: địa điểm chưa được ghi hoặc không có tên có thể không
  xuất hiện. Nền vector gồm đường, đường mòn, đường sắt, đường viền nước
  và mảng xanh đã được ghi. Không có ảnh vệ tinh hoặc dữ liệu giao thông.
- Bộ chọn đường dùng hồ sơ xe máy: bỏ cao tốc, lọc đường hạn chế, xét
  đường một chiều và hỗ trợ ràng buộc rẽ qua một nút nếu có dữ liệu.
  Chưa xử lý hạn chế qua cả một đoạn đường, hạn chế theo giờ hay lối ra
  vòng xuyến chuyên biệt. Chỉ dẫn rẽ suy từ đường và giao lộ trên tuyến;
  ưu tiên biển báo thực tế. Khi báo **Lệch tuyến**, chọn lại điểm đến để tính
  lại từ vị trí mới.
- Tuyến tính trên board dùng trong phiên hiện tại. Không ghi đè
  `active.csv`. GPS ở ngoài vùng vẫn có thể dùng tuyến CSV, nhưng không
  thể tính tuyến mới bằng gói 20 km.

## 4. Bật/tắt đèn

Mở tab **Đèn** rồi chọn **Bật đèn** hoặc **Tắt đèn**. Đấu `IN` của module relay kích LOW,
tương thích logic 3,3 V, vào **IO2** trên cùng đầu cắm `IO` với IO14/IO21. Nối GND chung
và cấp VCC theo nhãn module. Firmware luôn đặt relay về Tắt khi khởi động. Tính năng này
không cần GPS hoặc thẻ SD. Xem [sơ đồ chân](README.md#1-đấu-gps-và-relay-đèn).

## 5. Nguồn và tái tạo

© OpenStreetMap contributors · Open Database License 1.0.
Nguồn: [Geofabrik Việt Nam](https://download.geofabrik.de/asia/vietnam.html),
snapshot 2026-11-18 21:21:02 UTC. Không tải tile từ máy chủ bản đồ công cộng.
Mã tạo gói và cấu trúc định dạng ở `tools/build_offline_map.py`.

```sh
python3 -m pip install osmium
python3 tools/build_offline_map.py vietnam-latest.osm.pbf lam-dong-20km.nvm
g++ -std=c++20 -O2 -Isrc tests/offline_graph_test.cpp src/offline_graph.cpp -o /tmp/navora-graph-test
/tmp/navora-graph-test lam-dong-20km.nvm
pio run
```
