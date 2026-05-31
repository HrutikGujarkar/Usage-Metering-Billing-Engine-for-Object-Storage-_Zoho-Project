#pragma once

#include <set>
#include <string>

namespace umb::utils {

struct AppConfig {
  std::string database_url;
  std::string data_dir;
  std::string jwt_secret;
  int port = 8080;
  std::set<std::string> admin_usernames;

  static AppConfig LoadFromEnvironment();
};

}  // namespace umb::utils
