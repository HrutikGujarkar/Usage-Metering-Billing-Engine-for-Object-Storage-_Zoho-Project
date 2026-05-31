#include "database/repositories/bucket_repository.h"

#include "database/pg.h"

#include <stdexcept>

namespace umb::db::repo {

BucketRepository::BucketRepository(const Db& db) : db_(db) {}

Bucket BucketRepository::CreateBucket(std::int64_t user_id, const std::string& bucket_name) const {
  auto conn = db_.Open();
  umb::db::pg::Transaction tx(conn.get());

  const auto res = umb::db::pg::ExecParams(
      conn.get(),
      "INSERT INTO buckets (user_id, bucket_name) VALUES ($1,$2) "
      "RETURNING bucket_id, user_id, bucket_name, created_at",
      {std::to_string(user_id), bucket_name});

  if (umb::db::pg::Rows(res.get()) != 1) throw std::runtime_error("CreateBucket expected 1 row");
  tx.Commit();

  Bucket b;
  b.bucket_id = umb::db::pg::GetInt64(res.get(), 0, 0);
  b.user_id = umb::db::pg::GetInt64(res.get(), 0, 1);
  b.bucket_name = umb::db::pg::Get(res.get(), 0, 2);
  b.created_at = std::chrono::system_clock::time_point{};  // not used in API yet
  return b;
}

std::optional<Bucket> BucketRepository::FindByUserAndName(std::int64_t user_id, const std::string& bucket_name) const {
  auto conn = db_.Open();

  const auto res = umb::db::pg::ExecParams(
      conn.get(),
      "SELECT bucket_id, user_id, bucket_name, created_at FROM buckets WHERE user_id = $1 AND bucket_name = $2",
      {std::to_string(user_id), bucket_name});

  if (umb::db::pg::Rows(res.get()) == 0) return std::nullopt;

  Bucket b;
  b.bucket_id = umb::db::pg::GetInt64(res.get(), 0, 0);
  b.user_id = umb::db::pg::GetInt64(res.get(), 0, 1);
  b.bucket_name = umb::db::pg::Get(res.get(), 0, 2);
  b.created_at = std::chrono::system_clock::time_point{};
  return b;
}

std::vector<Bucket> BucketRepository::ListByUser(std::int64_t user_id) const {
  auto conn = db_.Open();

  const auto res = umb::db::pg::ExecParams(
      conn.get(),
      "SELECT bucket_id, user_id, bucket_name, created_at FROM buckets WHERE user_id = $1 ORDER BY bucket_id",
      {std::to_string(user_id)});

  std::vector<Bucket> out;
  const int n = umb::db::pg::Rows(res.get());
  out.reserve(static_cast<size_t>(n));
  for (int i = 0; i < n; ++i) {
    Bucket b;
    b.bucket_id = umb::db::pg::GetInt64(res.get(), i, 0);
    b.user_id = umb::db::pg::GetInt64(res.get(), i, 1);
    b.bucket_name = umb::db::pg::Get(res.get(), i, 2);
    b.created_at = std::chrono::system_clock::time_point{};
    out.push_back(std::move(b));
  }
  return out;
}

}  // namespace umb::db::repo
