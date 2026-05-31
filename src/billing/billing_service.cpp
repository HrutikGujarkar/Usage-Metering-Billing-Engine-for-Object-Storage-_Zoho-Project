#include "billing/billing_service.h"

#include "billing/billing_calculator.h"
#include "utils/time.h"

namespace umb::billing {

BillingService::BillingService(const umb::billing::PricingRules& pricing, const umb::db::repo::UserRepository& users,
                               const umb::db::repo::ObjectRepository& objects, const umb::db::repo::UsageRepository& usage,
                               const umb::db::repo::BillRepository& bills)
    : pricing_(pricing), users_(users), objects_(objects), usage_(usage), bills_(bills) {}

umb::db::Bill BillingService::GenerateMonthlyBill(std::int64_t user_id, const std::string& month_yyyy_mm) {
  const auto ym = umb::utils::ParseYearMonth(month_yyyy_mm);
  const auto from = umb::utils::MonthStartUtc(ym);
  const auto to = umb::utils::MonthEndUtcExclusive(ym);

  const auto agg = usage_.Aggregate(user_id, from, to);

  UsageSummary usage;
  usage.upload_count = agg.upload_count;
  usage.download_count = agg.download_count;
  usage.delete_count = agg.delete_count;

  // Storage is computed as current active storage (snapshot model).
  const auto storage_mb = static_cast<double>(objects_.SumActiveBytesByUser(user_id)) / (1024.0 * 1024.0);

  const auto amounts = BillingCalculator::Calculate(pricing_, storage_mb, usage);
  return bills_.UpsertBill(user_id, month_yyyy_mm, amounts.storage_cost_inr, amounts.operation_cost_inr, amounts.total_cost_inr);
}

int BillingService::GenerateForAllUsers(const std::string& month_yyyy_mm) {
  const auto all = users_.ListAll();
  int count = 0;
  for (const auto& u : all) {
    (void)GenerateMonthlyBill(u.user_id, month_yyyy_mm);
    ++count;
  }
  return count;
}

std::optional<umb::db::Bill> BillingService::GetBill(std::int64_t user_id, const std::string& month_yyyy_mm) const {
  return bills_.GetBill(user_id, month_yyyy_mm);
}

}  // namespace umb::billing
