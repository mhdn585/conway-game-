#include "cli/Term.h"

#include <cstdlib>

#include <unistd.h>

namespace cli {

bool colorEnabled() {
    const char* noColor = std::getenv("NO_COLOR");
    if (noColor != nullptr && noColor[0] != '\0') {
        return false;
    }
    return isatty(STDOUT_FILENO) != 0;
}

std::string style(std::string_view text, std::string_view sgr) {
    if (!colorEnabled()) {
        return std::string{text};
    }
    std::string out;
    out.reserve(text.size() + sgr.size() + 6);
    out += "\x1b[";
    out += sgr;
    out += 'm';
    out += text;
    out += "\x1b[m";
    return out;
}

} // namespace cli
