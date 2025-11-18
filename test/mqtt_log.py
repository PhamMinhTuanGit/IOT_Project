import paho.mqtt.client as mqtt
import time
import csv
import os
import ssl

# =======================
# Cấu hình broker TLS
# =======================
BROKER = "ad8b32e7d96849de8d06aeaf87083a73.s1.eu.hivemq.cloud"  # hoặc broker của bạn
PORT = 8883                  # TLS port
TOPIC = "esp32/test"
CSV_FILE = "mqtt_log.csv"
CLIENT_ID = "mqtt_tls_logger"  # tuỳ chọn client id
USERNAME = "esp32"                # nếu broker yêu cầu auth
PASSWORD = "Minhtuan1!"                # nếu broker yêu cầu auth

# =======================
# Tạo file CSV nếu chưa tồn tại
# =======================
file_exists = os.path.isfile(CSV_FILE)
csv_file = open(CSV_FILE, mode='a', newline='', encoding='utf-8')
csv_writer = csv.DictWriter(csv_file, fieldnames=[
    "packet_id", "sub_ts_epoch_ms", "payload_size", "topic", "payload", "qos", "retained"
])
if not file_exists:
    csv_writer.writeheader()

# =======================
# Callback khi kết nối broker thành công
# =======================
def on_connect(client, userdata, flags, rc):
    if rc == 0:
        print("Connected to broker via TLS!")
        client.subscribe(TOPIC, qos=1)  # QoS 1, tuỳ chỉnh nếu muốn 0 hoặc 2
    else:
        print("Failed to connect, return code", rc)

# =======================
# Callback khi nhận message
# =======================
def on_message(client, userdata, msg):
    recv_time = int(time.time() * 1000)  # timestamp nhận message (ms)
    payload_size = len(msg.payload)
    packet_id = getattr(msg, "mid", None)
    
    log_entry = {
        "packet_id": packet_id,
        "sub_ts_epoch_ms": recv_time,
        "payload_size": payload_size,
        "topic": msg.topic,
        "payload": msg.payload.decode('utf-8', errors='ignore'),
        "qos": msg.qos,
        "retained": msg.retain
    }
    
    csv_writer.writerow(log_entry)
    csv_file.flush()  # ghi ngay vào file
    print(f"Logged message: {log_entry}")

# =======================
# Tạo client và bật TLS
# =======================
client = mqtt.Client(client_id=CLIENT_ID)
if USERNAME and PASSWORD:
    client.username_pw_set(USERNAME, PASSWORD)

client.tls_set(ca_certs=None, certfile=None, keyfile=None,
               cert_reqs=ssl.CERT_REQUIRED,
               tls_version=ssl.PROTOCOL_TLS_CLIENT,
               ciphers=None)

client.on_connect = on_connect
client.on_message = on_message

client.connect(BROKER, PORT, keepalive=60)

# =======================
# Vòng lặp chính
# =======================
try:
    client.loop_forever()
except KeyboardInterrupt:
    print("Exiting...")
    csv_file.close()
    client.disconnect()
