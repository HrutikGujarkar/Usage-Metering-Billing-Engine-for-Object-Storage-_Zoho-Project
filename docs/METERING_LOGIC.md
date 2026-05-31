# Usage Metering Logic

Usage is recorded per request in the `usage_records` table.

## What is tracked
- Upload count and bytes
- Download count and bytes
- Delete count and bytes
- Current storage bytes (from active objects)

Implementation:
- Repository: `src/database/repositories/usage_repository.*`
- Aggregation: `UsageRepository::Aggregate(user_id, from, to)`
- Service: `src/metering/metering_service.*`

## API
- Tenant usage: `GET /usage?from=...&to=...`
- Admin usage: `GET /admin/usage?user_id=...&from=...&to=...`
