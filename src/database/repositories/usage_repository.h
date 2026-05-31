#pragma once

#include "database/db.h"

#include <cstdint>
#include <chrono>

namespace umb::db::repo {

struct UsageAggregation {
  std::int64_t upload_count{};
  std::int64_t download_count{};
  std::int64_t delete_count{};
  std::int64_t upload_bytes{};
  std::int64_t download_bytes{};
  std::int64_t delete_bytes{};
};

class UsageRepository {
 public:
  explicit UsageRepository(const Db& db);

  void InsertUsage(std::int64_t user_id, const std::string& operation_type, std::int64_t bytes_used) const;
  UsageAggregation Aggregate(std::int64_t user_id, std::chrono::system_clock::time_point from,
                            std::chrono::system_clock::time_point to_exclusive) const;

 private:
  const Db& db_;
};

}  // namespace umb::db::repo
