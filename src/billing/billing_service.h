#pragma once

#include "billing/pricing.h"
#include "database/repositories/bill_repository.h"
#include "database/repositories/object_repository.h"
#include "database/repositories/usage_repository.h"
#include "database/repositories/user_repository.h"

#include <string>

namespace umb::billing {

class BillingService {
 public:
  BillingService(const umb::billing::PricingRules& pricing, const umb::db::repo::UserRepository& users,
                 const umb::db::repo::ObjectRepository& objects, const umb::db::repo::UsageRepository& usage,
                 const umb::db::repo::BillRepository& bills);

  umb::db::Bill GenerateMonthlyBill(std::int64_t user_id, const std::string& month_yyyy_mm);
  int GenerateForAllUsers(const std::string& month_yyyy_mm);
  std::optional<umb::db::Bill> GetBill(std::int64_t user_id, const std::string& month_yyyy_mm) const;

 private:
  PricingRules pricing_;
  const umb::db::repo::UserRepository& users_;
  const umb::db::repo::ObjectRepository& objects_;
  const umb::db::repo::UsageRepository& usage_;
  const umb::db::repo::BillRepository& bills_;
};

}  // namespace umb::billing
