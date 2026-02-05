-- Schema recomandat (SQLite / PostgreSQL)
CREATE TABLE IF NOT EXISTS devices (
  device_id TEXT PRIMARY KEY,
  description TEXT,
  location TEXT,
  created_at_utc TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS measurements (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  device_id TEXT NOT NULL,
  ts_utc TEXT NOT NULL,
  ts_ms INTEGER,
  temp_c REAL,
  hum_pct REAL,
  press_hpa REAL,
  alt_m REAL,
  FOREIGN KEY(device_id) REFERENCES devices(device_id)
);

CREATE TABLE IF NOT EXISTS alerts (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  device_id TEXT NOT NULL,
  ts_utc TEXT NOT NULL,
  type TEXT NOT NULL,          -- ex: "TEMP_HIGH"
  threshold REAL,
  value REAL,
  message TEXT,
  FOREIGN KEY(device_id) REFERENCES devices(device_id)
);

-- Index pentru interogari rapide pe timp
CREATE INDEX IF NOT EXISTS idx_measurements_device_time ON measurements(device_id, ts_utc);
