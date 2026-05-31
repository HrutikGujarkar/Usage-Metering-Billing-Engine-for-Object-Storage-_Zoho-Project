#pragma once

#include <filesystem>
#include <string>

namespace umb::utils {

std::filesystem::path SafeJoin(const std::filesystem::path& base, const std::string& child);
void EnsureDirExists(const std::filesystem::path& p);

}  // namespace umb::utils
