#pragma once

#include "database/repositories/user_repository.h"
#include "utils/config.h"

#include <string>

namespace umb::auth {

class AuthService {
 public:
  AuthService(const umb::db::repo::UserRepository& users, const umb::utils::AppConfig& config);

  umb::db::User Register(const std::string& username, const std::string& email, const std::string& password);
  std::string Login(const std::string& username, const std::string& password);

 private:
  const umb::db::repo::UserRepository& users_;
  const umb::utils::AppConfig& config_;
};

}  // namespace umb::auth
