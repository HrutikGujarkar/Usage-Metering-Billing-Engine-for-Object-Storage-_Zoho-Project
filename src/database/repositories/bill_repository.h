#pragma once

#include "database/db.h"
#include "database/models.h"

#include <optional>

namespace umb::db::repo {

class BillRepository {
 public:
  explicit BillRepository(const Db& db);

  db::Bill UpsertBill(std::int64_t user_id, const std::string& billing_month, double storage_cost, double operation_cost,
                     double total_cost) const;
  std::optional<db::Bill> GetBill(std::int64_t user_id, const std::string& billing_month) const;

 private:
  const Db& db_;
};

}  // namespace umb::db::repo
