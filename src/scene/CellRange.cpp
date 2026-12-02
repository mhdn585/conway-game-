#include "scene/CellRange.h"

#include <algorithm>
#include <cmath>

namespace scene {

CellRange cellRangeFor(const Grid& grid, double x0, double y0, double x1,
                       double y1) noexcept {
    CellRange r;
    if (grid.empty()) {
        return r;
    }

    const double loX = std::min(x0, x1);
    const double hiX = std::max(x0, x1);
    const double loY = std::min(y0, y1);
    const double hiY = std::max(y0, y1);

    const double cols = static_cast<double>(grid.cols());
    const double rows = static_cast<double>(grid.rows());
    const double clampedLoX = std::clamp(loX, 0.0, cols);
    const double clampedHiX = std::clamp(hiX, 0.0, cols);
    const double clampedLoY = std::clamp(loY, 0.0, rows);
    const double clampedHiY = std::clamp(hiY, 0.0, rows);

    r.col0 = static_cast<std::int64_t>(std::floor(clampedLoX));
    r.col1 = std::max(r.col0, static_cast<std::int64_t>(std::ceil(clampedHiX)) - 1);
    r.fila0 = static_cast<std::int64_t>(std::floor(clampedLoY));
    r.fila1 = std::max(r.fila0, static_cast<std::int64_t>(std::ceil(clampedHiY)) - 1);

    if (hiX <= 0.0 || loX >= cols || hiY <= 0.0 || loY >= rows) {
        r.col1 = r.col0 - 1;
        r.fila1 = r.fila0 - 1;
    }
    return r;
}

} // namespace scene
