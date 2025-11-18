# ESP32 MQTT Logger

Code này ghi log chi tiết cho mỗi lần publish MQTT message lên ESP32, lưu vào file CSV trên LittleFS.

## Tính năng

Code tự động ghi log mỗi lần publish MQTT message với các thông tin:

| Trường | Kiểu | Mô tả |
|--------|------|-------|
| `seq` | uint32_t | Số thứ tự tăng dần cho mỗi PUBLISH để map gửi/nhận và phát hiện thiếu hoặc trùng |
| `pub_ts_epoch_ms` | uint64_t | Thời điểm publisher gắn vào payload khi bắt đầu gửi (epoch milliseconds) |
| `local_send_ts` | float | Timestamp nội bộ trên ESP32 (millis()/1000) khi gọi publish |
| `qos` | uint8_t | QoS của message để phân tích hành vi retransmit và delivery |
| `packet_id` | uint16_t | Packet Identifier MQTT cho QoS1/2 để map PUB/PUBACK |
| `payload_size` | uint16_t | Kích thước payload bytes gửi để tính throughput |
| `checksum` | uint32_t | Checksum đơn giản của payload để kiểm tra corruption |
| `rssi` | int | RSSI đo ngay trước khi publish để correlate chất lượng radio |

## Cấu hình

### WiFi và MQTT
Chỉnh sửa các thông tin trong `src/main.cpp`:

```cpp
const char* ssid = "TEN_WIFI_CUA_BAN";
const char* password = "MAT_KHAU_WIFI";

const char* mqtt_server = "broker.hivemq.cloud";
const int mqtt_port = 8883;
const char* mqtt_user = "username";
const char* mqtt_pass = "password";
```

### File Log
File log được lưu tại: `/mqtt_log.csv` trên LittleFS của ESP32

## Cách sử dụng

### 1. Upload code
```bash
pio run -e esp32dev -t upload
```

### 2. Theo dõi Serial Monitor
```bash
pio device monitor -e esp32dev
```

### 3. Xem log trên Serial
Mỗi lần publish, bạn sẽ thấy log hiển thị trên serial:
```
LOG: 0,1731484800000,120.450,1,0,45,305419896,-62
LOG: 1,1731484805000,125.450,1,1,45,305419897,-61
```

### 4. Đọc file log từ ESP32

Để đọc file log, bạn có thể:

**Cách 1: Thêm Serial Command**
Thêm code này vào `loop()` để đọc file qua serial:

```cpp
if (Serial.available()) {
  char cmd = Serial.read();
  if (cmd == 'r') {  // Nhấn 'r' để đọc log
    File file = LittleFS.open(LOG_FILE, "r");
    if (file) {
      Serial.println("\n=== MQTT LOG ===");
      while (file.available()) {
        Serial.println(file.readStringUntil('\n'));
      }
      file.close();
      Serial.println("=== END LOG ===\n");
    }
  } else if (cmd == 'd') {  // Nhấn 'd' để xóa log
    LittleFS.remove(LOG_FILE);
    writeLogHeader();
    Serial.println("Log đã được xóa!");
  }
}
```

**Cách 2: Upload qua HTTP Server**
Hoặc thêm web server để download file (cần cài thêm `ESPAsyncWebServer`).

## Format File CSV

File `mqtt_log.csv` có format:

```csv
seq,pub_ts_epoch_ms,local_send_ts,qos,packet_id,payload_size,checksum,rssi
0,1731484800000,120.450,1,0,45,305419896,-62
1,1731484805000,125.450,1,1,45,305419897,-61
2,1731484810000,130.450,1,2,45,305419898,-63
```

## Phân tích Log

Bạn có thể import file CSV vào Excel, Python pandas, hoặc bất kỳ công cụ phân tích nào để:

1. **Đếm số message thành công/thất bại**
2. **Tính throughput** từ payload_size và timestamp
3. **Phát hiện message bị mất** từ seq number
4. **Correlate với RSSI** để xem ảnh hưởng của signal strength
5. **Verify data integrity** với checksum

## Ví dụ phân tích với Python

```python
import pandas as pd

# Đọc file log
df = pd.read_csv('mqtt_log.csv')

# Tính throughput
df['time_diff'] = df['pub_ts_epoch_ms'].diff() / 1000  # seconds
df['throughput_bps'] = df['payload_size'] * 8 / df['time_diff']

# Phát hiện message bị mất
missing = []
for i in range(1, len(df)):
    if df.iloc[i]['seq'] != df.iloc[i-1]['seq'] + 1:
        missing.append(df.iloc[i-1]['seq'] + 1)
print(f"Missing sequences: {missing}")

# Correlation RSSI vs delivery
print(df.groupby('qos')[['rssi']].describe())
```

## Troubleshooting

### LittleFS không khởi tạo được
- Kiểm tra partition table có hỗ trợ SPIFFS/LittleFS không
- Thử format: `LittleFS.format()`

### File log quá lớn
- Thêm logic rotate log khi file > 100KB
- Hoặc xóa định kỳ bằng command 'd'

### Thời gian không đúng
- Kiểm tra kết nối internet để sync NTP
- Đổi NTP server nếu `pool.ntp.org` bị chặn

## License
MIT
