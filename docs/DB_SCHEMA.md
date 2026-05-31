# Database Schema

PostgreSQL is the system of record for:
- Users
- Buckets
- Object metadata
- Usage records
- Bills

Schema migration: `migrations/001_init.sql`

## Tables

### `users`
- `user_id BIGSERIAL PK`
- `username TEXT UNIQUE NOT NULL`
- `email TEXT UNIQUE NOT NULL`
- `password_hash TEXT NOT NULL` (format: `pbkdf2_sha256$iter$salt_hex$hash_hex`)

### `buckets`
- `bucket_id BIGSERIAL PK`
- `user_id BIGINT FK -> users(user_id) ON DELETE CASCADE`
- `bucket_name TEXT NOT NULL`
- `created_at TIMESTAMPTZ NOT NULL DEFAULT now()`
- Unique: `(user_id, bucket_name)`

### `objects`
- `object_id BIGSERIAL PK`
- `bucket_id BIGINT FK -> buckets(bucket_id) ON DELETE CASCADE`
- `filename TEXT NOT NULL` (object key; current implementation restricts to one path segment)
- `size_bytes BIGINT NOT NULL`
- `upload_time TIMESTAMPTZ NOT NULL DEFAULT now()`
- `deleted_at TIMESTAMPTZ NULL` (soft delete for billing/reporting)
- Unique: `(bucket_id, filename)`
- Index: active objects by bucket (`deleted_at IS NULL`)

### `usage_records`
- `record_id BIGSERIAL PK`
- `user_id BIGINT FK -> users(user_id) ON DELETE CASCADE`
- `operation_type TEXT NOT NULL` (UPLOAD/DOWNLOAD/DELETE)
- `bytes_used BIGINT NOT NULL`
- `timestamp TIMESTAMPTZ NOT NULL DEFAULT now()`
- Index: `(user_id, timestamp)`

### `bills`
- `bill_id BIGSERIAL PK`
- `user_id BIGINT FK -> users(user_id) ON DELETE CASCADE`
- `billing_month DATE NOT NULL` (stored as first day of month)
- `storage_cost NUMERIC(12,4) NOT NULL`
- `operation_cost NUMERIC(12,4) NOT NULL`
- `total_cost NUMERIC(12,4) NOT NULL`
- `generated_at TIMESTAMPTZ NOT NULL DEFAULT now()`
- Unique: `(user_id, billing_month)`

## Notes

- `deleted_at` is intentionally included (nullable) to preserve history.
- For more accurate storage billing (average daily usage), add a `storage_snapshots` table (future).
