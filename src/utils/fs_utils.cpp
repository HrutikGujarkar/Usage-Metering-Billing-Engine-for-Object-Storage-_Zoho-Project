#include "utils/fs_utils.h"

#include <stdexcept>

namespace umb::utils {

static bool ContainsTraversal(const std::string& s) {
  return s.find("..") != std::string::npos || s.find('/') != std::string::npos || s.find('\\') != std::string::npos;
}

std::filesystem::path SafeJoin(const std::filesystem::path& base, const std::string& child) {
  if (child.empty() || ContainsTraversal(child)) {
    throw std::runtime_error("Invalid path segment");
  }
  auto p = base / child;
  // Normalize and check it is still under base
  p = std::filesystem::weakly_canonical(p);
  const auto b = std::filesystem::weakly_canonical(base);

  auto pb = p.native();
  auto bb = b.native();
  if (pb.size() < bb.size() || pb.compare(0, bb.size(), bb) != 0) {
    throw std::runtime_error("Path traversal detected");
  }
  return p;
}

void EnsureDirExists(const std::filesystem::path& p) {
  std::error_code ec;
  std::filesystem::create_directories(p, ec);
  if (ec) {
    throw std::runtime_error("Failed to create directory");
  }
}

}  // namespace umb::utils
