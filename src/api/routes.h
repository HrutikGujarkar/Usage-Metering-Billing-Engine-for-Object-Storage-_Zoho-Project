#pragma once

#include "api/auth_middleware.h"
#include "auth/auth_service.h"
#include "billing/billing_service.h"
#include "metering/metering_service.h"
#include "storage/bucket_service.h"
#include "storage/object_service.h"
#include "utils/config.h"

#include <httplib.h>

namespace umb::api {

class Routes {
 public:
  Routes(const umb::utils::AppConfig& config, AuthMiddleware auth, umb::auth::AuthService auth_service,
         umb::storage::BucketService bucket_service, umb::storage::ObjectService object_service,
         umb::metering::MeteringService metering_service, umb::billing::BillingService billing_service,
         const umb::db::repo::UserRepository& users_repo);

  void Register(httplib::Server& server);

 private:
  const umb::utils::AppConfig& config_;
  AuthMiddleware auth_;
  umb::auth::AuthService auth_service_;
  umb::storage::BucketService bucket_service_;
  umb::storage::ObjectService object_service_;
  umb::metering::MeteringService metering_service_;
  umb::billing::BillingService billing_service_;
  const umb::db::repo::UserRepository& users_repo_;
};

}  // namespace umb::api
