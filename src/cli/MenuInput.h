#pragma once

#include <cstdint>
#include <string_view>

namespace cli {

enum class MenuAnswer {
    Play,
    Quit,
    Invalid,
};

[[nodiscard]] MenuAnswer parseMenuAnswer(std::string_view text) noexcept;

class MenuInput {
public:
    bool readPlayPrompt(std::int64_t rows, std::int64_t cols);
};

} // namespace cli
