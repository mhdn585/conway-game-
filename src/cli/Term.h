#pragma once

#include <string>
#include <string_view>

namespace cli {

[[nodiscard]] bool colorEnabled();

[[nodiscard]] std::string style(std::string_view text, std::string_view sgr);

} // namespace cli
