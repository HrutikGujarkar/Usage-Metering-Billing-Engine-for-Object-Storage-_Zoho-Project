#include "utils/time.h"

#include <iomanip>
#include <sstream>
#include <stdexcept>

#ifdef _WIN32
  #define timegm _mkgmtime
#endif

namespace umb::utils {

std::string ToRfc3339(std::chrono::system_clock::time_point tp) {
  std::time_t t = std::chrono::system_clock::to_time_t(tp);
  std::tm tm{};
#ifdef _WIN32
  gmtime_s(&tm, &t);
#else
  gmtime_r(&t, &tm);
#endif
  std::ostringstream oss;
  oss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
  return oss.str();
}

std::chrono::system_clock::time_point ParseRfc3339(const std::string& s) {
  // Minimal parser for YYYY-MM-DDTHH:MM:SSZ
  std::tm tm{};
  std::istringstream iss(s);
  iss >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
  if (iss.fail()) {
    throw std::runtime_error("Invalid RFC3339 timestamp");
  }
  const std::time_t t = timegm(&tm);
  return std::chrono::system_clock::from_time_t(t);
}

YearMonth ParseYearMonth(const std::string& s) {
  if (s.size() != 7 || s[4] != '-') {
    throw std::runtime_error("Invalid month format; expected YYYY-MM");
  }
  const int y = std::stoi(s.substr(0, 4));
  const int m = std::stoi(s.substr(5, 2));
  if (m < 1 || m > 12) {
    throw std::runtime_error("Invalid month value");
  }
  return YearMonth{y, m};
}

static bool IsLeap(int y) {
  return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

static int DaysInMonth(int y, int m) {
  static const int dim[] = {31,28,31,30,31,30,31,31,30,31,30,31};
  if (m == 2) return IsLeap(y) ? 29 : 28;
  return dim[m-1];
}

std::chrono::system_clock::time_point MonthStartUtc(const YearMonth& ym) {
  std::tm tm{};
  tm.tm_year = ym.year - 1900;
  tm.tm_mon = ym.month - 1;
  tm.tm_mday = 1;
  tm.tm_hour = 0;
  tm.tm_min = 0;
  tm.tm_sec = 0;
  const std::time_t t = timegm(&tm);
  return std::chrono::system_clock::from_time_t(t);
}

std::chrono::system_clock::time_point MonthEndUtcExclusive(const YearMonth& ym) {
  std::tm tm{};
  tm.tm_year = ym.year - 1900;
  tm.tm_mon = ym.month - 1;
  tm.tm_mday = DaysInMonth(ym.year, ym.month);
  tm.tm_hour = 23;
  tm.tm_min = 59;
  tm.tm_sec = 59;
  const std::time_t last = timegm(&tm);
  return std::chrono::system_clock::from_time_t(last) + std::chrono::seconds(1);
}

}  // namespace umb::utils
