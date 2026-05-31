#include "metering/metering_service.h"

namespace umb::metering {

MeteringService::MeteringService(const umb::db::repo::UsageRepository& usage, const umb::db::repo::ObjectRepository& objects)
    : usage_(usage), objects_(objects) {}

UsageSummary MeteringService::GetSummary(std::int64_t user_id, std::chrono::system_clock::time_point from,
                                        std::chrono::system_clock::time_point to_exclusive) const {
  const auto agg = usage_.Aggregate(user_id, from, to_exclusive);
  UsageSummary s;
  s.upload_count = agg.upload_count;
  s.download_count = agg.download_count;
  s.delete_count = agg.delete_count;
  s.upload_bytes = agg.upload_bytes;
  s.download_bytes = agg.download_bytes;
  s.delete_bytes = agg.delete_bytes;
  return s;
}

double MeteringService::GetCurrentStorageMb(std::int64_t user_id) const {
  const auto bytes = objects_.SumActiveBytesByUser(user_id);
  return static_cast<double>(bytes) / (1024.0 * 1024.0);
}

}  // namespace umb::metering
