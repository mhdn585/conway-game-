#pragma once

#include <cstdint>
#include <vector>

#include "scene/Grid.h"

namespace scene {

struct Origin {
    double x = 0.0;
    double y = 0.0;
};

struct LodGeometry {
    std::int64_t step = 1;
    Origin origin{};

    std::vector<float> minor;
    std::vector<float> major;
    std::vector<float> super;
};

[[nodiscard]] std::int64_t niceStep(double minStep) noexcept;

[[nodiscard]] std::int64_t computeStep(double unitsPerPixel, double minPx = 12.0) noexcept;

inline constexpr std::int64_t kMaxLodLinesPerAxis = 2'000'000;

[[nodiscard]] std::int64_t minStepForBudget(const Grid& grid) noexcept;

[[nodiscard]] std::int64_t stepFor(const Grid& grid, double unitsPerPixel,
                                   double minPx = 12.0) noexcept;

[[nodiscard]] LodGeometry buildLodGeometry(const Grid& grid, double unitsPerPixel,
                                          const Origin& origin, double minPx = 12.0);

inline constexpr std::int64_t kMaxLinesPerBuffer = (2'147'483'647LL - 1) / 2;

} // namespace scene
