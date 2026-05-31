#include "utils/config.h"

#include <cstdlib>
#include <sstream>
#include <stdexcept>

namespace umb::utils {

static std::string GetEnvOrThrow(const char* key) {
  const char* val = std::getenv(key);
  if (!val || std::string(val).empty()) {
    throw std::runtime_error(std::string("Missing env var: ") + key);
  }
  return std::string(val);
}

static std::string GetEnvOrDefault(const char* key, const std::string& def) {
  const char* val = std::getenv(key);
  if (!val || std::string(val).empty()) {
    return def;
  }
  return std::string(val);
}

static int GetEnvIntOrDefault(const char* key, int def) {
  const char* val = std::getenv(key);
  if (!val || std::string(val).empty()) {
    return def;
  }
  return std::stoi(val);
}

static std::set<std::string> ParseCsvSet(const std::string& csv) {
  std::set<std::string> out;
  std::stringstream ss(csv);
  std::string item;
  while (std::getline(ss, item, ',')) {
    if (!item.empty()) {
      // trim spaces (minimal)
      while (!item.empty() && item.front() == ' ') item.erase(item.begin());
      while (!item.empty() && item.back() == ' ') item.pop_back();
      if (!item.empty()) out.insert(item);
    }
  }
  return out;
}

AppConfig AppConfig::LoadFromEnvironment() {
  AppConfig cfg;
  cfg.database_url = GetEnvOrThrow("DATABASE_URL");
  cfg.data_dir = GetEnvOrThrow("DATA_DIR");
  cfg.jwt_secret = GetEnvOrThrow("JWT_SECRET");
  cfg.port = GetEnvIntOrDefault("PORT", 8080);

  const auto admins = GetEnvOrDefault("ADMIN_USERNAMES", "");
  cfg.admin_usernames = ParseCsvSet(admins);
  return cfg;
}

}  // namespace umb::utils
