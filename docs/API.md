# REST API Endpoints

Base URL: `http://localhost:${PORT}`

## Auth

- `POST /auth/register`
  - Body: `{ "username": "...", "email": "...", "password": "..." }`

- `POST /auth/login`
  - Body: `{ "username": "...", "password": "..." }`
  - Response: `{ "token": "<jwt>" }`

Auth header for protected endpoints:
- `Authorization: Bearer <jwt>`

## Buckets

- `POST /buckets` (auth)
  - Body: `{ "bucket_name": "..." }`

- `GET /buckets` (auth)

## Objects

- `PUT /buckets/{bucket}/objects/{key}` (auth)
  - Body: raw bytes (`application/octet-stream`)

- `GET /buckets/{bucket}/objects/{key}` (auth)

- `DELETE /buckets/{bucket}/objects/{key}` (auth)

- `GET /buckets/{bucket}/objects` (auth)

## Usage

- `GET /usage?from=RFC3339&to=RFC3339` (auth)

## Billing

- `POST /billing/generate?month=YYYY-MM` (auth)

- `GET /billing?month=YYYY-MM` (auth)

## Admin

Admin: token claim `role=admin`.

- `GET /admin/users`
- `GET /admin/usage?user_id=...&from=...&to=...`
- `POST /admin/billing/generate?month=YYYY-MM`
- `GET /admin/bills?user_id=...&month=YYYY-MM`
