[README_NAVORA.md](https://github.com/user-attachments/files/35538370/README_NAVORA.md)
# NAVORA GPS — Thiết bị dẫn đường GPS ngoại tuyến

> **Dự án thử nghiệm trên ESP32-S3 ES3C28P**  
> Bản đồ ngoại tuyến Lâm Đồng bán kính 20 km · Màn hình cảm ứng 2,8 inch · GPS UART · microSD · Bluetooth LE

<p align="center">
  <img src="https://img.shields.io/badge/Platform-ESP32--S3-blue?style=for-the-badge" alt="Platform ESP32-S3" />
  <img src="https://img.shields.io/badge/Display-2.8%20inch-2563eb?style=for-the-badge" alt="Display 2.8 inch" />
  <img src="https://img.shields.io/badge/Map-Offline-168a55?style=for-the-badge" alt="Offline map" />
  <img src="https://img.shields.io/badge/Map%20firmware-Tr%E1%BA%A7n%20Ti%C3%AAn%20v0.3.1-6b58a5?style=for-the-badge" alt="Trần Tiên v0.3.1" />
</p>

**NAVORA GPS** là dự án thiết bị dẫn đường nhỏ gọn phát triển trên nền tảng ESP32-S3. Mục tiêu của dự án là hiển thị bản đồ ngoại tuyến, nhận dữ liệu vị trí từ mô-đun GPS, tìm địa điểm và tính tuyến ngay trên thiết bị. Giao diện có các khu vực **Dẫn đường**, **Bản đồ**, **Vệ tinh** và **Đèn**.

Tên hiển thị trên màn hình khởi động hiện tại: **Trần Tiên**.

> **Lưu ý về trạng thái dự án:** Đây là nguyên mẫu đang phát triển. Ảnh thử nghiệm hiện có chứng minh giao diện và một số màn hình chức năng đã chạy; tuy nhiên, ảnh trang vệ tinh ghi nhận `0 VT` và `HDOP 99.9`, nên chưa thể xem đó là bằng chứng GPS đã bắt được vị trí hợp lệ. Một ảnh khác hiển thị thông báo chưa đọc được thẻ SD. Các chức năng GPS và đọc thẻ cần được kiểm tra lại trên thiết bị thực tế trước khi sử dụng để dẫn đường.

---

## Mục lục

- [Hình ảnh thiết bị](#hình-ảnh-thiết-bị)
- [Phần cứng mục tiêu](#phần-cứng-mục-tiêu)
- [Tính năng](#tính-năng)
- [Các nhánh firmware và lưu ý tương thích](#các-nhánh-firmware-và-lưu-ý-tương-thích)
- [Chuẩn bị thẻ microSD](#chuẩn-bị-thẻ-microsd)
- [Đấu nối phần cứng](#đấu-nối-phần-cứng)
- [Nạp firmware](#nạp-firmware)
- [Sử dụng bản đồ và dẫn đường](#sử-dụng-bản-đồ-và-dẫn-đường)
- [GPS: kiểm tra và xử lý lỗi](#gps-kiểm-tra-và-xử-lý-lỗi)
- [Tự biên dịch mã nguồn](#tự-biên-dịch-mã-nguồn)
- [Phạm vi bản đồ và giới hạn](#phạm-vi-bản-đồ-và-giới-hạn)
- [Cấu trúc repository](#cấu-trúc-repository)
- [Nguồn tham khảo và ghi công](#nguồn-tham-khảo-và-ghi-công)

## Hình ảnh thiết bị

Các hình dưới đây là ảnh thực tế/giao diện đã được đính kèm trong repository:

<p align="center">
  <img src="https://github.com/user-attachments/assets/be812408-2972-4ea2-8152-30206f5aed6b" alt="NAVORA GPS — ảnh thiết bị thực tế 1" width="32%" />
  <img src="https://github.com/user-attachments/assets/b17f6fb7-6152-4cea-9e39-9a4f087b9c36" alt="NAVORA GPS — ảnh thiết bị thực tế 2" width="32%" />
  <img src="https://github.com/user-attachments/assets/cada7acb-e66b-4391-9bdb-6d0550f7e932" alt="NAVORA GPS — ảnh giao diện và bản đồ" width="32%" />
</p>
<img width="1075" height="2460" alt="1795804144741_350647220014190883_g5672213831690858825_c1c487fe2dd93608d36fc95b6ef09d83" src="https://github.com/user-attachments/assets/3fccc32c-f6f7-4cbc-bb62-e2afe3f529d4" />
<img width="960" height="1280" alt="1795109731133_350647220014190883_2603537348348726751_13a8c374dbef268cf6c0e31d9b79d848" src="https://github.com/user-attachments/assets/dc2b96a8-ca3d-4633-890a-374a5016f43f" />
<img width="474" height="549" alt="Screenshot 2026-12-05 093330" src="https://github.com/user-attachments/assets/52cca958-7a24-484f-836a-c5d0ea3ff52b" />

## Phần cứng mục tiêu

| Thành phần | Thông số |
|---|---|
| Bo mạch | Freenove ESP32-S3 Touch 2.8 inch, cấu hình ES3C28P |
| Vi điều khiển | ESP32-S3 N16R8 |
| Flash | 16 MB |
| PSRAM | 8 MB OPI PSRAM |
| Màn hình | TFT 2,8 inch, driver ILI9341V |
| Cảm ứng | FT6336G |
| Thẻ nhớ | microSD, giao tiếp SDIO 1-bit theo cấu hình bo mạch |
| Định vị | Mô-đun GPS UART, NMEA; nhánh NavESP có hỗ trợ UBX |
| Kết nối không dây | Bluetooth Low Energy (BLE) ở nhánh tương thích NavESP |
| Điều khiển ngoại vi | GPIO2 cho tín hiệu điều khiển module relay tương thích logic 3,3 V |

## Tính năng

### Bản đồ ngoại tuyến

- Đọc gói bản đồ tỉnh từ thẻ microSD, không cần tải bản đồ qua Wi-Fi trong lúc sử dụng.
- Gói thử nghiệm hiện có: **Lâm Đồng bán kính 20 km**.
- Kéo bản đồ, phóng to/thu nhỏ qua các mức zoom và đưa màn hình về vị trí GPS khi có tọa độ hợp lệ.
- Hiển thị các địa điểm có dữ liệu trong OpenStreetMap, có thể lọc theo nhóm như khu dân cư, nhiên liệu, y tế, ăn uống, du lịch và trường học.
- Chạm vào một địa điểm hoặc vị trí trên bản đồ để chọn điểm đến.

### Dẫn đường

- Tính tuyến trên thiết bị từ vị trí GPS hiện tại đến điểm được chọn, trong phạm vi dữ liệu bản đồ đã nạp.
- Hiển thị hướng rẽ tiếp theo, khoảng cách và thời gian dự kiến (ETA) theo dữ liệu tuyến.
- Vẽ tuyến trên màn hình bản đồ.
- Nhánh NavESP có chế độ **SIM** để mô phỏng hành trình, kiểm tra giao diện bản đồ và chỉ đường mà không cần GPS hoặc ứng dụng điện thoại.

### Thông tin vệ tinh và kiểm tra GPS

- Trang Vệ tinh hiển thị thông tin GPS như số vệ tinh, độ cao, tốc độ và HDOP.
- Nhánh NavESP có màn hình kiểm tra kết nối GPS: trạng thái dữ liệu nhận được, chân GPIO, baud rate, số bản tin hợp lệ, vệ tinh thấy/đang sử dụng và cường độ tín hiệu khi dữ liệu đầu vào hỗ trợ.
- Hỗ trợ NMEA; phần mô tả nhánh NavESP cũng nêu hỗ trợ UBX và các nhóm bản tin GP/GN/GA/GB/GL/BD.

### Bluetooth LE — nhánh NavESP

- Tên thiết bị BLE được mô tả là `NavESP`.
- UUID dịch vụ được công bố trong phần mô tả nhánh NavESP: `4e415600-ba5e-4c0d-8e2f-6a1b3c5d7e90`.
- Có thể nhận tuyến từ ứng dụng NavESP trên iOS hoặc công cụ gửi tuyến được mô tả trong mã nguồn.

### Điều khiển đèn — GPIO2

- Có tab Đèn với lựa chọn **Bật đèn** và **Tắt đèn**.
- Firmware bản đồ Trần Tiên v0.3.1 đặt relay về trạng thái Tắt khi khởi động.
- Chức năng điều khiển relay không phụ thuộc GPS hoặc thẻ SD.

## Các nhánh firmware và lưu ý tương thích

Repository hiện mô tả hai cấu hình/phần phát triển có cách kết nối GPS khác nhau. **Không trộn sơ đồ chân hoặc firmware giữa hai cấu hình.**

| Cấu hình | Mục đích | GPS |
|---|---|---|
| **Trần Tiên Map v0.3.1** | Firmware bản đồ ngoại tuyến Lâm Đồng 20 km cho ES3C28P | NMEA 9600 baud; GPS TX → GPIO14, GPS RX ← GPIO21, GND chung |
| **NavESP / `esp32_nav`** | Nhánh phát triển dẫn đường, BLE, bản đồ xoay và kiểm tra GPS nâng cao | Mô tả tự dò RX-only trên GPIO44, GPIO14, GPIO43 đảo và GPIO21 đảo, qua nhiều baud rate; hỗ trợ NMEA và UBX |

Nhánh NavESP được mô tả là xây dựng trên nền [`quangvd917/esp32_nav`](https://github.com/quangvd917/esp32_nav), sử dụng ESP-IDF 5.5 và LVGL 9, tùy chỉnh cho ES3C28P. Các tính năng của nhánh này chỉ nên được xem là có sẵn khi sử dụng đúng mã nguồn và firmware tương ứng.

## Chuẩn bị thẻ microSD

Đối với firmware **Trần Tiên Map v0.3.1**, dùng thẻ microSD định dạng **FAT32**. Giải nén thư mục `navora` trong thư mục `sd-card` của repository ra thư mục gốc thẻ nhớ. Cấu trúc mong đợi:

```text
SD:/
└── navora/
    ├── lam-dong-20km.nvm
    └── lam-dong-20km.json
```

- Firmware đọc dữ liệu bản đồ từ file `.nvm`.
- File `.json` mô tả nguồn dữ liệu, phạm vi vùng phủ và checksum.
- File `active.csv` nếu có vẫn có thể được giữ lại, nhưng không bắt buộc đối với gói bản đồ này.
- Không đổi tên file hoặc đặt thư mục `navora` lồng thêm một cấp.
- Nếu đang dùng dữ liệu thẻ của v0.3.0, tài liệu dự án cho biết có thể giữ nguyên thẻ vì dữ liệu bản đồ không đổi ở v0.3.1.

## Đấu nối phần cứng

### GPS — firmware Trần Tiên Map v0.3.1

Dùng mô-đun GPS xuất dữ liệu NMEA ở **9600 baud**:

| Chân mô-đun GPS | Chân ES3C28P | Ghi chú |
|---|---|---|
| TX | GPIO14 | GPS truyền dữ liệu đến ESP32 |
| RX | GPIO21 | ESP32 truyền dữ liệu đến GPS; chỉ nối khi mô-đun cần nhận dữ liệu |
| GND | GND | Bắt buộc dùng chung mass |

Firmware bản đồ v0.3.1 đọc GPS theo cặp chân nêu trên; tài liệu dự án lưu ý firmware này **không đọc GPS từ cổng RXD/TXD riêng**.

### GPS — nhánh NavESP tự dò

Phần mô tả nhánh NavESP nêu cơ chế dò dữ liệu ở chế độ **RX-only** trên các chân GPIO44, GPIO14, GPIO43 (đảo) và GPIO21 (đảo), với các tốc độ `9600`, `38400`, `115200`, `19200` và `57600` baud. Cơ chế này nhằm tìm luồng dữ liệu GPS mà không phát dữ liệu ngược trong quá trình dò.

> Sơ đồ này thuộc nhánh NavESP, không thay thế sơ đồ GPS cố định của firmware Trần Tiên Map v0.3.1. Hãy xác định đúng firmware đang nạp trước khi đấu dây.

### Relay điều khiển đèn — GPIO2

Tài liệu firmware Trần Tiên v0.3.1 mô tả module relay kích mức LOW, có đầu vào tương thích logic 3,3 V:

| Chân module relay | Kết nối |
|---|---|
| IN | GPIO2 |
| GND | GND chung với ESP32 |
| VCC | Cấp theo đúng thông số in trên module relay |

**An toàn điện:** GPIO ESP32 chỉ dùng làm tín hiệu điều khiển, không cấp tải đèn trực tiếp. Không đưa 5 V vào GPIO2. Chỉ thử nghiệm với module và nguồn điện áp thấp phù hợp; việc đấu nối tải điện công suất hoặc điện lưới phải do người có chuyên môn thực hiện. Kiểm tra đúng cực tính và thông số module trước khi cấp nguồn.

## Nạp firmware

Firmware bản đồ Trần Tiên v0.3.1 được mô tả trong repository:

```text
firmware/tran-tien-map-es3c28p-full-v0.3.1.bin
```

- Nạp bản **full** tại địa chỉ `0x0` qua USB-C bằng công cụ nạp ESP32 phù hợp.
- Bản **app-only**, nếu có trong thư mục firmware, chỉ nạp tại `0x10000` khi bo mạch đã có đúng bảng phân vùng của firmware bản đồ.
- Không nạp bản app-only lên thiết bị chưa có bảng phân vùng tương thích.
- Firmware bản đồ và firmware XiaoZhi là hai lựa chọn thay thế nhau; không nạp chồng hai firmware ở cùng địa chỉ `0x0`.
- Sau khi nạp, chép dữ liệu thẻ microSD theo cấu trúc ở phần trên rồi khởi động lại thiết bị.

Tên file firmware và địa chỉ nạp cần được kiểm tra lại trong thư mục `firmware` trước mỗi lần cập nhật. Không dùng file `.bin` của nhánh khác chỉ vì cùng tên bo mạch.

## Sử dụng bản đồ và dẫn đường

1. Khởi động thiết bị với firmware và thẻ microSD tương thích.
2. Mở tab **Bản đồ**. Khi gói dữ liệu được đọc thành công, có thể xem vùng bản đồ ngay cả khi chưa có GPS.
3. Kéo bản đồ để di chuyển vùng xem; dùng nút `+` và `−` để đổi mức zoom.
4. Chọn **Địa điểm** để mở danh sách địa điểm trong dữ liệu bản đồ, hoặc chạm trực tiếp lên bản đồ để chọn vị trí.
5. Chờ GPS có tọa độ hợp lệ nằm trong vùng dữ liệu, chọn điểm đến rồi nhấn **Chỉ đường**.
6. Mở tab **Dẫn đường** để xem hướng rẽ, khoảng cách và ETA; tab **Bản đồ** hiển thị đường tuyến.
7. Dùng tab **Đèn** để điều khiển module relay nếu đã đấu nối đúng.

**An toàn khi di chuyển:** Không thao tác cảm ứng hoặc nhìn màn hình trong lúc đang điều khiển xe. Hãy dừng xe ở vị trí an toàn trước khi chọn địa điểm, đổi tuyến hoặc chỉnh thiết lập.

## GPS: kiểm tra và xử lý lỗi

| Hiện tượng | Ý nghĩa / cách kiểm tra |
|---|---|
| `0 byte` hoặc chưa có dữ liệu | Chưa nhận được luồng dữ liệu từ GPS; kiểm tra nguồn mô-đun, GND chung, TX/RX và đúng cấu hình firmware |
| `0 VT`, HDOP `99.9` | Chưa có nghiệm vị trí GPS hợp lệ tại thời điểm hiển thị; thử kiểm tra ở nơi thoáng trời và chờ mô-đun bắt vệ tinh |
| Có dữ liệu NMEA nhưng chưa có tọa độ | Kiểm tra chất lượng bản tin, anten GPS và điều kiện thu tín hiệu |
| GPS có tọa độ nhưng không tạo được tuyến | Kiểm tra vị trí và điểm đến có nằm trong vùng bản đồ 20 km hay không; kiểm tra dữ liệu đường kết nối giữa hai điểm |
| Báo chưa đọc thẻ SD | Kiểm tra thẻ FAT32, thư mục `/navora/`, tên file và việc cắm thẻ đúng khe |
| Bản đồ hiển thị nhưng không có vị trí hiện tại | Bản đồ ngoại tuyến có thể xem độc lập; định vị trực tiếp vẫn cần GPS có fix hợp lệ |

Với firmware Trần Tiên v0.3.1, dùng đúng cấu hình NMEA 9600 baud và chân GPIO14/GPIO21 theo sơ đồ. Với nhánh NavESP, có thể dùng màn hình kiểm tra GPS và chức năng dò lại theo đúng phiên bản firmware đó.

## Tự biên dịch mã nguồn

Mã nguồn firmware nằm trong thư mục `source`. Theo hướng dẫn dự án, có thể dùng PlatformIO:

```bash
cd source
pio run
```

Lần biên dịch đầu tiên cần kết nối Internet để PlatformIO tải thư viện và toolchain. Sau khi đã có firmware và gói bản đồ trên thẻ microSD, việc xem bản đồ và tính tuyến theo gói ngoại tuyến không yêu cầu Wi-Fi.

### Kiểm thử và tái tạo dữ liệu bản đồ

Tài liệu `source/OFFLINE_LAM_DONG.md` mô tả nguồn dữ liệu và cách tạo gói bản đồ. Ví dụ lệnh được ghi trong tài liệu:

```bash
python3 -m pip install osmium
python3 tools/build_offline_map.py vietnam-latest.osm.pbf lam-dong-20km.nvm

g++ -std=c++20 -O2 -Isrc tests/offline_graph_test.cpp src/offline_graph.cpp -o /tmp/navora-graph-test
/tmp/navora-graph-test lam-dong-20km.nvm

pio run
```

Các lệnh tạo bản đồ cần được chạy trong đúng thư mục mã nguồn và cần có file đầu vào `.osm.pbf` tương ứng. File dữ liệu PBF dung lượng lớn không được đính kèm trong repository này.

## Phạm vi bản đồ và giới hạn

- **Khu vực hiện có:** Lâm Đồng, bán kính khoảng 20 km tính từ tâm gói dữ liệu.
- **Tâm bản đồ:** `11°41′10.4″N, 108°20′11.3″E` (`11.68622222, 108.33647222`).
- Cả điểm đầu, điểm đến và phần đường cần tính tuyến phải nằm trong phạm vi dữ liệu và có kết nối trong đồ thị đường.
- Địa điểm chưa được ghi nhận hoặc chưa có tên trong OpenStreetMap có thể không xuất hiện.
- Bản đồ hiện dùng dữ liệu đường, đường mòn, đường sắt, đường viền nước và mảng xanh đã được ghi nhận; không có ảnh vệ tinh hoặc dữ liệu giao thông trực tiếp.
- Repository ban đầu được giới thiệu là dự án GPS cho xe đạp, nhưng tài liệu kỹ thuật của gói bản đồ v0.3.1 mô tả bộ chọn đường dùng hồ sơ xe máy. Vì vậy, chưa nên quảng bá đây là bộ định tuyến đã tối ưu riêng cho xe đạp nếu chưa kiểm thử và điều chỉnh hồ sơ đường.
- Bộ chọn đường trong tài liệu gói bản đồ sử dụng hồ sơ xe máy: loại bỏ cao tốc, lọc một số đường hạn chế và xét đường một chiều khi dữ liệu có hỗ trợ. Một số loại hạn chế theo đoạn đường, theo khung giờ và lối ra vòng xuyến chuyên biệt chưa được xử lý đầy đủ.
- Chỉ dẫn được suy ra từ dữ liệu đường và giao lộ. Luôn ưu tiên biển báo, tình trạng đường và quy định giao thông thực tế.
- Nếu GPS ở ngoài vùng 20 km, thiết bị không thể tính tuyến mới bằng gói bản đồ này.

## Cấu trúc repository

```text
d-n-navora_GPS/
├── firmware/             # Các gói firmware đã biên dịch
├── sd-card/
│   └── navora/            # Dữ liệu bản đồ để chép vào microSD
├── source/                # Mã nguồn và tài liệu kỹ thuật
│   └── OFFLINE_LAM_DONG.md
├── BAT-DAU.md              # Hướng dẫn nạp và sử dụng nhanh
├── README.md               # Trang giới thiệu dự án
└── SHA256SUMS.txt          # Danh sách checksum các file được công bố
```

Cấu trúc trên phản ánh các thư mục và tài liệu chính đang được giới thiệu trong repository; tên hoặc số lượng file trong từng thư mục có thể thay đổi theo phiên bản.

## Nguồn tham khảo và ghi công

- **Dữ liệu bản đồ:** © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), được cung cấp theo giấy phép [Open Database License (ODbL) 1.0](https://opendatacommons.org/licenses/odbl/1-0/).
- **Nguồn trích xuất dữ liệu:** [Geofabrik — Vietnam](https://download.geofabrik.de/asia/vietnam.html). Tài liệu gói bản đồ ghi nhận snapshot dữ liệu ngày `2026-11-18 21:21:02 UTC`.
- **Nền tảng tham khảo cho nhánh NavESP:** [`quangvd917/esp32_nav`](https://github.com/quangvd917/esp32_nav).
- **Gói bản đồ tỉnh và ứng dụng NavESP:** [esp32nav.thomas-vu.net/ban-do.html](https://esp32nav.thomas-vu.net/ban-do.html).
- **Phần cứng:** [Freenove ESP32-S3 Touch 2.8 inch](https://docs.freenove.com/) và tài liệu sơ đồ chân tương ứng.

Khi phân phối lại dữ liệu bản đồ, cần giữ thông tin ghi công và tuân thủ điều khoản ODbL của OpenStreetMap.

---

<p align="center">
  <strong>NAVORA GPS</strong><br />
  <sub>Thiết bị dẫn đường ngoại tuyến trên nền tảng ESP32-S3 · Bản đồ Lâm Đồng thử nghiệm</sub>
</p>
