#include "life/PopulationGeometry.h"

#include <algorithm>
#include <cmath>

namespace life {

namespace {

std::int64_t ceilDiv(std::int64_t a, std::int64_t b) noexcept {
    return a / b + (a % b != 0 ? 1 : 0);
}

std::uint64_t blockKey(std::int64_t bx, std::int64_t by) noexcept {
    return (static_cast<std::uint64_t>(bx) << 32) | static_cast<std::uint64_t>(by);
}

} // namespace

std::int64_t computePopulationStride(double unitsPerPixel,
                                    const scene::CellRange& visible) noexcept {
    const bool valid = (unitsPerPixel > 0.0 && std::isfinite(unitsPerPixel));
    std::int64_t stride =
        valid ? std::max<std::int64_t>(1, static_cast<std::int64_t>(std::ceil(unitsPerPixel *
                                                                              kPointMinPx)))
              : 1;

    if (!scene::isEmpty(visible)) {
        const std::int64_t nCol = visible.col1 - visible.col0 + 1;
        const std::int64_t nFila = visible.fila1 - visible.fila0 + 1;
        while (true) {
            const std::int64_t anclasCol = ceilDiv(nCol, stride) + 1;
            const std::int64_t anclasFila = ceilDiv(nFila, stride) + 1;
            if (anclasCol <= kMaxPointsPerUpload / anclasFila) {
                break;
            }
            stride *= 2;
        }
    }
    return stride;
}

double populationQuadWidth(double unitsPerPixel, std::int64_t stride) noexcept {
    const double upp =
        (unitsPerPixel > 0.0 && std::isfinite(unitsPerPixel)) ? unitsPerPixel : 1.0;
    return std::min(static_cast<double>(std::max<std::int64_t>(1, stride)),
                    std::max(upp * kPointMinPx, 1.0));
}

std::vector<float> buildPopulationGeometry(const scene::Grid& grid, const scene::Origin& origin,
                                           const std::vector<CellKey>& population,
                                           const scene::CellRange& visible, std::int64_t stride,
                                           double unitsPerPixel) {
    std::vector<float> out;
    if (grid.empty() || scene::isEmpty(visible) || population.empty()) {
        return out;
    }
    const std::int64_t s = std::max<std::int64_t>(1, stride);
    const double ancho = populationQuadWidth(unitsPerPixel, s);

    const auto emitRect = [&](std::int64_t col, std::int64_t fila, double anchoC,
                              double altoC) {
        const double cx0 = static_cast<double>(col) - origin.x;
        const double cx1 = static_cast<double>(col) + anchoC - origin.x;
        const double cy0 = static_cast<double>(fila) - origin.y;
        const double cy1 = static_cast<double>(fila) + altoC - origin.y;
        const float x0 = static_cast<float>(cx0);
        const float x1 = static_cast<float>(cx1);
        const float y0 = static_cast<float>(cy0);
        const float y1 = static_cast<float>(cy1);
        out.insert(out.end(), {x0, y0, x1, y0, x1, y1,
                               x0, y0, x1, y1, x0, y1});
    };

    const auto emitBlock = [&](std::int64_t col, std::int64_t fila) {
        emitRect(col, fila, std::min(ancho, static_cast<double>(grid.cols() - col)),
                 std::min(ancho, static_cast<double>(grid.rows() - fila)));
    };

    const std::int64_t colLo = (visible.col0 / s) * s;
    const std::int64_t colHi = std::min(grid.cols() - 1, (visible.col1 / s + 1) * s - 1);
    const std::int64_t filaLo = (visible.fila0 / s) * s;
    const std::int64_t filaHi = std::min(grid.rows() - 1, (visible.fila1 / s + 1) * s - 1);

    const auto begin = std::lower_bound(population.begin(), population.end(),
                                        packCell(colLo, 0));
    const auto end = std::lower_bound(population.begin(), population.end(),
                                      packCell(colHi + 1, 0));

    if (s == 1) {
        out.reserve(static_cast<std::size_t>(
                        std::min<std::int64_t>(std::distance(begin, end), kMaxPointsPerUpload)) *
                    12u);
        for (auto it = begin; it != end; ++it) {
            const std::int64_t fila = cellRow(*it);
            if (fila < visible.fila0 || fila > visible.fila1) {
                continue;
            }
            emitBlock(cellCol(*it), fila);
        }
        return out;
    }

    std::vector<std::uint64_t> bloques;
    for (auto it = begin; it != end; ++it) {
        const std::int64_t fila = cellRow(*it);
        if (fila < filaLo || fila > filaHi) {
            continue;
        }
        bloques.push_back(blockKey(cellCol(*it) / s, fila / s));
    }
    std::sort(bloques.begin(), bloques.end());
    bloques.erase(std::unique(bloques.begin(), bloques.end()), bloques.end());
    out.reserve(bloques.size() * 12u);
    for (const std::uint64_t b : bloques) {
        const std::int64_t ax = static_cast<std::int64_t>(b >> 32) * s;
        const std::int64_t ay = static_cast<std::int64_t>(b & 0xFFFFFFFFULL) * s;
        emitBlock(ax, ay);
    }
    return out;
}

} // namespace life
