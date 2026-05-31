#pragma once

#include "database/db.h"
#include "database/models.h"

#include <optional>
#include <vector>

namespace umb::db::repo {

class ObjectRepository {
 public:
  explicit ObjectRepository(const Db& db);

  ObjectMetadata UpsertObject(std::int64_t bucket_id, const std::string& filename, std::int64_t size_bytes) const;
  std::optional<ObjectMetadata> GetActiveObject(std::int64_t bucket_id, const std::string& filename) const;
  std::vector<ObjectMetadata> ListActiveByBucket(std::int64_t bucket_id) const;
  void MarkDeleted(std::int64_t bucket_id, const std::string& filename) const;
  std::int64_t SumActiveBytesByUser(std::int64_t user_id) const;

 private:
  const Db& db_;
};

}  // namespace umb::db::repo
