#include "api/http_server.h"

#include "api/auth_middleware.h"
#include "api/routes.h"
#include "auth/auth_service.h"
#include "billing/billing_service.h"
#include "billing/pricing.h"
#include "database/db.h"
#include "database/repositories/bill_repository.h"
#include "database/repositories/bucket_repository.h"
#include "database/repositories/object_repository.h"
#include "database/repositories/usage_repository.h"
#include "database/repositories/user_repository.h"
#include "metering/metering_service.h"
#include "storage/bucket_service.h"
#include "storage/object_service.h"

#include <httplib.h>

namespace umb::api {

HttpServer::HttpServer(const umb::utils::AppConfig& config) : config_(config) {}

void HttpServer::Run() {
  umb::db::Db db(config_.database_url);

  // Repositories
  umb::db::repo::UserRepository users_repo(db);
  umb::db::repo::BucketRepository buckets_repo(db);
  umb::db::repo::ObjectRepository objects_repo(db);
  umb::db::repo::UsageRepository usage_repo(db);
  umb::db::repo::BillRepository bills_repo(db);

  // Services
  umb::auth::AuthService auth_service(users_repo, config_);
  umb::storage::BucketService bucket_service(buckets_repo);
  umb::storage::ObjectService object_service(config_, buckets_repo, objects_repo, usage_repo);
  umb::metering::MeteringService metering_service(usage_repo, objects_repo);

  umb::billing::PricingRules pricing;
  umb::billing::BillingService billing_service(pricing, users_repo, objects_repo, usage_repo, bills_repo);

  AuthMiddleware auth(config_);

  Routes routes(config_, auth, auth_service, bucket_service, object_service, metering_service, billing_service, users_repo);

  httplib::Server server;
  routes.Register(server);

  server.listen("0.0.0.0", config_.port);
}

}  // namespace umb::api
