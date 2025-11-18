#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <LittleFS.h>
#include <time.h>

// Thông tin WiFi của bạn
const char* ssid = "MQTT server";
const char* password = "Minhtuan1!";

// Thông tin HiveMQ
const char* mqtt_server = "ad8b32e7d96849de8d06aeaf87083a73.s1.eu.hivemq.cloud";
const int mqtt_port = 8883;
const char* mqtt_user = "esp32";
const char* mqtt_pass = "Minhtuan1!";

// NTP Server để đồng bộ thời gian
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 7 * 3600; // GMT+7 for Vietnam
const int daylightOffset_sec = 0;

WiFiClientSecure espClient;
PubSubClient client(espClient);

// Log file configuration
const char* LOG_FILE = "/esp32_pub.csv";

// Cấu trúc dữ liệu log
struct MQTTLogEntry {
  uint32_t seq;              // Số thứ tự tăng dần
  uint64_t pub_ts_epoch_ms;  // Timestamp epoch milliseconds
  float local_send_ts;       // Timestamp local ESP32 (millis())
  uint8_t qos;               // QoS level
  uint16_t packet_id;        // MQTT packet ID
  uint16_t payload_size;     // Kích thước payload
  uint32_t checksum;         // Checksum của payload
  int rssi;                  // Signal strength
};

// Biến toàn cục
uint32_t message_seq = 1;        // Bắt đầu từ 1
uint32_t packet_id_counter = 1;  // packet_id trong payload, bắt đầu từ 1

// Forward declarations
void callback(char* topic, byte* payload, unsigned int length);
void initFileSystem();
void writeLogHeader();
void logMQTTPublish(const MQTTLogEntry& entry);
uint32_t calculateChecksum(const char* data, size_t len);
uint64_t getEpochMillis();
void handleSerialCommands();
void publishWithLogging(const char* topic, uint32_t packet_id, uint8_t qos);

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Kết nối tới WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi đã kết nối!");
  Serial.println("IP: ");
  Serial.println(WiFi.localIP());
  
  // Đồng bộ thời gian với NTP server
  Serial.println("Đang đồng bộ thời gian...");
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  
  struct tm timeinfo;
  if (getLocalTime(&timeinfo)) {
    Serial.println("Đã đồng bộ thời gian thành công!");
    Serial.println(&timeinfo, "%A, %B %d %Y %H:%M:%S");
  } else {
    Serial.println("Không thể đồng bộ thời gian");
  }
}

void initFileSystem() {
  Serial.println("Khởi tạo LittleFS...");
  if (!LittleFS.begin(true)) {
    Serial.println("Lỗi khởi tạo LittleFS!");
    return;
  }
  Serial.println("LittleFS đã sẵn sàng");
  
  // Kiểm tra xem file log đã tồn tại chưa
  if (!LittleFS.exists(LOG_FILE)) {
    Serial.println("Tạo file log mới...");
    writeLogHeader();
  } else {
    Serial.println("File log đã tồn tại");
  }
}

void writeLogHeader() {
  File file = LittleFS.open(LOG_FILE, "w");
  if (!file) {
    Serial.println("Lỗi tạo file log!");
    return;
  }
  
  // Ghi header CSV
  file.println("seq,pub_ts_epoch_ms,local_send_ts,qos,packet_id,payload_size,checksum,rssi");
  file.close();
  Serial.println("Đã tạo header file log");
}

void logMQTTPublish(const MQTTLogEntry& entry) {
  File file = LittleFS.open(LOG_FILE, "a");
  if (!file) {
    Serial.println("Lỗi mở file log!");
    return;
  }
  
  // Ghi dữ liệu theo format CSV
  char logLine[200];
  snprintf(logLine, sizeof(logLine), 
           "%lu,%llu,%.3f,%d,%d,%d,%lu,%d",
           entry.seq,
           entry.pub_ts_epoch_ms,
           entry.local_send_ts,
           entry.qos,
           entry.packet_id,
           entry.payload_size,
           entry.checksum,
           entry.rssi);
  
  file.println(logLine);
  file.close();
  
  // In ra serial để debug
  Serial.print("LOG: ");
  Serial.println(logLine);
}

uint32_t calculateChecksum(const char* data, size_t len) {
  uint32_t checksum = 0;
  for (size_t i = 0; i < len; i++) {
    checksum += (uint8_t)data[i];
    checksum = (checksum << 1) | (checksum >> 31); // Rotate left
  }
  return checksum;
}

