#include "database/repositories/bill_repository.h"

#include "database/pg.h"

#include <stdexcept>

namespace umb::db::repo {

BillRepository::BillRepository(const Db& db) : db_(db) {}

umb::db::Bill BillRepository::UpsertBill(std::int64_t user_id, const std::string& billing_month,
                                        double storage_cost, double operation_cost,
                                        double total_cost) const {
  auto conn = db_.Open();
  umb::db::pg::Transaction tx(conn.get());

  const auto month_date = billing_month + "-01";

  const auto res = umb::db::pg::ExecParams(
      conn.get(),
      "INSERT INTO bills (user_id, billing_month, storage_cost, operation_cost, total_cost) "
      "VALUES ($1,$2,$3,$4,$5) "
      "ON CONFLICT (user_id, billing_month) DO UPDATE "
      "SET storage_cost = EXCLUDED.storage_cost, operation_cost = EXCLUDED.operation_cost, "
      "total_cost = EXCLUDED.total_cost, generated_at = now() "
      "RETURNING bill_id, user_id, to_char(billing_month, 'YYYY-MM'), storage_cost, operation_cost, total_cost, generated_at",
      {std::to_string(user_id), month_date, std::to_string(storage_cost), std::to_string(operation_cost),
       std::to_string(total_cost)});

  if (umb::db::pg::Rows(res.get()) != 1) throw std::runtime_error("UpsertBill expected 1 row");
  tx.Commit();

  umb::db::Bill b;
  b.bill_id = umb::db::pg::GetInt64(res.get(), 0, 0);
  b.user_id = umb::db::pg::GetInt64(res.get(), 0, 1);
  b.billing_month = umb::db::pg::Get(res.get(), 0, 2);
  b.storage_cost_inr = std::stod(umb::db::pg::Get(res.get(), 0, 3));
  b.operation_cost_inr = std::stod(umb::db::pg::Get(res.get(), 0, 4));
  b.total_cost_inr = std::stod(umb::db::pg::Get(res.get(), 0, 5));
  b.generated_at = std::chrono::system_clock::time_point{};
  return b;
}

std::optional<umb::db::Bill> BillRepository::GetBill(std::int64_t user_id, const std::string& billing_month) const {
  auto conn = db_.Open();

  const auto month_date = billing_month + "-01";

  const auto res = umb::db::pg::ExecParams(
      conn.get(),
      "SELECT bill_id, user_id, to_char(billing_month, 'YYYY-MM'), storage_cost, operation_cost, total_cost, generated_at "
      "FROM bills WHERE user_id = $1 AND billing_month = $2",
      {std::to_string(user_id), month_date});

  if (umb::db::pg::Rows(res.get()) == 0) return std::nullopt;

  umb::db::Bill b;
  b.bill_id = umb::db::pg::GetInt64(res.get(), 0, 0);
  b.user_id = umb::db::pg::GetInt64(res.get(), 0, 1);
  b.billing_month = umb::db::pg::Get(res.get(), 0, 2);
  b.storage_cost_inr = std::stod(umb::db::pg::Get(res.get(), 0, 3));
  b.operation_cost_inr = std::stod(umb::db::pg::Get(res.get(), 0, 4));
  b.total_cost_inr = std::stod(umb::db::pg::Get(res.get(), 0, 5));
  b.generated_at = std::chrono::system_clock::time_point{};
  return b;
}

}  // namespace umb::db::repo
