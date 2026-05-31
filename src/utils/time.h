#pragma once

#include <chrono>
#include <string>

namespace umb::utils {

std::string ToRfc3339(std::chrono::system_clock::time_point tp);
std::chrono::system_clock::time_point ParseRfc3339(const std::string& s);

struct YearMonth {
  int year;
  int month; // 1-12
};

YearMonth ParseYearMonth(const std::string& s); // YYYY-MM
std::chrono::system_clock::time_point MonthStartUtc(const YearMonth& ym);
std::chrono::system_clock::time_point MonthEndUtcExclusive(const YearMonth& ym);

}  // namespace umb::utils
