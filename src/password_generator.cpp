#include "password_generator.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>

#include <array>
#include <string_view>

namespace vault {

RandomSourceError::RandomSourceError()
    : std::runtime_error("Windows secure random source unavailable")
{
}

std::string generatePassword(std::size_t length)
{
    constexpr std::string_view alphabet =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!@#$%^&*";
    if (length < 20 || length > 128) {
        throw std::invalid_argument("Unsupported password length");
    }

    constexpr auto limit = 256 - (256 % alphabet.size());
    std::array<unsigned char, 128> randomBytes{};
    std::string password;
    password.reserve(length);

    while (password.size() < length) {
        const auto status = BCryptGenRandom(nullptr, randomBytes.data(),
            static_cast<ULONG>(randomBytes.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
        if (status < 0) {
            SecureZeroMemory(randomBytes.data(), randomBytes.size());
            SecureZeroMemory(password.data(), password.size());
            throw RandomSourceError();
        }
        for (const auto byte : randomBytes) {
            if (byte < limit) {
                password.push_back(alphabet[byte % alphabet.size()]);
                if (password.size() == length) {
                    break;
                }
            }
        }
    }

    SecureZeroMemory(randomBytes.data(), randomBytes.size());
    return password;
}

}
