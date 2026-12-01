#include "password_generator.h"

#include <array>
#include <iostream>
#include <string_view>

int main()
{
    constexpr std::string_view alphabet =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!@#$%^&*";
    for (const auto length : std::array<std::size_t, 3>{20, 32, 128}) {
        const auto password = vault::generatePassword(length);
        if (password.size() != length || password.find_first_not_of(alphabet) != std::string::npos) {
            std::cerr << "Invalid generated password length or character\n";
            return 1;
        }
    }

    for (const auto length : std::array<std::size_t, 2>{19, 129}) {
        try {
            static_cast<void>(vault::generatePassword(length));
            std::cerr << "Invalid length was accepted\n";
            return 1;
        } catch (const std::invalid_argument&) {
        }
    }
}
