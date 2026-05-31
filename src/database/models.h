#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

namespace umb::db {

struct User {
  std::int64_t user_id{};
  std::string username;
  std::string email;
  std::string password_hash;
};

struct Bucket {
  std::int64_t bucket_id{};
  std::int64_t user_id{};
  std::string bucket_name;
  std::chrono::system_clock::time_point created_at{};
};

struct ObjectMetadata {
  std::int64_t object_id{};
  std::int64_t bucket_id{};
  std::string filename;
  std::int64_t size_bytes{};
  std::chrono::system_clock::time_point upload_time{};
  std::optional<std::chrono::system_clock::time_point> deleted_at;
};

enum class OperationType {
  Upload,
  Download,
  Delete
};

inline std::string ToString(OperationType op) {
  switch (op) {
    case OperationType::Upload: return "UPLOAD";
    case OperationType::Download: return "DOWNLOAD";
    case OperationType::Delete: return "DELETE";
  }
  return "UNKNOWN";
}

struct UsageRecord {
  std::int64_t record_id{};
  std::int64_t user_id{};
  std::string operation_type;
  std::int64_t bytes_used{};
  std::chrono::system_clock::time_point timestamp{};
};

struct Bill {
  std::int64_t bill_id{};
  std::int64_t user_id{};
  std::string billing_month; // YYYY-MM
  double storage_cost_inr{};
  double operation_cost_inr{};
  double total_cost_inr{};
  std::chrono::system_clock::time_point generated_at{};
};

}  // namespace umb::db
