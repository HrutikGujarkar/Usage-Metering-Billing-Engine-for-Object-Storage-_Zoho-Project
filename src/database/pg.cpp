#include "database/pg.h"

#include <cassert>

namespace umb::db::pg {

static void ThrowPgError(PGconn* conn, const PGresult* res, std::string_view context) {
  const char* msg = nullptr;
  if (res) {
    msg = PQresultErrorMessage(res);
  }
  if (!msg || !*msg) {
    msg = PQerrorMessage(conn);
  }
  std::string error = std::string(context) + ": " + (msg ? msg : "unknown error");
  throw std::runtime_error(error);
}

Transaction::Transaction(PGconn* conn) : conn_(conn) {
  if (!conn_) throw std::runtime_error("Transaction: null connection");
  ExecCommand(conn_, "BEGIN");
}

Transaction::~Transaction() {
  if (!conn_ || committed_) return;
  try {
    ExecCommand(conn_, "ROLLBACK");
  } catch (...) {
    // Swallow in destructor.
  }
}

void Transaction::Commit() {
  if (!conn_) throw std::runtime_error("Transaction::Commit: null connection");
  ExecCommand(conn_, "COMMIT");
  committed_ = true;
}

ResultPtr ExecParams(PGconn* conn, std::string_view sql,
                    const std::vector<std::string>& params) {
  if (!conn) throw std::runtime_error("ExecParams: null connection");

  std::vector<const char*> values;
  values.reserve(params.size());
  for (const auto& p : params) values.push_back(p.c_str());

  PGresult* raw = PQexecParams(conn,
                              std::string(sql).c_str(),
                              static_cast<int>(params.size()),
                              nullptr,
                              values.empty() ? nullptr : values.data(),
                              nullptr,
                              nullptr,
                              0);
  ResultPtr res(raw);
  if (!res) throw std::runtime_error("PQexecParams returned null result");

  const auto status = PQresultStatus(res.get());
  if (status != PGRES_TUPLES_OK && status != PGRES_COMMAND_OK) {
    ThrowPgError(conn, res.get(), sql);
  }

  return res;
}

void ExecCommand(PGconn* conn, std::string_view sql) {
  auto res = ExecParams(conn, sql, {});
  const auto status = PQresultStatus(res.get());
  if (status != PGRES_COMMAND_OK && status != PGRES_TUPLES_OK) {
    ThrowPgError(conn, res.get(), sql);
  }
}

int Rows(const PGresult* r) {
  if (!r) return 0;
  return PQntuples(const_cast<PGresult*>(r));
}

std::string Get(const PGresult* r, int row, int col) {
  if (!r) return {};
  if (PQgetisnull(const_cast<PGresult*>(r), row, col)) return {};
  const char* v = PQgetvalue(const_cast<PGresult*>(r), row, col);
  return v ? std::string(v) : std::string();
}

std::int64_t GetInt64(const PGresult* r, int row, int col) {
  const auto s = Get(r, row, col);
  if (s.empty()) return 0;
  return std::stoll(s);
}

}  // namespace umb::db::pg
