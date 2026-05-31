#include "auth/jwt.h"

#include <nlohmann/json.hpp>

#include <bcrypt.h>

#include <chrono>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {

static std::string Base64UrlEncode(std::string_view input) {
  static constexpr char kB64[] =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string out;
  out.reserve(((input.size() + 2) / 3) * 4);

  size_t i = 0;
  while (i + 3 <= input.size()) {
    const unsigned int b0 = static_cast<unsigned char>(input[i++]);
    const unsigned int b1 = static_cast<unsigned char>(input[i++]);
    const unsigned int b2 = static_cast<unsigned char>(input[i++]);
    out.push_back(kB64[(b0 >> 2) & 0x3F]);
    out.push_back(kB64[((b0 & 0x03) << 4) | ((b1 >> 4) & 0x0F)]);
    out.push_back(kB64[((b1 & 0x0F) << 2) | ((b2 >> 6) & 0x03)]);
    out.push_back(kB64[b2 & 0x3F]);
  }

  const size_t rem = input.size() - i;
  if (rem == 1) {
    const unsigned int b0 = static_cast<unsigned char>(input[i++]);
    out.push_back(kB64[(b0 >> 2) & 0x3F]);
    out.push_back(kB64[((b0 & 0x03) << 4) & 0x3F]);
    out.push_back('=');
    out.push_back('=');
  } else if (rem == 2) {
    const unsigned int b0 = static_cast<unsigned char>(input[i++]);
    const unsigned int b1 = static_cast<unsigned char>(input[i++]);
    out.push_back(kB64[(b0 >> 2) & 0x3F]);
    out.push_back(kB64[((b0 & 0x03) << 4) | ((b1 >> 4) & 0x0F)]);
    out.push_back(kB64[((b1 & 0x0F) << 2) & 0x3F]);
    out.push_back('=');
  }

  for (auto& ch : out) {
    if (ch == '+') ch = '-';
    else if (ch == '/') ch = '_';
  }
  while (!out.empty() && out.back() == '=') out.pop_back();
  return out;
}

static int Base64UrlValue(unsigned char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+' || c == '-') return 62;
  if (c == '/' || c == '_') return 63;
  return -1;
}

static std::string Base64UrlDecode(std::string_view input) {
  // Convert to standard base64 with padding.
  std::string in(input);
  for (auto& ch : in) {
    if (ch == '-') ch = '+';
    else if (ch == '_') ch = '/';
  }
  const size_t mod = in.size() % 4;
  if (mod == 1) throw std::runtime_error("Invalid base64url");
  if (mod == 2) in.append("==");
  if (mod == 3) in.append("=");

  std::string out;
  out.reserve((in.size() / 4) * 3);

  for (size_t i = 0; i < in.size(); i += 4) {
    const int v0 = Base64UrlValue(static_cast<unsigned char>(in[i + 0]));
    const int v1 = Base64UrlValue(static_cast<unsigned char>(in[i + 1]));
    const char c2 = in[i + 2];
    const char c3 = in[i + 3];
    const int v2 = (c2 == '=') ? -1 : Base64UrlValue(static_cast<unsigned char>(c2));
    const int v3 = (c3 == '=') ? -1 : Base64UrlValue(static_cast<unsigned char>(c3));
    if (v0 < 0 || v1 < 0 || (v2 < 0 && c2 != '=') || (v3 < 0 && c3 != '=')) {
      throw std::runtime_error("Invalid base64url");
    }

    const unsigned int b0 = (static_cast<unsigned int>(v0) << 2) | (static_cast<unsigned int>(v1) >> 4);
    out.push_back(static_cast<char>(b0 & 0xFF));

    if (c2 != '=') {
      const unsigned int b1 = ((static_cast<unsigned int>(v1) & 0x0F) << 4) | (static_cast<unsigned int>(v2) >> 2);
      out.push_back(static_cast<char>(b1 & 0xFF));
    }
    if (c3 != '=') {
      const unsigned int b2 = ((static_cast<unsigned int>(v2) & 0x03) << 6) | static_cast<unsigned int>(v3);
      out.push_back(static_cast<char>(b2 & 0xFF));
    }
  }
  return out;
}

