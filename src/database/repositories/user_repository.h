#pragma once

#include "database/db.h"
#include "database/models.h"

#include <optional>
#include <vector>

namespace umb::db::repo {

class UserRepository {
 public:
  explicit UserRepository(const Db& db);

  User CreateUser(const std::string& username, const std::string& email, const std::string& password_hash) const;
  std::optional<User> FindByUsername(const std::string& username) const;
  std::optional<User> FindById(std::int64_t user_id) const;
  std::vector<User> ListAll() const;

 private:
  const Db& db_;
};

}  // namespace umb::db::repo
