# Billing Calculation Logic

Pricing rules (INR):
- Storage: ₹0.02 per MB per month
- Operations:
  - Upload: ₹0.001
  - Download: ₹0.0005
  - Delete: ₹0.0002

Implementation:
- Pricing config: `src/billing/pricing.h`
- Calculator: `src/billing/billing_calculator.*`
- Orchestration: `src/billing/billing_service.*`

## Storage Cost

Current implementation uses a **snapshot model**:
- Storage MB = sum of sizes of active objects at bill generation time
- Storage cost = `storage_mb * storage_inr_per_mb_month`

For higher accuracy, implement average daily usage using snapshots (see `docs/S3_COMPAT.md`).

## Operation Cost

Counts are computed from `usage_records` filtered by billing month:

- operation_cost = `upload_count * upload_price + download_count * download_price + delete_count * delete_price`

Usage records are inserted for:
- Upload (`PUT` object)
- Download (`GET` object)
- Delete (`DELETE` object)
