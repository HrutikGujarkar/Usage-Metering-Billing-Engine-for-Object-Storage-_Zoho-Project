#include "database/repositories/object_repository.h"

#include "database/pg.h"

#include <stdexcept>

namespace umb::db::repo {

ObjectRepository::ObjectRepository(const Db& db) : db_(db) {}

ObjectMetadata ObjectRepository::UpsertObject(std::int64_t bucket_id, const std::string& filename,
                                             std::int64_t size_bytes) const {
  auto conn = db_.Open();
  umb::db::pg::Transaction tx(conn.get());

  const auto res = umb::db::pg::ExecParams(
      conn.get(),
      "INSERT INTO objects (bucket_id, filename, size_bytes) VALUES ($1,$2,$3) "
      "ON CONFLICT (bucket_id, filename) DO UPDATE "
      "SET size_bytes = EXCLUDED.size_bytes, upload_time = now(), deleted_at = NULL "
      "RETURNING object_id, bucket_id, filename, size_bytes, upload_time, deleted_at",
      {std::to_string(bucket_id), filename, std::to_string(size_bytes)});

  if (umb::db::pg::Rows(res.get()) != 1) throw std::runtime_error("UpsertObject expected 1 row");
  tx.Commit();

  ObjectMetadata m;
  m.object_id = umb::db::pg::GetInt64(res.get(), 0, 0);
  m.bucket_id = umb::db::pg::GetInt64(res.get(), 0, 1);
  m.filename = umb::db::pg::Get(res.get(), 0, 2);
  m.size_bytes = umb::db::pg::GetInt64(res.get(), 0, 3);
  m.upload_time = std::chrono::system_clock::time_point{};
  return m;
}

std::optional<ObjectMetadata> ObjectRepository::GetActiveObject(std::int64_t bucket_id,
                                                                const std::string& filename) const {
  auto conn = db_.Open();

  const auto res = umb::db::pg::ExecParams(
      conn.get(),
      "SELECT object_id, bucket_id, filename, size_bytes, upload_time, deleted_at FROM objects "
      "WHERE bucket_id = $1 AND filename = $2 AND deleted_at IS NULL",
      {std::to_string(bucket_id), filename});

  if (umb::db::pg::Rows(res.get()) == 0) return std::nullopt;

  ObjectMetadata m;
  m.object_id = umb::db::pg::GetInt64(res.get(), 0, 0);
  m.bucket_id = umb::db::pg::GetInt64(res.get(), 0, 1);
  m.filename = umb::db::pg::Get(res.get(), 0, 2);
  m.size_bytes = umb::db::pg::GetInt64(res.get(), 0, 3);
  m.upload_time = std::chrono::system_clock::time_point{};
  return m;
}

std::vector<ObjectMetadata> ObjectRepository::ListActiveByBucket(std::int64_t bucket_id) const {
  auto conn = db_.Open();

  const auto res = umb::db::pg::ExecParams(
      conn.get(),
      "SELECT object_id, bucket_id, filename, size_bytes, upload_time, deleted_at FROM objects "
      "WHERE bucket_id = $1 AND deleted_at IS NULL ORDER BY object_id",
      {std::to_string(bucket_id)});

  std::vector<ObjectMetadata> out;
  const int n = umb::db::pg::Rows(res.get());
  out.reserve(static_cast<size_t>(n));
  for (int i = 0; i < n; ++i) {
    ObjectMetadata m;
    m.object_id = umb::db::pg::GetInt64(res.get(), i, 0);
    m.bucket_id = umb::db::pg::GetInt64(res.get(), i, 1);
    m.filename = umb::db::pg::Get(res.get(), i, 2);
    m.size_bytes = umb::db::pg::GetInt64(res.get(), i, 3);
    m.upload_time = std::chrono::system_clock::time_point{};
    out.push_back(std::move(m));
  }
  return out;
}

void ObjectRepository::MarkDeleted(std::int64_t bucket_id, const std::string& filename) const {
  auto conn = db_.Open();
  umb::db::pg::Transaction tx(conn.get());

  (void)umb::db::pg::ExecParams(
      conn.get(),
      "UPDATE objects SET deleted_at = now() WHERE bucket_id = $1 AND filename = $2 AND deleted_at IS NULL",
      {std::to_string(bucket_id), filename});

  tx.Commit();
}

std::int64_t ObjectRepository::SumActiveBytesByUser(std::int64_t user_id) const {
  auto conn = db_.Open();

  const auto res = umb::db::pg::ExecParams(
      conn.get(),
      "SELECT COALESCE(SUM(o.size_bytes), 0) "
      "FROM objects o JOIN buckets b ON o.bucket_id = b.bucket_id "
      "WHERE b.user_id = $1 AND o.deleted_at IS NULL",
      {std::to_string(user_id)});

  if (umb::db::pg::Rows(res.get()) == 0) return 0;
  return umb::db::pg::GetInt64(res.get(), 0, 0);
}

}  // namespace umb::db::repo
