# Future Scalability Toward an S3-Compatible Architecture

This project is intentionally S3-inspired but not yet S3-compatible.

## What Exists Today
- Multi-tenant isolation using JWT `user_id`
- Bucket and object APIs (minimal)
- Filesystem-backed object bytes
- PostgreSQL metadata + usage + billing

## Roadmap to S3 Compatibility

### 1) API Surface
- Implement S3-style REST patterns:
  - Virtual-hosted-style buckets (`{bucket}.host`) or path-style
  - Support object keys with `/` delimiters (prefix semantics)
  - Multipart upload
  - Conditional requests (`If-Match`, `If-None-Match`)
  - Range GET

### 2) Authn/Authz
- Add AWS Signature V4 request signing (in addition to JWT)
- Policy documents (bucket policies + IAM-style statements)

### 3) Metadata Model
- Add versioning, ETags, content-type, user metadata, tags
- Lifecycle rules
- Replication settings

### 4) Storage Backend Abstraction
- Introduce a `StorageBackend` interface:
  - Local filesystem backend (current)
  - Pluggable backends (distributed FS, object store)

### 5) Durability & Consistency
- Implement write-ahead metadata updates
- Background repair jobs
- Optional checksums per object

### 6) Billing Accuracy
- Add `storage_snapshots(user_id, bucket_id, day, bytes_used)`
- Compute monthly storage cost via average daily GB-month

### 7) Horizontal Scale
- Stateless API servers
- Shared DB + shared storage layer
- Distributed locking for multipart and deletes
