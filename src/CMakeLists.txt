add_library(engine)

target_sources(engine
  PRIVATE
    api/http_server.cpp
    api/routes.cpp
    api/auth_middleware.cpp
    auth/auth_service.cpp
    auth/jwt.cpp
    storage/bucket_service.cpp
    storage/object_service.cpp
    metering/metering_service.cpp
    billing/billing_service.cpp
    billing/pricing.cpp
    billing/billing_calculator.cpp
    database/db.cpp
    database/repositories/user_repository.cpp
    database/repositories/bucket_repository.cpp
    database/repositories/object_repository.cpp
    database/repositories/usage_repository.cpp
    database/repositories/bill_repository.cpp
    utils/config.cpp
    utils/crypto.cpp
    utils/time.cpp
    utils/fs_utils.cpp
)

target_include_directories(engine
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(engine PUBLIC cxx_std_20)

find_package(nlohmann_json CONFIG REQUIRED)
find_package(httplib CONFIG REQUIRED)

target_link_libraries(engine
  PUBLIC
    nlohmann_json::nlohmann_json
    httplib::httplib
    bcrypt
)

# PostgreSQL client library (libpq) from a local PostgreSQL installation.
# Set env var PostgreSQL_ROOT to your install prefix, e.g. "C:/Program Files/PostgreSQL/16".
set(PostgreSQL_ROOT "$ENV{PostgreSQL_ROOT}" CACHE PATH "Path to PostgreSQL installation root")
find_path(LIBPQ_INCLUDE_DIR
  NAMES libpq-fe.h
  HINTS
    "${PostgreSQL_ROOT}/include"
    "C:/Program Files/PostgreSQL/16/include"
    "C:/Program Files/PostgreSQL/15/include"
    "C:/Program Files/PostgreSQL/14/include"
)
find_library(LIBPQ_LIBRARY
  NAMES libpq libpq.lib
  HINTS
    "${PostgreSQL_ROOT}/lib"
    "C:/Program Files/PostgreSQL/16/lib"
    "C:/Program Files/PostgreSQL/15/lib"
    "C:/Program Files/PostgreSQL/14/lib"
)

if (NOT LIBPQ_INCLUDE_DIR OR NOT LIBPQ_LIBRARY)
  message(FATAL_ERROR "Could not find PostgreSQL libpq. Set PostgreSQL_ROOT env var (e.g. C:/Program Files/PostgreSQL/16).")
endif()

target_include_directories(engine PUBLIC "${LIBPQ_INCLUDE_DIR}")
target_link_libraries(engine PUBLIC "${LIBPQ_LIBRARY}")

add_executable(server main.cpp)

target_link_libraries(server PRIVATE engine)
