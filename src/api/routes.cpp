#include "api/routes.h"

#include "utils/time.h"

#include <nlohmann/json.hpp>

#include <stdexcept>

namespace umb::api {

using nlohmann::json;

static void WriteJson(httplib::Response& res, int status, const json& body) {
  res.status = status;
  res.set_header("Content-Type", "application/json");
  res.set_content(body.dump(), "application/json");
}

static void WriteError(httplib::Response& res, int status, const std::string& msg) {
  WriteJson(res, status, json{{"error", msg}});
}

Routes::Routes(const umb::utils::AppConfig& config, AuthMiddleware auth, umb::auth::AuthService auth_service,
               umb::storage::BucketService bucket_service, umb::storage::ObjectService object_service,
               umb::metering::MeteringService metering_service, umb::billing::BillingService billing_service,
               const umb::db::repo::UserRepository& users_repo)
    : config_(config),
      auth_(std::move(auth)),
      auth_service_(std::move(auth_service)),
      bucket_service_(std::move(bucket_service)),
      object_service_(std::move(object_service)),
      metering_service_(std::move(metering_service)),
      billing_service_(std::move(billing_service)),
      users_repo_(users_repo) {}

void Routes::Register(httplib::Server& server) {
  server.Get("/health", [](const httplib::Request&, httplib::Response& res) {
    WriteJson(res, 200, json{{"status", "ok"}});
  });

  server.Post("/auth/register", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      const auto j = json::parse(req.body);
      const auto u = auth_service_.Register(j.at("username").get<std::string>(), j.at("email").get<std::string>(),
                                           j.at("password").get<std::string>());
      WriteJson(res, 201, json{{"user_id", u.user_id}, {"username", u.username}, {"email", u.email}});
    } catch (const std::exception& ex) {
      WriteError(res, 400, ex.what());
    }
  });

  server.Post("/auth/login", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      const auto j = json::parse(req.body);
      const auto token = auth_service_.Login(j.at("username").get<std::string>(), j.at("password").get<std::string>());
      WriteJson(res, 200, json{{"token", token}});
    } catch (const std::exception& ex) {
      WriteError(res, 401, ex.what());
    }
  });

  server.Post("/buckets", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      const auto ctx = auth_.RequireUser(req);
      const auto j = json::parse(req.body);
      const auto bucket = bucket_service_.CreateBucket(ctx.user_id, j.at("bucket_name").get<std::string>());
      WriteJson(res, 201, json{{"bucket_id", bucket.bucket_id}, {"bucket_name", bucket.bucket_name}});
    } catch (const std::exception& ex) {
      WriteError(res, 400, ex.what());
    }
  });

  server.Get("/buckets", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      const auto ctx = auth_.RequireUser(req);
      const auto buckets = bucket_service_.ListBuckets(ctx.user_id);
      json arr = json::array();
      for (const auto& b : buckets) {
        arr.push_back(json{{"bucket_id", b.bucket_id}, {"bucket_name", b.bucket_name}});
      }
      WriteJson(res, 200, json{{"buckets", arr}});
    } catch (const std::exception& ex) {
      WriteError(res, 401, ex.what());
    }
  });

  // Objects: key is a single segment here (no slashes) for safety.
  server.Put(R"(/buckets/([^/]+)/objects/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      const auto ctx = auth_.RequireUser(req);
      const std::string bucket = req.matches[1];
      const std::string key = req.matches[2];
      const auto meta = object_service_.Upload(ctx.user_id, bucket, key, req.body);
      WriteJson(res, 201, json{{"object_id", meta.object_id}, {"filename", meta.filename}, {"size_bytes", meta.size_bytes}});
    } catch (const std::exception& ex) {
      WriteError(res, 400, ex.what());
    }
  });

  server.Get(R"(/buckets/([^/]+)/objects/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      const auto ctx = auth_.RequireUser(req);
      const std::string bucket = req.matches[1];
      const std::string key = req.matches[2];
      const auto dl = object_service_.Download(ctx.user_id, bucket, key);
      res.status = 200;
      res.set_header("Content-Type", "application/octet-stream");
      res.set_header("Content-Disposition", "attachment; filename=\"" + dl.filename + "\"");
      res.set_content(dl.bytes, "application/octet-stream");
    } catch (const std::exception& ex) {
      WriteError(res, 404, ex.what());
    }
  });

  server.Delete(R"(/buckets/([^/]+)/objects/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      const auto ctx = auth_.RequireUser(req);
      const std::string bucket = req.matches[1];
      const std::string key = req.matches[2];
      object_service_.Delete(ctx.user_id, bucket, key);
      WriteJson(res, 200, json{{"deleted", true}});
    } catch (const std::exception& ex) {
      WriteError(res, 404, ex.what());
    }
  });

  server.Get(R"(/buckets/([^/]+)/objects)", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      const auto ctx = auth_.RequireUser(req);
      const std::string bucket = req.matches[1];
      const auto objs = object_service_.List(ctx.user_id, bucket);
      json arr = json::array();
      for (const auto& o : objs) {
        arr.push_back(json{{"object_id", o.object_id}, {"filename", o.filename}, {"size_bytes", o.size_bytes}});
      }
      WriteJson(res, 200, json{{"objects", arr}});
    } catch (const std::exception& ex) {
      WriteError(res, 400, ex.what());
    }
  });

  server.Get("/usage", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      const auto ctx = auth_.RequireUser(req);
      const auto from = umb::utils::ParseRfc3339(req.get_param_value("from"));
      const auto to = umb::utils::ParseRfc3339(req.get_param_value("to"));

      const auto summary = metering_service_.GetSummary(ctx.user_id, from, to);
      const auto storage_mb = metering_service_.GetCurrentStorageMb(ctx.user_id);

      WriteJson(res, 200, json{{"storage_mb", storage_mb},
                              {"upload_count", summary.upload_count},
                              {"download_count", summary.download_count},
                              {"delete_count", summary.delete_count},
                              {"upload_bytes", summary.upload_bytes},
                              {"download_bytes", summary.download_bytes},
                              {"delete_bytes", summary.delete_bytes}});
    } catch (const std::exception& ex) {
      WriteError(res, 400, ex.what());
    }
  });

  server.Post("/billing/generate", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      const auto ctx = auth_.RequireUser(req);
      const auto month = req.get_param_value("month");
      const auto bill = billing_service_.GenerateMonthlyBill(ctx.user_id, month);
      WriteJson(res, 200, json{{"billing_month", bill.billing_month}, {"storage_cost", bill.storage_cost_inr},
                              {"operation_cost", bill.operation_cost_inr}, {"total_cost", bill.total_cost_inr}});
    } catch (const std::exception& ex) {
      WriteError(res, 400, ex.what());
    }
  });

  server.Get("/billing", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      const auto ctx = auth_.RequireUser(req);
      const auto month = req.get_param_value("month");
      const auto bill = billing_service_.GetBill(ctx.user_id, month);
      if (!bill.has_value()) {
        WriteError(res, 404, "Bill not found");
        return;
      }
      WriteJson(res, 200, json{{"billing_month", bill->billing_month}, {"storage_cost", bill->storage_cost_inr},
                              {"operation_cost", bill->operation_cost_inr}, {"total_cost", bill->total_cost_inr}});
    } catch (const std::exception& ex) {
      WriteError(res, 400, ex.what());
    }
  });

  // Admin endpoints
  server.Get("/admin/users", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      (void)auth_.RequireAdmin(req);
      const auto users = users_repo_.ListAll();
      json arr = json::array();
      for (const auto& u : users) {
        arr.push_back(json{{"user_id", u.user_id}, {"username", u.username}, {"email", u.email}});
      }
      WriteJson(res, 200, json{{"users", arr}});
    } catch (const std::exception& ex) {
      WriteError(res, 403, ex.what());
    }
  });

  server.Post("/admin/billing/generate", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      (void)auth_.RequireAdmin(req);
      const auto month = req.get_param_value("month");
      const auto generated = billing_service_.GenerateForAllUsers(month);
      WriteJson(res, 200, json{{"generated", generated}});
    } catch (const std::exception& ex) {
      WriteError(res, 400, ex.what());
    }
  });

  server.Get("/admin/usage", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      (void)auth_.RequireAdmin(req);
      const auto user_id = std::stoll(req.get_param_value("user_id"));
      const auto from = umb::utils::ParseRfc3339(req.get_param_value("from"));
      const auto to = umb::utils::ParseRfc3339(req.get_param_value("to"));

      const auto summary = metering_service_.GetSummary(user_id, from, to);
      const auto storage_mb = metering_service_.GetCurrentStorageMb(user_id);

      WriteJson(res, 200, json{{"user_id", user_id},
                              {"storage_mb", storage_mb},
                              {"upload_count", summary.upload_count},
                              {"download_count", summary.download_count},
                              {"delete_count", summary.delete_count},
                              {"upload_bytes", summary.upload_bytes},
                              {"download_bytes", summary.download_bytes},
                              {"delete_bytes", summary.delete_bytes}});
    } catch (const std::exception& ex) {
      WriteError(res, 400, ex.what());
    }
  });

  server.Get("/admin/bills", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      (void)auth_.RequireAdmin(req);
      const auto user_id = std::stoll(req.get_param_value("user_id"));
      const auto month = req.get_param_value("month");
      const auto bill = billing_service_.GetBill(user_id, month);
      if (!bill.has_value()) {
        WriteError(res, 404, "Bill not found");
        return;
      }
      WriteJson(res, 200, json{{"user_id", user_id},
                              {"billing_month", bill->billing_month},
                              {"storage_cost", bill->storage_cost_inr},
                              {"operation_cost", bill->operation_cost_inr},
                              {"total_cost", bill->total_cost_inr}});
    } catch (const std::exception& ex) {
      WriteError(res, 400, ex.what());
    }
  });
}

}  // namespace umb::api
