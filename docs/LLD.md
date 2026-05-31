# Low-Level Design (LLD)

## Layers

- API Layer (`src/api`): HTTP endpoints, JSON serialization, auth middleware
- Service Layer (`src/*/*_service.*`): business logic, orchestration
- Repository Layer (`src/database/repositories`): DB access (SQL), returns domain models
- Engine Layer (`src/storage`): filesystem operations + object lifecycle
- Shared (`src/utils`)

## Core Entities
- `User`
- `Bucket`
- `ObjectMetadata`
- `UsageRecord`
- `Bill`

## Patterns
- Repository pattern for persistence
- Service layer for orchestration
- SOLID: interfaces for repositories/services, injected into routers

## Billing Assumptions
- Storage MB is computed as total size of active objects at month end (requires `deleted_at`).
- Operation costs are computed from usage records within the billing month.

## Error Handling
- API returns JSON errors with HTTP status codes.
- DB errors map to `500` unless they represent a known constraint (duplicate bucket/user -> `409`).
