"""
Subscriber MQTT -> SQLite
- Asculta topic: iot/statie-meteo-inteligenta/+/telemetry
- Parseaza JSON si insereaza in SQLite

Rulare:
  pip install paho-mqtt
  python subscriber.py
"""

import json
import sqlite3
from datetime import datetime
import paho.mqtt.client as mqtt

MQTT_HOST = "broker.hivemq.com"
MQTT_PORT = 1883

TOPIC = "iot/statie-meteo-inteligenta/+/telemetry"

DB_PATH = "meteo.db"

CREATE_SQL = """
CREATE TABLE IF NOT EXISTS measurements (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  device_id TEXT NOT NULL,
  ts_utc TEXT NOT NULL,
  ts_ms INTEGER,
  temp_c REAL,
  hum_pct REAL,
  press_hpa REAL,
  alt_m REAL
);
"""

def init_db():
  con = sqlite3.connect(DB_PATH)
  cur = con.cursor()
  cur.execute(CREATE_SQL)
  con.commit()
  return con

def on_connect(client, userdata, flags, rc, properties=None):
  print("MQTT connected rc=", rc)
  client.subscribe(TOPIC, qos=1)

def on_message(client, userdata, msg):
  try:
    payload = msg.payload.decode("utf-8")
    data = json.loads(payload)
  except Exception as e:
    print("Bad message:", e, msg.payload)
    return

  device_id = data.get("device_id", "unknown")
  ts_ms = data.get("ts_ms")
  temp_c = data.get("temp_c")
  hum_pct = data.get("hum_pct")
  press_hpa = data.get("press_hpa")
  alt_m = data.get("alt_m")

  ts_utc = datetime.utcnow().isoformat(timespec="seconds") + "Z"

  con: sqlite3.Connection = userdata["db"]
  cur = con.cursor()
  cur.execute(
    "INSERT INTO measurements(device_id, ts_utc, ts_ms, temp_c, hum_pct, press_hpa, alt_m) VALUES (?,?,?,?,?,?,?)",
    (device_id, ts_utc, ts_ms, temp_c, hum_pct, press_hpa, alt_m),
  )
  con.commit()

  print("DB insert:", device_id, ts_ms, temp_c, hum_pct, press_hpa)

def main():
  con = init_db()

  client = mqtt.Client(protocol=mqtt.MQTTv311)
  client.user_data_set({"db": con})
  client.on_connect = on_connect
  client.on_message = on_message

  client.connect(MQTT_HOST, MQTT_PORT, keepalive=60)
  print("Listening on", TOPIC)
  client.loop_forever()

if __name__ == "__main__":
  main()
