#include "storage/bucket_service.h"

namespace umb::storage {

BucketService::BucketService(const umb::db::repo::BucketRepository& buckets) : buckets_(buckets) {}

umb::db::Bucket BucketService::CreateBucket(std::int64_t user_id, const std::string& bucket_name) {
  return buckets_.CreateBucket(user_id, bucket_name);
}

std::vector<umb::db::Bucket> BucketService::ListBuckets(std::int64_t user_id) const {
  return buckets_.ListByUser(user_id);
}

}  // namespace umb::storage
