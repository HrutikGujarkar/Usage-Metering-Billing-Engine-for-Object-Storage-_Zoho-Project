# Deployment Guide

This is a single-process REST API server with PostgreSQL.

## 1) Provision PostgreSQL

- Create a database (example: `umb`).
- Create a DB user with privileges on that database.
- Apply schema migration: `migrations/001_init.sql`.

## 2) Configure Server

Environment variables:
- `DATABASE_URL` e.g. `postgresql://postgres:postgres@localhost:5432/umb`
- `DATA_DIR` local storage root, e.g. `D:/project_zoho/.data`
- `JWT_SECRET` (rotateable)
- `PORT` e.g. `8080`
- `ADMIN_USERNAMES` optional comma-separated usernames (grant admin claim)

## 3) Build

Recommended: vcpkg manifest mode.

```powershell
cmake --preset default
cmake --build --preset default
ctest --preset default
```

## 4) Run

```powershell
$env:DATABASE_URL = "postgresql://..."
$env:DATA_DIR = "D:/project_zoho/.data"
$env:JWT_SECRET = "change-me"
$env:PORT = "8080"
./out/build/default/server.exe
```

## 5) Operational Checklist

- Back up the PostgreSQL DB (usage + bills + metadata).
- Back up `DATA_DIR` (object bytes).
- Keep `JWT_SECRET` in a secure secret store.
- Put the service behind a reverse proxy for TLS termination.

## 6) Production Hardening (Next)

- Connection pooling
- Streaming downloads/uploads
- Rate limiting per tenant
- Request size limits
- Metrics + structured logging
