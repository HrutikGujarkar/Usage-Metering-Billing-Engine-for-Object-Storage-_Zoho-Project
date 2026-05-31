#pragma once

#include "utils/config.h"

namespace umb::api {

class HttpServer {
 public:
  explicit HttpServer(const umb::utils::AppConfig& config);

  void Run();

 private:
  const umb::utils::AppConfig& config_;
};

}  // namespace umb::api
