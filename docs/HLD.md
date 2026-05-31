# High-Level Design (HLD)

## Overview
This system provides a multi-tenant object storage API (S3-inspired) with automatic usage metering and monthly billing.

- Storage: local filesystem (per-tenant isolation)
- Metadata + usage + billing: PostgreSQL
- API: REST over HTTP
- Auth: JWT

## Modules

1. Authentication Service
   - Register/login
   - Password hashing
   - JWT issuance and validation

2. User Management
   - User CRUD (admin-focused)

3. Bucket Management
   - Create/list buckets per user

4. Object Storage Engine
   - Upload/download/list/delete objects
   - Persists bytes on disk
   - Writes metadata to DB

5. Usage Metering Engine
   - Records usage per operation in `usage_records`
   - Computes aggregates and current storage

6. Billing Engine
   - Monthly bill generation per tenant
   - Pricing rules (storage + operations)

7. Reporting Module
   - Usage summaries
   - Bill listing

8. Admin Dashboard APIs
   - List users
   - Usage reports
   - Bill generation

## Data Isolation Strategy
- Every request is authenticated; `user_id` is taken from JWT.
- Buckets are scoped to `user_id`.
- Objects are stored under: `DATA_DIR/<user_id>/<bucket>/<key>`.
- DB queries always filter using `user_id` from auth context.

## Key Flows

### Upload Object
1. Authenticate
2. Validate bucket ownership
3. Write file to filesystem
4. Insert/update metadata in DB
5. Insert usage record (UPLOAD)

### Monthly Billing
1. For each user, compute:
   - Storage MB (active objects)
   - Operation counts (UPLOAD/DOWNLOAD/DELETE) within month
2. Calculate storage_cost + operation_cost
3. Insert bill row

## Operational Concerns
- Safe path handling (prevent traversal)
- Idempotent deletes
- Pagination for list endpoints (future)
- Connection pooling (future)
