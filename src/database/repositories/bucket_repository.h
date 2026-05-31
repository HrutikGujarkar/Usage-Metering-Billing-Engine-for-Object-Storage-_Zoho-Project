#pragma once

#include "database/db.h"
#include "database/models.h"

#include <optional>
#include <vector>

namespace umb::db::repo {

class BucketRepository {
 public:
  explicit BucketRepository(const Db& db);

  Bucket CreateBucket(std::int64_t user_id, const std::string& bucket_name) const;
  std::optional<Bucket> FindByUserAndName(std::int64_t user_id, const std::string& bucket_name) const;
  std::vector<Bucket> ListByUser(std::int64_t user_id) const;

 private:
  const Db& db_;
};

}  // namespace umb::db::repo