uint64_t getEpochMillis() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return (uint64_t)(tv.tv_sec) * 1000ULL + (uint64_t)(tv.tv_usec) / 1000ULL;
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Đang kết nối tới MQTT...");
    if (client.connect("ESP32Client", mqtt_user, mqtt_pass)) {
      Serial.println("Đã kết nối!");
      client.subscribe("esp32/test");
    } else {
      Serial.print("Lỗi, mã lỗi: ");
      Serial.print(client.state());
      delay(5000);
    }
  }
}

void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Tin nhắn nhận được từ topic: ");
  Serial.println(topic);
  for (int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=== ESP32 MQTT Logger ===");
  
  // Khởi tạo file system
  initFileSystem();
  
  // Kết nối WiFi
  setup_wifi();

  // Bỏ kiểm tra chứng chỉ để dễ test
  espClient.setInsecure();

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
  
  Serial.println("Thiết lập hoàn tất!");
  Serial.println("\n=== LỆNH ĐIỀU KHIỂN ===");
  Serial.println("r/R - Đọc toàn bộ log file");
  Serial.println("e/E - Xuất CSV (copy/paste vào file)");
  Serial.println("d/D - Xóa log file và reset");
  Serial.println("s/S - Hiển thị thống kê");
  Serial.println("p/P - Phát hiện packet mất");
  Serial.println("h/H - Hiển thị trợ giúp");
  Serial.println("========================\n");
}

void publishWithLogging(const char* topic, uint32_t packet_id, uint8_t qos) {
  // Tạo payload đơn giản chỉ chứa packet_id
  char payload[32];
  snprintf(payload, sizeof(payload), "%lu", packet_id);
  
  // Đo RSSI ngay trước khi publish
  int rssi = WiFi.RSSI();
  
  // Lấy timestamp ngay trước khi gửi
  uint64_t pub_ts_epoch_ms = getEpochMillis();
  unsigned long local_send_ts_micros = micros(); // Độ phân giải cao
  
  // Tính checksum của payload
  uint32_t checksum = calculateChecksum(payload, strlen(payload));
  uint16_t payload_size = strlen(payload);
  
  // THỰC HIỆN PUBLISH
  bool success = false;
  if (qos == 0) {
    success = client.publish(topic, payload);
  } else if (qos == 1) {
    success = client.publish(topic, payload, false); // QoS 1
  }
  
  // SAU KHI GỬI - Ghi log các tham số
  MQTTLogEntry logEntry;
  logEntry.seq = message_seq;
  logEntry.pub_ts_epoch_ms = pub_ts_epoch_ms;
  logEntry.local_send_ts = local_send_ts_micros / 1000000.0; // Convert to seconds với độ chính xác cao
  logEntry.qos = qos;
  logEntry.packet_id = packet_id;
  logEntry.payload_size = payload_size;
  logEntry.checksum = checksum;
  logEntry.rssi = rssi;
  
  // Ghi vào file log
  logMQTTPublish(logEntry);
  
  // Hiển thị kết quả
  if (success) {
    Serial.print("✓ Sent packet_id=");
    Serial.print(packet_id);
    Serial.print(" seq=");
    Serial.print(message_seq);
    Serial.print(" rssi=");
    Serial.println(rssi);
  } else {
    Serial.print("✗ FAILED packet_id=");
    Serial.println(packet_id);
  }
  
  // Tăng seq cho lần publish tiếp theo
  message_seq++;
}

