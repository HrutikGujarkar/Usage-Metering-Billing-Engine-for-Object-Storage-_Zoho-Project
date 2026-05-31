#include "api/http_server.h"
#include "utils/config.h"

#include <iostream>

int main() {
  try {
    const auto config = umb::utils::AppConfig::LoadFromEnvironment();
    umb::api::HttpServer server(config);

    std::cout << "Starting server on port " << config.port << "\n";
    server.Run();
    return 0;
  } catch (const std::exception& ex) {
    std::cerr << "Fatal: " << ex.what() << "\n";
    return 1;
  }
}
