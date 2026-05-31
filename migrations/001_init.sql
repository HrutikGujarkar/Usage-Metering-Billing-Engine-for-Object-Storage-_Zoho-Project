-- Initial schema for Usage Metering & Billing Engine

CREATE TABLE IF NOT EXISTS users (
  user_id        BIGSERIAL PRIMARY KEY,
  username       TEXT NOT NULL UNIQUE,
  email          TEXT NOT NULL UNIQUE,
  password_hash  TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS buckets (
  bucket_id   BIGSERIAL PRIMARY KEY,
  user_id     BIGINT NOT NULL REFERENCES users(user_id) ON DELETE CASCADE,
  bucket_name TEXT NOT NULL,
  created_at  TIMESTAMPTZ NOT NULL DEFAULT now(),
  UNIQUE(user_id, bucket_name)
);

CREATE TABLE IF NOT EXISTS objects (
  object_id   BIGSERIAL PRIMARY KEY,
  bucket_id   BIGINT NOT NULL REFERENCES buckets(bucket_id) ON DELETE CASCADE,
  filename    TEXT NOT NULL,
  size_bytes  BIGINT NOT NULL,
  upload_time TIMESTAMPTZ NOT NULL DEFAULT now(),
  deleted_at  TIMESTAMPTZ NULL,
  UNIQUE(bucket_id, filename)
);

CREATE INDEX IF NOT EXISTS idx_objects_bucket_active
  ON objects(bucket_id)
  WHERE deleted_at IS NULL;

CREATE TABLE IF NOT EXISTS usage_records (
  record_id      BIGSERIAL PRIMARY KEY,
  user_id        BIGINT NOT NULL REFERENCES users(user_id) ON DELETE CASCADE,
  operation_type TEXT NOT NULL,
  bytes_used     BIGINT NOT NULL,
  timestamp      TIMESTAMPTZ NOT NULL DEFAULT now()
);

CREATE INDEX IF NOT EXISTS idx_usage_records_user_time
  ON usage_records(user_id, timestamp);

CREATE TABLE IF NOT EXISTS bills (
  bill_id         BIGSERIAL PRIMARY KEY,
  user_id         BIGINT NOT NULL REFERENCES users(user_id) ON DELETE CASCADE,
  billing_month   DATE NOT NULL,
  storage_cost    NUMERIC(12, 4) NOT NULL,
  operation_cost  NUMERIC(12, 4) NOT NULL,
  total_cost      NUMERIC(12, 4) NOT NULL,
  generated_at    TIMESTAMPTZ NOT NULL DEFAULT now(),
  UNIQUE(user_id, billing_month)
);

CREATE INDEX IF NOT EXISTS idx_bills_user_month
  ON bills(user_id, billing_month);
