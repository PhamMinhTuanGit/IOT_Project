# Hướng dẫn Phát hiện Packet Loss

## 📦 Format Payload Mới

Code đã được sửa để gửi payload đơn giản hơn:

```
packet 0
packet 1
packet 2
packet 3
...
```

Dễ đọc, dễ debug, và dễ verify trên MQTT broker.

## 🔍 Cách Phát hiện Packet Mất

### Phương pháp 1: Dùng lệnh Serial `p`

Khi Serial Monitor đang chạy, gõ **`p`** hoặc **`P`**:

```
p

=== PHÁT HIỆN PACKET MẤT ===
⚠️  Phát hiện mất packet từ 5 đến 7
⚠️  Phát hiện mất packet từ 12 đến 12
⚠️  Phát hiện mất packet từ 20 đến 22

--- Tóm tắt ---
Tổng packets đã log: 47
Packets bị mất: 6
Tỷ lệ mất: 11.32%
===============================
```

### Phương pháp 2: Kiểm tra trực tiếp trên Serial

Mỗi lần publish, Serial sẽ hiển thị:
```
LOG: 0,1731484800000,5.123,1,0,9,1234567,-62
✓ Publish thành công

LOG: 1,1731484805000,10.234,1,1,9,1234568,-61
✓ Publish thành công

LOG: 2,1731484810000,15.345,1,2,9,1234569,-63
✓ Publish thành công
```

Nếu thấy seq nhảy cóc (ví dụ từ 2 → 5), có nghĩa là mất packet 3 và 4.

### Phương pháp 3: Phân tích File Log

Đọc file log với lệnh `r` hoặc download về máy:

```csv
seq,pub_ts_epoch_ms,local_send_ts,qos,packet_id,payload_size,checksum,rssi
0,1731484800000,5.123,1,0,9,1234567,-62
1,1731484805000,10.234,1,1,9,1234568,-61
2,1731484810000,15.345,1,2,9,1234569,-63
5,1731484825000,30.456,1,5,9,1234572,-60  ← Mất packet 3,4
```

## 🐍 Script Python để Phân tích

Tạo file `analyze_log.py`:

```python
#!/usr/bin/env python3
import sys

def analyze_packet_loss(filename):
    with open(filename, 'r') as f:
        # Skip header
        next(f)
        
        prev_seq = None
        missing_packets = []
        total = 0
        
        for line in f:
            if line.strip():
                seq = int(line.split(',')[0])
                
                if prev_seq is not None:
                    # Check for gap
                    if seq != prev_seq + 1:
                        for i in range(prev_seq + 1, seq):
                            missing_packets.append(i)
                            print(f"⚠️  Missing packet {i}")
                
                prev_seq = seq
                total += 1
        
        print(f"\n--- Summary ---")
        print(f"Total packets logged: {total}")
        print(f"Missing packets: {len(missing_packets)}")
        if total > 0:
            loss_rate = (len(missing_packets) * 100.0) / (total + len(missing_packets))
            print(f"Loss rate: {loss_rate:.2f}%")
        
        if missing_packets:
            print(f"\nMissing packet IDs: {missing_packets}")

if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("Usage: python3 analyze_log.py mqtt_log.csv")
        sys.exit(1)
    
    analyze_packet_loss(sys.argv[1])
```

Chạy:
```bash
python3 analyze_log.py mqtt_log.csv
```

## 📊 Hiểu Kết quả

### Seq Number
- Tăng dần liên tục: `0, 1, 2, 3, 4...` → **Không mất packet** ✅
- Có khoảng trống: `0, 1, 2, 5, 6...` → **Mất packet 3, 4** ⚠️

### Tỷ lệ mất
- **0-1%**: Tốt, bình thường cho mạng WiFi
- **1-5%**: Chấp nhận được, có thể do nhiễu
- **5-10%**: Kém, cần kiểm tra signal/router
- **>10%**: Rất kém, cần khắc phục

### RSSI Correlation
So sánh RSSI khi có packet loss:
- RSSI tốt (-30 đến -50 dBm) vẫn mất → Lỗi broker/network
- RSSI yếu (-70 đến -90 dBm) mất nhiều → Lỗi WiFi signal

## 🔧 Debug Packet Loss

### Nguyên nhân thường gặp:

1. **Signal yếu**
   - Giải pháp: Di chuyển ESP32 gần router hơn
   - Check: RSSI trong log phải > -70 dBm

2. **Broker quá tải**
   - Giải pháp: Giảm tần suất publish (5s → 10s)
   - Check: Thử broker khác

3. **QoS không phù hợp**
   - QoS 0: Fast nhưng có thể mất
   - QoS 1: Chậm hơn nhưng đảm bảo delivery
   - Test: Thử đổi QoS trong code

4. **Buffer overflow**
   - Giải pháp: Tăng buffer size trong PubSubClient
   - Check: Log có message "Publish thất bại"

### Test scenarios:

```bash
# 1. Baseline - mạng tốt
- Để ESP32 gần router
- Gõ 'd' để reset log
- Đợi 5-10 phút
- Gõ 'p' để check loss rate

# 2. Stress test - signal yếu  
- Di chuyển ESP32 xa router
- Monitor RSSI changes
- Check loss correlation

# 3. High frequency test
- Sửa interval từ 5000ms → 1000ms
- Xem broker có xử lý kịp không
```

## 💡 Tips

1. **Reset counter khi test mới**: Gõ `d` để xóa log cũ
2. **Monitor realtime**: Mở Serial để thấy ngay khi mất packet
3. **Long-term test**: Chạy overnight để test stability
4. **Compare scenarios**: So sánh loss rate giữa QoS 0 vs QoS 1

## 🎯 Expected Results

Mạng tốt, QoS 1, 5s interval:
- Loss rate: 0-1%
- RSSI: -40 đến -60 dBm
- Không có gap trong seq

Nếu kết quả khác → cần debug!
