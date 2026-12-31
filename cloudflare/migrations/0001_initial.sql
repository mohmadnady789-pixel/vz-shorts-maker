CREATE TABLE IF NOT EXISTS licenses (
  license_id TEXT PRIMARY KEY,
  hwid_hash TEXT NOT NULL,
  plan TEXT NOT NULL,
  expires_at TEXT NOT NULL,
  created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE IF NOT EXISTS uploads (
  id TEXT PRIMARY KEY,
  uuid TEXT NOT NULL,
  r2_key TEXT NOT NULL,
  size INTEGER NOT NULL CHECK (size > 0 AND size <= 1048576),
  created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
  status TEXT NOT NULL CHECK (status IN ('pending', 'confirmed', 'deleted'))
);
CREATE INDEX IF NOT EXISTS idx_uploads_uuid_created ON uploads(uuid, created_at);
