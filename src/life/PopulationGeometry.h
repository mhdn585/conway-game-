#pragma once

#include <cstdint>
#include <vector>

#include "life/GameOfLife.h"
#include "scene/CellRange.h"
#include "scene/Grid.h"
#include "scene/GridLod.h"

namespace life {

inline constexpr std::int64_t kMaxPointsPerUpload = 2'000'000;

inline constexpr double kPointMinPx = 1.0;

[[nodiscard]] std::int64_t computePopulationStride(double unitsPerPixel,
                                                  const scene::CellRange& visible) noexcept;

[[nodiscard]] double populationQuadWidth(double unitsPerPixel, std::int64_t stride) noexcept;

[[nodiscard]] std::vector<float> buildPopulationGeometry(
    const scene::Grid& grid, const scene::Origin& origin,
    const std::vector<CellKey>& population, const scene::CellRange& visible,
    std::int64_t stride, double unitsPerPixel);

} // namespace life
