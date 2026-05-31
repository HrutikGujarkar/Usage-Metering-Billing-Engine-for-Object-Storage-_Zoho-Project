#pragma once

#include <string>

namespace umb::utils {

std::string HashPasswordPbkdf2(const std::string& password);
bool VerifyPasswordPbkdf2(const std::string& password, const std::string& stored);

}  // namespace umb::utils
