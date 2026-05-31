#pragma once

#include "billing/pricing.h"

#include <cstdint>

namespace umb::billing {

struct UsageSummary {
  std::int64_t upload_count{};
  std::int64_t download_count{};
  std::int64_t delete_count{};
};

struct BillAmounts {
  double storage_cost_inr{};
  double operation_cost_inr{};
  double total_cost_inr{};
};

class BillingCalculator {
 public:
  static BillAmounts Calculate(const PricingRules& pricing, double storage_mb, const UsageSummary& usage);
};

}  // namespace umb::billing
