#include "api/auth_middleware.h"

#include <stdexcept>

namespace umb::api {

AuthMiddleware::AuthMiddleware(const umb::utils::AppConfig& config) : config_(config) {}

static std::string ExtractBearer(const httplib::Request& req) {
  const auto auth = req.get_header_value("Authorization");
  const std::string prefix = "Bearer ";
  if (auth.rfind(prefix, 0) != 0) {
    throw std::runtime_error("Missing Authorization bearer token");
  }
  return auth.substr(prefix.size());
}

AuthContext AuthMiddleware::RequireUser(const httplib::Request& req) const {
  const auto token = ExtractBearer(req);
  const auto claims = umb::auth::VerifyToken(token, config_.jwt_secret);

  AuthContext ctx;
  ctx.user_id = claims.user_id;
  ctx.username = claims.username;
  ctx.is_admin = (claims.role == "admin");
  return ctx;
}

AuthContext AuthMiddleware::RequireAdmin(const httplib::Request& req) const {
  auto ctx = RequireUser(req);
  if (!ctx.is_admin) {
    throw std::runtime_error("Admin access required");
  }
  return ctx;
}

}  // namespace umb::api
