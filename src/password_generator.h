#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>

namespace vault {

class RandomSourceError final : public std::runtime_error {
public:
    RandomSourceError();
};

[[nodiscard]] std::string generatePassword(std::size_t length);

}
