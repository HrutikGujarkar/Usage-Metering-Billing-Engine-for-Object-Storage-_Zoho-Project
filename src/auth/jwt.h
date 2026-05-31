#pragma once

#include <cstdint>
#include <string>

namespace umb::auth {

struct TokenClaims {
  std::int64_t user_id{};
  std::string username;
  std::string role; // "user" | "admin"
};

std::string CreateToken(const TokenClaims& claims, const std::string& secret);
TokenClaims VerifyToken(const std::string& token, const std::string& secret);

}  // namespace umb::auth
