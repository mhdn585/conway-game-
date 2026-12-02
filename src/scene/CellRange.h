#pragma once

#include <cstdint>

#include "scene/Grid.h"

namespace scene {

struct CellRange {
    std::int64_t col0 = 0;
    std::int64_t col1 = -1;
    std::int64_t fila0 = 0;
    std::int64_t fila1 = -1;
};

[[nodiscard]] constexpr bool isEmpty(const CellRange& r) noexcept {
    return r.col1 < r.col0 || r.fila1 < r.fila0;
}

[[nodiscard]] CellRange cellRangeFor(const Grid& grid, double x0, double y0, double x1,
                                     double y1) noexcept;

} // namespace scene
