# Usage Metering & Billing Engine for Object Storage (C++)

Production-like, modular C++20 system that provides a multi-tenant object storage API (S3-inspired), automatic usage metering, and monthly billing. Storage is on the local filesystem; metadata and usage are stored in PostgreSQL.

## 1) Prerequisites

- CMake >= 3.24
- A C++20 compiler
- PostgreSQL 14+
- vcpkg (recommended for dependencies)

Dependencies (via vcpkg manifest):
- `cpp-httplib` (HTTP server)
- `nlohmann-json` (JSON)
- Windows CNG `bcrypt` (JWT HS256 + PBKDF2 password hashing)
- `libpqxx` (PostgreSQL)
- `catch2` (unit tests)

## 2) Project Layout

- `src/`
  - `api/` REST API server + routes + auth middleware
  - `auth/` authentication + token generation
  - `storage/` bucket + object operations (filesystem + metadata)
  - `metering/` usage tracking and reports
  - `billing/` pricing rules + invoice generation
  - `database/` PostgreSQL access + repositories
  - `utils/` shared helpers
- `migrations/` SQL schema migrations
- `docs/` design docs (HLD/LLD/UML)
- `tests/` unit tests

## Docs

- High-level design: `docs/HLD.md`
- Low-level design: `docs/LLD.md`
- UML (Mermaid): `docs/UML.md`
- API endpoints: `docs/API.md`
- DB schema: `docs/DB_SCHEMA.md`
- Metering logic: `docs/METERING_LOGIC.md`
- Billing logic: `docs/BILLING_LOGIC.md`
- Deployment guide: `docs/DEPLOYMENT.md`
- S3-compatibility roadmap: `docs/S3_COMPAT.md`

## 3) Initialize DB

Create a database and run the migration in `migrations/001_init.sql`.

## 4) Configure Environment

Set environment variables:

- `DATABASE_URL` e.g. `postgresql://postgres:postgres@localhost:5432/umb`
- `DATA_DIR` e.g. `D:/project_zoho/.data`
- `JWT_SECRET` e.g. `change-me`
- `PORT` e.g. `8080`
- `ADMIN_USERNAMES` optional comma-separated list (e.g. `admin,root`)

## 5) Build (Windows)

Using vcpkg (manifest mode):

1. Set `VCPKG_ROOT` to your vcpkg folder.
2. Configure/build using presets:

```powershell
cmake --preset default
cmake --build --preset default
ctest --preset default
```

## 6) Run

```powershell
./out/build/default/server.exe
```

The server listens on `http://localhost:$PORT`.

## 7) Next Steps

- Implemented core modules and APIs are in `src/`.
- Design docs are in `docs/`.
