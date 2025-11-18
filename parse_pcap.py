import pyshark
import json

def parse_pcap(pcap_file):
    cap = pyshark.FileCapture(pcap_file, display_filter="mqtt")
    packets = []

    for pkt in cap:
        try:
            mqtt = pkt.mqtt
            tcp = pkt.tcp

            info = {
                "seq": int(mqtt.msgid) if hasattr(mqtt, "msgid") else None,
                "pub_ts_epoch_ms": float(pkt.sniff_timestamp) * 1000,
                "local_send_ts": float(pkt.sniff_timestamp) * 1000,  # nếu muốn map thêm offset
                "qos": int(mqtt.qos) if hasattr(mqtt, "qos") else None,
                "packet_id": int(mqtt.msgid) if hasattr(mqtt, "msgid") else None,
                "payload_size": len(bytes.fromhex(mqtt.msg_decoded_raw.value.replace(":", "")))
                    if hasattr(mqtt, "msg_decoded_raw") else 0,
                "checksum": tcp.checksum if hasattr(tcp, "checksum") else None,
                "rssi": pkt.radiotap.dbm_antsignal if hasattr(pkt, "radiotap") and hasattr(pkt.radiotap, "dbm_antsignal") else None,
                "tcp_retransmits_observed": int(tcp.analysis_retransmission) if hasattr(tcp, "analysis_retransmission") else 0,
                "conn_event": mqtt.msgtype_str if hasattr(mqtt, "msgtype_str") else None,
            }

            packets.append(info)
        except Exception as e:
            print(f"Skip packet due to error: {e}")

    return packets
if __name__ == "__main__":
    pcap_file = "/Users/phamminhtuan/Desktop/IOT_Project/capture.pcap"
    parsed_data = parse_pcap(pcap_file)
    print(json.dumps(parsed_data, indent=4))