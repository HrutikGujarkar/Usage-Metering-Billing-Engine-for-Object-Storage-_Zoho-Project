#include "database/db.h"

#include <stdexcept>

namespace umb::db {

Db::Db(std::string connection_string) : connection_string_(std::move(connection_string)) {}

pg::ConnPtr Db::Open() const {
  pg::ConnPtr conn(PQconnectdb(connection_string_.c_str()));
  if (!conn) throw std::runtime_error("PQconnectdb returned null");
  if (PQstatus(conn.get()) != CONNECTION_OK) {
    const char* msg = PQerrorMessage(conn.get());
    throw std::runtime_error(std::string("PostgreSQL connection failed: ") + (msg ? msg : "unknown"));
  }
  return conn;
}

}  // namespace umb::db
