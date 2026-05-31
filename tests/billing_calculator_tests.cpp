#include <catch2/catch_test_macros.hpp>

#include "billing/billing_calculator.h"
#include "billing/pricing.h"

TEST_CASE("BillingCalculator computes expected costs") {
  umb::billing::PricingRules pricing;
  umb::billing::UsageSummary usage;
  usage.upload_count = 10;
  usage.download_count = 20;
  usage.delete_count = 5;

  const double storage_mb = 1024.0; // 1 GB

  const auto bill = umb::billing::BillingCalculator::Calculate(pricing, storage_mb, usage);

  REQUIRE(bill.storage_cost_inr == Approx(1024.0 * 0.02));
  REQUIRE(bill.operation_cost_inr == Approx(10 * 0.001 + 20 * 0.0005 + 5 * 0.0002));
  REQUIRE(bill.total_cost_inr == Approx(bill.storage_cost_inr + bill.operation_cost_inr));
}
