#include "auth/auth_service.h"

#include "auth/jwt.h"
#include "utils/crypto.h"

#include <stdexcept>

namespace umb::auth {

AuthService::AuthService(const umb::db::repo::UserRepository& users, const umb::utils::AppConfig& config)
    : users_(users), config_(config) {}

umb::db::User AuthService::Register(const std::string& username, const std::string& email, const std::string& password) {
  const auto hash = umb::utils::HashPasswordPbkdf2(password);
  return users_.CreateUser(username, email, hash);
}

std::string AuthService::Login(const std::string& username, const std::string& password) {
  const auto u = users_.FindByUsername(username);
  if (!u.has_value()) {
    throw std::runtime_error("Invalid credentials");
  }
  if (!umb::utils::VerifyPasswordPbkdf2(password, u->password_hash)) {
    throw std::runtime_error("Invalid credentials");
  }

  TokenClaims claims;
  claims.user_id = u->user_id;
  claims.username = u->username;
  claims.role = config_.admin_usernames.contains(u->username) ? "admin" : "user";

  return CreateToken(claims, config_.jwt_secret);
}

}  // namespace umb::auth
