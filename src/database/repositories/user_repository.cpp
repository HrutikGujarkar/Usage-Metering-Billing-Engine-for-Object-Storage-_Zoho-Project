#include "database/repositories/user_repository.h"

#include "database/pg.h"

#include <stdexcept>

namespace umb::db::repo {

UserRepository::UserRepository(const Db& db) : db_(db) {}

User UserRepository::CreateUser(const std::string& username, const std::string& email,
                               const std::string& password_hash) const {
  auto conn = db_.Open();
  umb::db::pg::Transaction tx(conn.get());

  const auto res = umb::db::pg::ExecParams(
      conn.get(),
      "INSERT INTO users (username, email, password_hash) VALUES ($1,$2,$3) "
      "RETURNING user_id, username, email, password_hash",
      {username, email, password_hash});

  if (umb::db::pg::Rows(res.get()) != 1) throw std::runtime_error("CreateUser expected 1 row");
  tx.Commit();

  User u;
  u.user_id = umb::db::pg::GetInt64(res.get(), 0, 0);
  u.username = umb::db::pg::Get(res.get(), 0, 1);
  u.email = umb::db::pg::Get(res.get(), 0, 2);
  u.password_hash = umb::db::pg::Get(res.get(), 0, 3);
  return u;
}

std::optional<User> UserRepository::FindByUsername(const std::string& username) const {
  auto conn = db_.Open();

  const auto res = umb::db::pg::ExecParams(
      conn.get(),
      "SELECT user_id, username, email, password_hash FROM users WHERE username = $1",
      {username});

  if (umb::db::pg::Rows(res.get()) == 0) return std::nullopt;

  User u;
  u.user_id = umb::db::pg::GetInt64(res.get(), 0, 0);
  u.username = umb::db::pg::Get(res.get(), 0, 1);
  u.email = umb::db::pg::Get(res.get(), 0, 2);
  u.password_hash = umb::db::pg::Get(res.get(), 0, 3);
  return u;
}

std::optional<User> UserRepository::FindById(std::int64_t user_id) const {
  auto conn = db_.Open();

  const auto res = umb::db::pg::ExecParams(
      conn.get(),
      "SELECT user_id, username, email, password_hash FROM users WHERE user_id = $1",
      {std::to_string(user_id)});

  if (umb::db::pg::Rows(res.get()) == 0) return std::nullopt;

  User u;
  u.user_id = umb::db::pg::GetInt64(res.get(), 0, 0);
  u.username = umb::db::pg::Get(res.get(), 0, 1);
  u.email = umb::db::pg::Get(res.get(), 0, 2);
  u.password_hash = umb::db::pg::Get(res.get(), 0, 3);
  return u;
}

std::vector<User> UserRepository::ListAll() const {
  auto conn = db_.Open();

  const auto res = umb::db::pg::ExecParams(
      conn.get(),
      "SELECT user_id, username, email, password_hash FROM users ORDER BY user_id",
      {});

  std::vector<User> out;
  const int n = umb::db::pg::Rows(res.get());
  out.reserve(static_cast<size_t>(n));
  for (int i = 0; i < n; ++i) {
    User u;
    u.user_id = umb::db::pg::GetInt64(res.get(), i, 0);
    u.username = umb::db::pg::Get(res.get(), i, 1);
    u.email = umb::db::pg::Get(res.get(), i, 2);
    u.password_hash = umb::db::pg::Get(res.get(), i, 3);
    out.push_back(std::move(u));
  }
  return out;
}

}  // namespace umb::db::repo
