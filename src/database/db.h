#pragma once

#include "database/pg.h"

#include <string>

namespace umb::db {

class Db {
 public:
  explicit Db(std::string connection_string);

  pg::ConnPtr Open() const;

 private:
  std::string connection_string_;
};

}  // namespace umb::db
