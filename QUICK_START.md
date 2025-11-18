# Quick Start Guide - ESP32 MQTT Logger

## 🚀 Upload và Chạy

```bash
# Build và upload code lên ESP32
pio run -e esp32dev -t upload

# Mở Serial Monitor để xem output
pio device monitor -e esp32dev
```

## 📊 Các trường dữ liệu trong Log

```
seq,pub_ts_epoch_ms,local_send_ts,qos,packet_id,payload_size,checksum,rssi
0,1731484800000,120.450,1,0,45,305419896,-62
```

| Trường | Mô tả |
|--------|-------|
| `seq` | Số thứ tự message (tăng dần từ 0) |
| `pub_ts_epoch_ms` | Thời gian thực (epoch milliseconds) |
| `local_send_ts` | Thời gian ESP32 (giây kể từ boot) |
| `qos` | Quality of Service (0 hoặc 1) |
| `packet_id` | MQTT Packet ID để tracking |
| `payload_size` | Kích thước message (bytes) |
| `checksum` | Checksum để verify data integrity |
| `rssi` | Cường độ tín hiệu WiFi (dBm) |

## ⌨️ Lệnh Serial

Khi Serial Monitor đang chạy, gõ:

- **`r`** - Đọc toàn bộ file log
- **`d`** - Xóa log và reset counter
- **`s`** - Xem thống kê (số messages, RSSI, size)
- **`h`** - Hiển thị trợ giúp

## 📁 File Log

- **Vị trí**: `/mqtt_log.csv` trên LittleFS
- **Format**: CSV (dễ import vào Excel/Python)
- **Auto-rotate**: Cần implement nếu file quá lớn

## 🔧 Cấu hình WiFi/MQTT

Sửa trong `src/main.cpp`:

```cpp
const char* ssid = "TEN_WIFI";
const char* password = "MAT_KHAU";
const char* mqtt_server = "broker.hivemq.cloud";
const char* mqtt_user = "username";
const char* mqtt_pass = "password";
```

## 📈 Ví dụ sử dụng

### Xem log realtime
```
=== ESP32 MQTT Logger ===
Khởi tạo LittleFS...
LittleFS đã sẵn sàng
Kết nối tới WiFi: MQTT server
WiFi đã kết nối!
Đã đồng bộ thời gian!

LOG: 0,1731484800000,5.123,1,0,45,305419896,-62
✓ Publish thành công

LOG: 1,1731484805000,10.234,1,1,46,305419897,-61
✓ Publish thành công
```

### Đọc log file (gõ 'r')
```
r
=== MQTT LOG FILE ===
seq,pub_ts_epoch_ms,local_send_ts,qos,packet_id,payload_size,checksum,rssi
0,1731484800000,5.123,1,0,45,305419896,-62
1,1731484805000,10.234,1,1,46,305419897,-61
2,1731484810000,15.345,1,2,47,305419898,-63
=== END LOG ===
```

### Xem thống kê (gõ 's')
```
s
=== THỐNG KÊ ===
Tổng số messages đã gửi: 120
RSSI hiện tại: -58 dBm
Kích thước file log: 3456 bytes
=================
```

## 🐛 Troubleshooting

### Không kết nối được WiFi
- Kiểm tra SSID và password
- Đảm bảo WiFi trong tầm

### Không kết nối được MQTT
- Kiểm tra broker address
- Verify username/password
- Test với MQTT client khác (MQTT Explorer)

### File log không ghi
- Kiểm tra LittleFS initialization
- Thử format: `LittleFS.format()`
- Kiểm tra dung lượng flash

### Thời gian không đúng
- Cần internet để sync NTP
- Đợi vài giây sau khi WiFi connect
- Thử đổi NTP server

## 💡 Tips

1. **Tăng tốc độ publish**: Giảm interval từ 5000ms xuống 1000ms
2. **Test QoS khác nhau**: Sửa tham số trong `publishWithLogging()`
3. **Thay đổi payload size**: Tạo message dài hơn để test throughput
4. **Monitor RSSI**: Di chuyển ESP32 xa/gần router để xem impact

## 📦 Dependencies

- PubSubClient: MQTT client library
- LittleFS: File system cho ESP32
- WiFiClientSecure: SSL/TLS support
- time.h: NTP time sync

Tất cả đã được config trong `platformio.ini` và sẽ tự động download khi build.