void handleSerialCommands() {
  if (Serial.available()) {
    char cmd = Serial.read();
    
    if (cmd == 'r' || cmd == 'R') {
      // Đọc và hiển thị log file
      Serial.println("\n=== MQTT LOG FILE ===");
      File file = LittleFS.open(LOG_FILE, "r");
      if (file) {
        while (file.available()) {
          Serial.println(file.readStringUntil('\n'));
        }
        file.close();
        Serial.println("=== END LOG ===\n");
      } else {
        Serial.println("Lỗi: Không thể mở file log!");
      }
    }
    else if (cmd == 'e' || cmd == 'E') {
      // XUẤT FILE CSV - Chỉ in nội dung CSV, không có header/footer
      File file = LittleFS.open(LOG_FILE, "r");
      if (file) {
        // In trực tiếp nội dung file, không có thêm text nào
        while (file.available()) {
          Serial.print(file.readStringUntil('\n'));
          if (file.available()) {
            Serial.println(); // Xuống dòng nếu chưa hết file
          }
        }
        file.close();
      } else {
        Serial.println("ERROR: Cannot open log file!");
      }
    }
    else if (cmd == 'd' || cmd == 'D') {
      // Xóa log file và tạo lại
      LittleFS.remove(LOG_FILE);
      writeLogHeader();
      message_seq = 1;
      packet_id_counter = 1;
      Serial.println("✓ Log đã được xóa và reset!");
    }
    else if (cmd == 's' || cmd == 'S') {
      // Hiển thị thống kê
      Serial.println("\n=== THỐNG KÊ ===");
      Serial.print("Seq hiện tại: ");
      Serial.println(message_seq);
      Serial.print("Packet_id tiếp theo: ");
      Serial.println(packet_id_counter);
      Serial.print("RSSI hiện tại: ");
      Serial.print(WiFi.RSSI());
      Serial.println(" dBm");
      
      // Kiểm tra kích thước file
      File file = LittleFS.open(LOG_FILE, "r");
      if (file) {
        Serial.print("Kích thước file log: ");
        Serial.print(file.size());
        Serial.println(" bytes");
        file.close();
      }
      Serial.println("=================\n");
    }
    else if (cmd == 'p' || cmd == 'P') {
      // Phát hiện packet loss
      Serial.println("\n=== PHÁT HIỆN PACKET MẤT ===");
      File file = LittleFS.open(LOG_FILE, "r");
      if (!file) {
        Serial.println("Lỗi: Không thể mở file log!");
        return;
      }
      
      // Bỏ qua header
      file.readStringUntil('\n');
      
      uint32_t prev_seq = 0;
      uint32_t total_packets = 0;
      uint32_t missing_count = 0;
      bool first = true;
      
      while (file.available()) {
        String line = file.readStringUntil('\n');
        if (line.length() > 0) {
          // Parse seq number (first column)
          int firstComma = line.indexOf(',');
          if (firstComma > 0) {
            uint32_t seq = line.substring(0, firstComma).toInt();
            
            if (!first) {
              // Kiểm tra xem có packet nào bị mất không
              if (seq != prev_seq + 1) {
                Serial.print("⚠️  Phát hiện mất packet từ ");
                Serial.print(prev_seq + 1);
                Serial.print(" đến ");
                Serial.println(seq - 1);
                missing_count += (seq - prev_seq - 1);
              }
            }
            
            prev_seq = seq;
            total_packets++;
            first = false;
          }
        }
      }
      file.close();
      
      Serial.println("\n--- Tóm tắt ---");
      Serial.print("Tổng packets đã log: ");
      Serial.println(total_packets);
      Serial.print("Packets bị mất: ");
      Serial.println(missing_count);
      if (total_packets > 0) {
        float loss_rate = (missing_count * 100.0) / (total_packets + missing_count);
        Serial.print("Tỷ lệ mất: ");
        Serial.print(loss_rate, 2);
        Serial.println("%");
      }
      Serial.println("===============================\n");
    }
    else if (cmd == 'h' || cmd == 'H') {
      // Hiển thị help
      Serial.println("\n=== LỆNH ĐIỀU KHIỂN ===");
      Serial.println("r/R - Đọc toàn bộ log file");
      Serial.println("e/E - Xuất CSV (copy/paste vào file)");
      Serial.println("d/D - Xóa log file và reset");
      Serial.println("s/S - Hiển thị thống kê");
      Serial.println("p/P - Phát hiện packet mất");
      Serial.println("h/H - Hiển thị trợ giúp này");
      Serial.println("========================\n");
    }
  }
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();
  
  // Xử lý lệnh từ Serial
  handleSerialCommands();

  // Gửi tin nhắn test mỗi 5 giây
  static unsigned long lastMsg = 0;
  if (millis() - lastMsg > 5000) {
    lastMsg = millis();
    
    // Gửi với packet_id tăng dần (bắt đầu từ 1)
    // Payload chỉ chứa packet_id
    publishWithLogging("esp32/test", packet_id_counter, 1);
    
    // Tăng packet_id cho lần gửi tiếp theo
    packet_id_counter++;
  }
}
