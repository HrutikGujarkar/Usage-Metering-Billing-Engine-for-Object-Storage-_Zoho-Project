#include "storage/object_service.h"

#include "database/models.h"
#include "utils/fs_utils.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace umb::storage {

ObjectService::ObjectService(const umb::utils::AppConfig& config, const umb::db::repo::BucketRepository& buckets,
                             const umb::db::repo::ObjectRepository& objects, const umb::db::repo::UsageRepository& usage)
    : config_(config), buckets_(buckets), objects_(objects), usage_(usage) {}

static std::filesystem::path ObjectPath(const std::string& data_dir, std::int64_t user_id, const std::string& bucket,
                                       const std::string& key) {
  std::filesystem::path base = data_dir;
  base /= std::to_string(user_id);
  base /= bucket;
  umb::utils::EnsureDirExists(base);
  // key is treated as a single segment for safety
  return umb::utils::SafeJoin(base, key);
}

umb::db::ObjectMetadata ObjectService::Upload(std::int64_t user_id, const std::string& bucket_name, const std::string& key,
                                             const std::string& bytes) {
  const auto bucket = buckets_.FindByUserAndName(user_id, bucket_name);
  if (!bucket.has_value()) throw std::runtime_error("Bucket not found");

  const auto p = ObjectPath(config_.data_dir, user_id, bucket_name, key);

  {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("Failed to write object");
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
  }

  auto meta = objects_.UpsertObject(bucket->bucket_id, key, static_cast<std::int64_t>(bytes.size()));
  usage_.InsertUsage(user_id, umb::db::ToString(umb::db::OperationType::Upload), static_cast<std::int64_t>(bytes.size()));
  return meta;
}

FileDownload ObjectService::Download(std::int64_t user_id, const std::string& bucket_name, const std::string& key) {
  const auto bucket = buckets_.FindByUserAndName(user_id, bucket_name);
  if (!bucket.has_value()) throw std::runtime_error("Bucket not found");

  const auto meta = objects_.GetActiveObject(bucket->bucket_id, key);
  if (!meta.has_value()) throw std::runtime_error("Object not found");

  const auto p = ObjectPath(config_.data_dir, user_id, bucket_name, key);
  std::ifstream in(p, std::ios::binary);
  if (!in) throw std::runtime_error("Object bytes missing on disk");

  std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  usage_.InsertUsage(user_id, umb::db::ToString(umb::db::OperationType::Download), meta->size_bytes);
  return FileDownload{key, std::move(bytes)};
}

void ObjectService::Delete(std::int64_t user_id, const std::string& bucket_name, const std::string& key) {
  const auto bucket = buckets_.FindByUserAndName(user_id, bucket_name);
  if (!bucket.has_value()) throw std::runtime_error("Bucket not found");

  const auto meta = objects_.GetActiveObject(bucket->bucket_id, key);
  if (!meta.has_value()) throw std::runtime_error("Object not found");

  const auto p = ObjectPath(config_.data_dir, user_id, bucket_name, key);
  std::error_code ec;
  std::filesystem::remove(p, ec);

  objects_.MarkDeleted(bucket->bucket_id, key);
  usage_.InsertUsage(user_id, umb::db::ToString(umb::db::OperationType::Delete), meta->size_bytes);
}

std::vector<umb::db::ObjectMetadata> ObjectService::List(std::int64_t user_id, const std::string& bucket_name) const {
  const auto bucket = buckets_.FindByUserAndName(user_id, bucket_name);
  if (!bucket.has_value()) throw std::runtime_error("Bucket not found");

  return objects_.ListActiveByBucket(bucket->bucket_id);
}

}  // namespace umb::storage
