#pragma once

#include "auth/jwt.h"
#include "utils/config.h"

#include <httplib.h>

namespace umb::api {

struct AuthContext {
  std::int64_t user_id{};
  std::string username;
  bool is_admin{};
};

class AuthMiddleware {
 public:
  explicit AuthMiddleware(const umb::utils::AppConfig& config);

  AuthContext RequireUser(const httplib::Request& req) const;
  AuthContext RequireAdmin(const httplib::Request& req) const;

 private:
  const umb::utils::AppConfig& config_;
};

}  // namespace umb::api
