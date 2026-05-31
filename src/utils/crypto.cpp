#include "utils/crypto.h"

#include <bcrypt.h>

#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace umb::utils {

static std::string HexEncode(const std::vector<unsigned char>& data) {
  std::ostringstream oss;
  for (auto b : data) {
    oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(b);
  }
  return oss.str();
}

static std::vector<unsigned char> HexDecode(const std::string& s) {
  if (s.size() % 2 != 0) throw std::runtime_error("Invalid hex");
  std::vector<unsigned char> out(s.size() / 2);
  for (size_t i = 0; i < out.size(); ++i) {
    unsigned int v;
    std::stringstream ss;
    ss << std::hex << s.substr(i * 2, 2);
    ss >> v;
    out[i] = static_cast<unsigned char>(v);
  }
  return out;
}

std::string HashPasswordPbkdf2(const std::string& password) {
  constexpr int iterations = 120000;
  constexpr int salt_len = 16;
  constexpr int dk_len = 32;

  std::vector<unsigned char> salt(salt_len);
  NTSTATUS status = BCryptGenRandom(nullptr, salt.data(), salt_len, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
  if (status < 0) throw std::runtime_error("BCryptGenRandom failed");

  BCRYPT_ALG_HANDLE hAlg = nullptr;
  status = BCryptOpenAlgorithmProvider(
      &hAlg, BCRYPT_SHA256_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG);
  if (status < 0) throw std::runtime_error("BCryptOpenAlgorithmProvider failed");

  std::vector<unsigned char> dk(dk_len);
  status = BCryptDeriveKeyPBKDF2(
      hAlg,
      reinterpret_cast<PUCHAR>(const_cast<char*>(password.data())),
      static_cast<ULONG>(password.size()),
      salt.data(), salt_len,
      iterations,
      dk.data(), dk_len,
      0);
  BCryptCloseAlgorithmProvider(hAlg, 0);
  if (status < 0) throw std::runtime_error("BCryptDeriveKeyPBKDF2 failed");

  return "pbkdf2_sha256$" + std::to_string(iterations) + "$" + HexEncode(salt) + "$" +
         HexEncode(dk);
}

bool VerifyPasswordPbkdf2(const std::string& password, const std::string& stored) {
  // Format: pbkdf2_sha256$<iter>$<salt_hex>$<dk_hex>
  const std::string prefix = "pbkdf2_sha256$";
  if (stored.rfind(prefix, 0) != 0) return false;

  const auto rest = stored.substr(prefix.size());
  const auto p1 = rest.find('$');
  if (p1 == std::string::npos) return false;
  const auto p2 = rest.find('$', p1 + 1);
  if (p2 == std::string::npos) return false;

  const int iterations = std::stoi(rest.substr(0, p1));
  const auto salt_hex = rest.substr(p1 + 1, p2 - (p1 + 1));
  const auto dk_hex = rest.substr(p2 + 1);

  auto salt = HexDecode(salt_hex);
  auto expected = HexDecode(dk_hex);

  BCRYPT_ALG_HANDLE hAlg = nullptr;
  NTSTATUS status = BCryptOpenAlgorithmProvider(
      &hAlg, BCRYPT_SHA256_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG);
  if (status < 0) return false;

  std::vector<unsigned char> dk(expected.size());
  status = BCryptDeriveKeyPBKDF2(
      hAlg,
      reinterpret_cast<PUCHAR>(const_cast<char*>(password.data())),
      static_cast<ULONG>(password.size()),
      salt.data(), static_cast<ULONG>(salt.size()),
      iterations,
      dk.data(), static_cast<ULONG>(dk.size()),
      0);
  BCryptCloseAlgorithmProvider(hAlg, 0);
  if (status < 0) return false;

  // Constant-time compare
  if (dk.size() != expected.size()) return false;
  unsigned char diff = 0;
  for (size_t i = 0; i < dk.size(); ++i) diff |= (dk[i] ^ expected[i]);
  return diff == 0;
}

}  // namespace umb::utils