static std::vector<unsigned char> HmacSha256(std::string_view key, std::string_view data) {
  BCRYPT_ALG_HANDLE hAlg = nullptr;
  BCRYPT_HASH_HANDLE hHash = nullptr;

  NTSTATUS status = BCryptOpenAlgorithmProvider(
      &hAlg, BCRYPT_SHA256_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG);
  if (status < 0) throw std::runtime_error("BCryptOpenAlgorithmProvider failed");

  DWORD cbHashObject = 0;
  DWORD cbData = 0;
  status = BCryptGetProperty(hAlg, BCRYPT_OBJECT_LENGTH,
                            reinterpret_cast<PUCHAR>(&cbHashObject),
                            sizeof(cbHashObject), &cbData, 0);
  if (status < 0) {
    BCryptCloseAlgorithmProvider(hAlg, 0);
    throw std::runtime_error("BCryptGetProperty(BCRYPT_OBJECT_LENGTH) failed");
  }

  DWORD cbHash = 0;
  status = BCryptGetProperty(hAlg, BCRYPT_HASH_LENGTH,
                            reinterpret_cast<PUCHAR>(&cbHash), sizeof(cbHash),
                            &cbData, 0);
  if (status < 0) {
    BCryptCloseAlgorithmProvider(hAlg, 0);
    throw std::runtime_error("BCryptGetProperty(BCRYPT_HASH_LENGTH) failed");
  }

  std::vector<unsigned char> hashObject(cbHashObject);
  std::vector<unsigned char> hash(cbHash);

  status = BCryptCreateHash(hAlg, &hHash, hashObject.data(), cbHashObject,
                           reinterpret_cast<PUCHAR>(const_cast<char*>(key.data())),
                           static_cast<ULONG>(key.size()), 0);
  if (status < 0) {
    BCryptCloseAlgorithmProvider(hAlg, 0);
    throw std::runtime_error("BCryptCreateHash failed");
  }

  status = BCryptHashData(hHash,
                          reinterpret_cast<PUCHAR>(const_cast<char*>(data.data())),
                          static_cast<ULONG>(data.size()), 0);
  if (status < 0) {
    BCryptDestroyHash(hHash);
    BCryptCloseAlgorithmProvider(hAlg, 0);
    throw std::runtime_error("BCryptHashData failed");
  }

  status = BCryptFinishHash(hHash, hash.data(), cbHash, 0);
  BCryptDestroyHash(hHash);
  BCryptCloseAlgorithmProvider(hAlg, 0);
  if (status < 0) throw std::runtime_error("BCryptFinishHash failed");

  return hash;
}

static bool ConstantTimeEqual(std::string_view a, std::string_view b) {
  if (a.size() != b.size()) return false;
  unsigned char diff = 0;
  for (size_t i = 0; i < a.size(); ++i) {
    diff |= static_cast<unsigned char>(a[i]) ^ static_cast<unsigned char>(b[i]);
  }
  return diff == 0;
}

static std::string ToString(const nlohmann::json& v) {
  if (v.is_string()) return v.get<std::string>();
  if (v.is_number_integer()) return std::to_string(v.get<std::int64_t>());
  return {};
}

static std::int64_t ToInt64(const nlohmann::json& v) {
  if (v.is_number_integer()) return v.get<std::int64_t>();
  if (v.is_string()) return std::stoll(v.get<std::string>());
  return 0;
}

}  // namespace

namespace umb::auth {

std::string CreateToken(const TokenClaims& claims, const std::string& secret) {
  using namespace std::chrono;
  const auto now = system_clock::now();
  const auto iat = duration_cast<seconds>(now.time_since_epoch()).count();
  const auto exp = duration_cast<seconds>((now + hours(24)).time_since_epoch()).count();

  nlohmann::json header = { {"alg", "HS256"}, {"typ", "JWT"} };
  nlohmann::json payload = {
      {"user_id", std::to_string(claims.user_id)},
      {"username", claims.username},
      {"role", claims.role.empty() ? "user" : claims.role},
      {"iat", iat},
      {"exp", exp},
  };

  const std::string header_b64 = Base64UrlEncode(header.dump());
  const std::string payload_b64 = Base64UrlEncode(payload.dump());
  const std::string signing_input = header_b64 + "." + payload_b64;
  const auto sig_bytes = HmacSha256(secret, signing_input);
  const std::string sig_b64 = Base64UrlEncode(std::string_view(
      reinterpret_cast<const char*>(sig_bytes.data()), sig_bytes.size()));
  return signing_input + "." + sig_b64;
}

TokenClaims VerifyToken(const std::string& token, const std::string& secret) {
  const auto p1 = token.find('.');
  if (p1 == std::string::npos) throw std::runtime_error("Invalid token");
  const auto p2 = token.find('.', p1 + 1);
  if (p2 == std::string::npos) throw std::runtime_error("Invalid token");

  const std::string_view header_b64(token.data(), p1);
  const std::string_view payload_b64(token.data() + p1 + 1, p2 - (p1 + 1));
  const std::string_view sig_b64(token.data() + p2 + 1, token.size() - (p2 + 1));

  const std::string signing_input = std::string(header_b64) + "." + std::string(payload_b64);
  const auto expected_sig = HmacSha256(secret, signing_input);
  const std::string expected_sig_b64 = Base64UrlEncode(std::string_view(
      reinterpret_cast<const char*>(expected_sig.data()), expected_sig.size()));
  if (!ConstantTimeEqual(expected_sig_b64, sig_b64)) {
    throw std::runtime_error("Invalid token signature");
  }

  const auto header_json = nlohmann::json::parse(Base64UrlDecode(header_b64));
  if (header_json.value("typ", "") != "JWT" || header_json.value("alg", "") != "HS256") {
    throw std::runtime_error("Invalid token header");
  }

  const auto payload_json = nlohmann::json::parse(Base64UrlDecode(payload_b64));
  const auto now = std::chrono::duration_cast<std::chrono::seconds>(
                       std::chrono::system_clock::now().time_since_epoch())
                       .count();
  const auto exp = payload_json.value("exp", static_cast<std::int64_t>(0));
  if (exp != 0 && now >= exp) throw std::runtime_error("Token expired");

  TokenClaims c;
  c.user_id = ToInt64(payload_json.value("user_id", nlohmann::json{}));
  c.username = ToString(payload_json.value("username", nlohmann::json{}));
  c.role = ToString(payload_json.value("role", nlohmann::json{}));
  if (c.role.empty()) c.role = "user";
  if (c.user_id <= 0 || c.username.empty()) throw std::runtime_error("Invalid token payload");
  return c;
}

}  // namespace umb::auth
