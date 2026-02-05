# Statie meteo inteligenta (ESP32 + MQTT)

## 1) Descriere
Sistem IoT care colecteaza temperatura, umiditate si presiune si publica datele prin MQTT.
Un client receptor (Python) poate salva datele intr-o baza de date (SQLite).

## 2) Arhitectura
- Client embedded: ESP32 (Wokwi) + DHT22 + BMP280
- Broker: MQTT public (broker.hivemq.com) sau HiveMQ Cloud (recomandat la proiect final)
- Client receptor: subscriber Python -> SQLite
- Optional: dashboard (Node-RED / Grafana / aplicatie web)

## 3) MQTT Topics (best-practice)
Prefix: `iot/statie-meteo-inteligenta/<device_id>/`

- Telemetry: `.../telemetry` (JSON)
- Status: `.../status` (online/offline, retained)
- Commands: `.../cmd` (optional)
- Config: `.../cfg` (optional)

## 4) Rulare in Wokwi
Folder: `firmware_esp32/`

1. Deschide proiectul in Wokwi (sau VS Code + Wokwi extension)
2. Ruleaza simularea
3. Verifica in serial monitor mesajele MQTT

### Test rapid MQTT (optional)
Poti folosi un client MQTT (ex: MQTTX) si te abonezi la:
`iot/statie-meteo-inteligenta/+/telemetry`

## 5) Rulare subscriber Python
Folder: `backend_subscriber_python/`

```bash
pip install -r requirements.txt
python subscriber.py
```

Baza de date `meteo.db` se creeaza local.

## 6) Structura repo
- `docs/` - raport proiect (Word/PDF)
- `firmware_esp32/` - cod ESP32 + diagram.json Wokwi
- `backend_subscriber_python/` - subscriber MQTT -> SQLite
- `database/` - schema.sql
- `diagrams/` - diagrame arhitectura / ERD (optional)

## 7) Bibliografie
- MQTT topics best practices (HiveMQ)
- Wokwi simulator + Wokwi VS Code docs
