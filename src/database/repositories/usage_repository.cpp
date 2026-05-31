#include "database/repositories/usage_repository.h"

#include "database/pg.h"
#include "utils/time.h"

namespace umb::db::repo {

UsageRepository::UsageRepository(const Db& db) : db_(db) {}

void UsageRepository::InsertUsage(std::int64_t user_id, const std::string& operation_type,
                                 std::int64_t bytes_used) const {
  auto conn = db_.Open();
  umb::db::pg::Transaction tx(conn.get());

  (void)umb::db::pg::ExecParams(
      conn.get(),
      "INSERT INTO usage_records (user_id, operation_type, bytes_used) VALUES ($1,$2,$3)",
      {std::to_string(user_id), operation_type, std::to_string(bytes_used)});

  tx.Commit();
}

UsageAggregation UsageRepository::Aggregate(std::int64_t user_id,
                                           std::chrono::system_clock::time_point from,
                                           std::chrono::system_clock::time_point to_exclusive) const {
  auto conn = db_.Open();

  const auto from_s = umb::utils::ToRfc3339(from);
  const auto to_s = umb::utils::ToRfc3339(to_exclusive);

  const auto res = umb::db::pg::ExecParams(
      conn.get(),
      "SELECT operation_type, COUNT(*)::bigint, COALESCE(SUM(bytes_used),0)::bigint "
      "FROM usage_records "
      "WHERE user_id = $1 AND timestamp >= $2::timestamptz AND timestamp < $3::timestamptz "
      "GROUP BY operation_type",
      {std::to_string(user_id), from_s, to_s});

  UsageAggregation agg;
  const int n = umb::db::pg::Rows(res.get());
  for (int i = 0; i < n; ++i) {
    const std::string op = umb::db::pg::Get(res.get(), i, 0);
    const auto count = umb::db::pg::GetInt64(res.get(), i, 1);
    const auto bytes = umb::db::pg::GetInt64(res.get(), i, 2);

    if (op == "UPLOAD") {
      agg.upload_count = count;
      agg.upload_bytes = bytes;
    } else if (op == "DOWNLOAD") {
      agg.download_count = count;
      agg.download_bytes = bytes;
    } else if (op == "DELETE") {
      agg.delete_count = count;
      agg.delete_bytes = bytes;
    }
  }

  return agg;
}

}  // namespace umb::db::repo
