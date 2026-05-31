#include "billing/billing_calculator.h"

namespace umb::billing {

BillAmounts BillingCalculator::Calculate(const PricingRules& pricing, double storage_mb, const UsageSummary& usage) {
  BillAmounts b;
  b.storage_cost_inr = storage_mb * pricing.storage_inr_per_mb_month;
  b.operation_cost_inr = usage.upload_count * pricing.upload_inr + usage.download_count * pricing.download_inr +
                         usage.delete_count * pricing.delete_inr;
  b.total_cost_inr = b.storage_cost_inr + b.operation_cost_inr;
  return b;
}

}  // namespace umb::billing
