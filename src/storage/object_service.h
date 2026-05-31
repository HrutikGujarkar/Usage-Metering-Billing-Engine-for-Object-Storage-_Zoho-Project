#pragma once

#include "database/repositories/bucket_repository.h"
#include "database/repositories/object_repository.h"
#include "database/repositories/usage_repository.h"
#include "utils/config.h"

#include <cstdint>
#include <string>
#include <vector>

namespace umb::storage {

struct FileDownload {
  std::string filename;
  std::string bytes;
};

class ObjectService {
 public:
  ObjectService(const umb::utils::AppConfig& config, const umb::db::repo::BucketRepository& buckets,
                const umb::db::repo::ObjectRepository& objects, const umb::db::repo::UsageRepository& usage);

  umb::db::ObjectMetadata Upload(std::int64_t user_id, const std::string& bucket_name, const std::string& key,
                                 const std::string& bytes);
  FileDownload Download(std::int64_t user_id, const std::string& bucket_name, const std::string& key);
  void Delete(std::int64_t user_id, const std::string& bucket_name, const std::string& key);
  std::vector<umb::db::ObjectMetadata> List(std::int64_t user_id, const std::string& bucket_name) const;

 private:
  const umb::utils::AppConfig& config_;
  const umb::db::repo::BucketRepository& buckets_;
  const umb::db::repo::ObjectRepository& objects_;
  const umb::db::repo::UsageRepository& usage_;
};

}  // namespace umb::storage
