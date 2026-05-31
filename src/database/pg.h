#pragma once

#include <libpq-fe.h>

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace umb::db::pg {

struct ConnDeleter {
  void operator()(PGconn* c) const noexcept {
    if (c) PQfinish(c);
  }
};

struct ResultDeleter {
  void operator()(PGresult* r) const noexcept {
    if (r) PQclear(r);
  }
};

using ConnPtr = std::unique_ptr<PGconn, ConnDeleter>;
using ResultPtr = std::unique_ptr<PGresult, ResultDeleter>;

class Transaction {
 public:
  explicit Transaction(PGconn* conn);
  Transaction(const Transaction&) = delete;
  Transaction& operator=(const Transaction&) = delete;
  ~Transaction();

  void Commit();

 private:
  PGconn* conn_{};
  bool committed_{false};
};

ResultPtr ExecParams(PGconn* conn, std::string_view sql,
                    const std::vector<std::string>& params);

void ExecCommand(PGconn* conn, std::string_view sql);

int Rows(const PGresult* r);

std::string Get(const PGresult* r, int row, int col);
std::int64_t GetInt64(const PGresult* r, int row, int col);

}  // namespace umb::db::pg
