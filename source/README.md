# Trần Tiên — Bản đồ offline

Firmware Arduino/PlatformIO độc lập cho **ES3C28P 2.8 inch ESP32-S3**. Màn hình cảm ứng
có bốn tab Dẫn đường / Bản đồ / Vệ tinh / Đèn. Tên **Trần Tiên** hiện ở màn hình khởi động, thanh đầu màn hình và tab Vệ tinh. Giao diện và tên tuyến/tên đường dùng font Noto Sans hỗ trợ tiếng Việt.

## Bản đồ offline Lâm Đồng 20 km

Từ v0.3.0, gói Lâm Đồng hỗ trợ nền vector trên SD, kéo/zoom, chọn địa điểm
và tính tuyến xe máy trực tiếp trên board. Xem [cài đặt gói Lâm Đồng](OFFLINE_LAM_DONG.md).
Các mục dưới đây mô tả luồng GPS và nhập CSV/GPX, vẫn dùng được độc lập.

## 1. Đấu GPS và relay đèn

| Khối | Chân ES3C28P |
| --- | --- |
| GPS TX → ESP32 RX | **GPIO14** |
| GPS RX ← ESP32 TX | **GPIO21** |
| GPS GND | GND chung |
| GPS VCC | Theo nhãn module; tín hiệu UART phải tương thích 3,3 V |
| Relay IN | **IO2 (GPIO2)**, cùng đầu cắm `IO` với IO14/IO21 |
| Relay GND | GND chung |
| Relay VCC | Nguồn theo thông số module; ngõ `IN` phải tương thích logic 3,3 V |
| ILI9341 | SCK 12, MOSI 11, MISO 13, CS 10, DC 46, BL 45 |
| FT6336G | SDA 16, SCL 15, RST 18, INT 17 |
| microSD SDIO 1-bit | CLK 38, CMD 40, D0 39 |

GPS dùng NMEA qua Serial1, mặc định 9600 baud. GPIO14/21 là SCK/CS của header
SPI mở rộng ở firmware Bruce; không dùng chung với thiết bị SPI ngoài.
Sơ đồ đầu cắm: [Freenove FNK0104B](https://docs.freenove.com/projects/fnk0104/en/latest/_images/Preface02.png).

Trong tab **Đèn**, chạm **Bật đèn** để đưa IO2 xuống LOW, hoặc **Tắt đèn** để đưa IO2
lên HIGH. Firmware dành cho module relay kích LOW. Board đặt đèn về Tắt khi khởi động,
không lưu trạng thái qua lần khởi động lại. Đổi tab không làm đổi trạng thái relay.
Màn hình hiển thị trạng thái lệnh, không đo trạng thái thực tế của bóng đèn.
Không cấp 5 V vào IO2 hoặc cấp nguồn cho tải trực tiếp từ GPIO.

## 2. Tạo file tuyến

**Thử ngay:** chép thư mục `data/navora/` vào gốc thẻ microSD FAT32. File
`navora/active.csv` đi kèm là dữ liệu minh họa giao diện, không phải tuyến đã kiểm chứng.

**Đổi sang tuyến của bạn:** xuất GPX từ dịch vụ lập tuyến, ví dụ [BRouter-Web](https://brouter.de/brouter-web/) → Export → GPX. Chọn hồ sơ phù hợp với phương tiện. Chạy trên máy tính
trong thư mục dự án bằng Python 3.10+, không cần cài thêm thư viện:

```bash
# File đã tải về máy
python3 tools/prepare_route.py "tuyen-di.gpx" --name "Đường về nhà" -o active.csv

# Hoặc tải và chuyển luôn từ URL thực sự trỏ vào nội dung GPX/CSV
python3 tools/prepare_route.py "https://example.com/tuyen-di.gpx" -o active.csv
```

URL trên là ví dụ; thay bằng link tải của bạn. Link chia sẻ Google Maps, trang
yêu cầu đăng nhập hoặc tải trang HTML không phải file GPX/CSV. CSV đã đúng
định dạng CSV của thiết bị có thể chép thẳng vào thẻ. Công cụ kiểm tra tọa độ và chuẩn hóa
chữ tiếng Việt sang UTF-8 NFC; mặc định không ghi đè file đã có.

Chép `active.csv` vào **`/navora/active.csv`** trên thẻ, cắm thẻ, khởi động lại
board. Khi GPS chưa fix, màn hình Dẫn đường sẽ hiện tên tuyến nếu đã nạp.
Serial 115200 cho biết file bị thiếu, sai định dạng hay đã nạp bao nhiêu điểm.
Wi-Fi chỉ cần trên máy tải file; ESP32 không tự tải qua Internet ở bản này.

- **GPX:** nhận 1 route hoặc 1 track có 1 đoạn liên tục; tối đa 512 điểm sau
  rút gọn. GPX hiện dùng để **bám vệt**, không tự suy ra lệnh rẽ.
- **CSV tuyến:** dùng khi muốn chỉ định từng hướng rẽ; dấu thập phân dùng dấu
  chấm. Có thể chép thẳng CSV vào thẻ sau khi chuyển mã sang UTF-8 NFC.

```csv
name=Tuyến đi làm
10.7768890,106.7008060,straight,Đường Lê Thánh Tôn
10.7781200,106.6993000,left,Đường Nam Kỳ Khởi Nghĩa
10.7802000,106.6979000,arrive,Điểm đến
```

Hướng hợp lệ: `straight`, `left`, `right`, `slight_left`, `slight_right`, `uturn`,
`arrive`, `track`. Nếu không cài gói bản đồ, tab Bản đồ chỉ hiển thị vệt tuyến. Không đọc
gói `.pak` của NavESP.

## 3. Build và nạp

```bash
cd source
pio run
pio device monitor -b 115200
```

File `tran-tien-map-es3c28p-full-v0.3.1.bin` trong `../firmware/` nạp ở `0x0`.
File app-only nạp ở `0x10000` nếu phân vùng trên board đã khớp firmware bản đồ.
Chép file tuyến riêng vào thẻ SD, không nhúng tuyến vào bin.

## BLE (tùy chọn)

Thiết bị quảng bá tên `Trần Tiên` khi quét BLE chủ động; UUID và thư mục SD không đổi.

- Service: `7f510001-1b15-4b55-9c5b-8f742a4da901`
- RX write: `7f510002-1b15-4b55-9c5b-8f742a4da901`

Gửi từng dòng UTF-8 (tùy MTU đã đàm phán, không quá 191 byte):

```text
BEGIN
NAME|Tuyến về nhà
P|10.776889|106.700806|straight|Lê Thánh Tôn
P|10.778120|106.699300|left|Nam Kỳ Khởi Nghĩa
P|10.780200|106.697900|arrive|Nhà
END
```

`END` kích hoạt tuyến và lưu xuống thẻ nếu SD sẵn sàng.

## Phông chữ và kiểm thử

Dữ liệu glyph nhúng tạo từ [Noto Sans](https://github.com/google/fonts/tree/cc5661d43cd4f9aad5567033a8e15ca28dc35c86/ofl/notosans)
theo [SIL Open Font License](licenses/NotoSans-OFL.txt). Header đã được tạo sẵn;
nếu sửa font, chạy `python3 tools/generate_font.py NotoSans.ttf src/vietnamese_font_data.h`
với Pillow 12.0.0 và file Noto Sans variable từ nguồn trên.

```bash
python3 -m unittest discover -s tools -v
```
