#pragma once

namespace app {

class SignalHandler {
public:
    static void install();

    static void reset() noexcept;

    [[nodiscard]] static bool interrupted() noexcept;
};

} // namespace app
