#pragma once

#include "database/repositories/object_repository.h"
#include "database/repositories/usage_repository.h"

#include <cstdint>
#include <chrono>

namespace umb::metering {

struct UsageSummary {
  std::int64_t upload_count{};
  std::int64_t download_count{};
  std::int64_t delete_count{};
  std::int64_t upload_bytes{};
  std::int64_t download_bytes{};
  std::int64_t delete_bytes{};
};

class MeteringService {
 public:
  MeteringService(const umb::db::repo::UsageRepository& usage, const umb::db::repo::ObjectRepository& objects);

  UsageSummary GetSummary(std::int64_t user_id, std::chrono::system_clock::time_point from,
                         std::chrono::system_clock::time_point to_exclusive) const;

  double GetCurrentStorageMb(std::int64_t user_id) const;

 private:
  const umb::db::repo::UsageRepository& usage_;
  const umb::db::repo::ObjectRepository& objects_;
};

}  // namespace umb::metering
