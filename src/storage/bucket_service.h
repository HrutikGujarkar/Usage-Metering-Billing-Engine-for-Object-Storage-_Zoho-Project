#pragma once

#include "database/repositories/bucket_repository.h"

#include <cstdint>
#include <string>
#include <vector>

namespace umb::storage {

class BucketService {
 public:
  explicit BucketService(const umb::db::repo::BucketRepository& buckets);

  umb::db::Bucket CreateBucket(std::int64_t user_id, const std::string& bucket_name);
  std::vector<umb::db::Bucket> ListBuckets(std::int64_t user_id) const;

 private:
  const umb::db::repo::BucketRepository& buckets_;
};

}  // namespace umb::storage
