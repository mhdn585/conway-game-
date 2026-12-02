#pragma once

#include <atomic>
#include <cstdint>

namespace app {

enum class SimStatus : int {
    Running = 0,
    Paused = 1,
    Finished = 2,
    Capped = 3,
};

struct SimControls {
    std::atomic<bool> paused{false};
    std::atomic<int> speedX{1};
    std::atomic<bool> stepOnce{false};
    std::atomic<bool> clearRequested{false};

    std::atomic<std::uint64_t> generation{0};
    std::atomic<std::uint64_t> living{0};
    std::atomic<int> status{static_cast<int>(SimStatus::Running)};
};

} // namespace app
