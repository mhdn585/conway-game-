#include "scene/GridLod.h"

#include <algorithm>
#include <cmath>

namespace scene {

namespace {

constexpr std::int64_t kStepCeiling = 2'000'000'000'000LL;

constexpr double kRelEps = 1e-9;

float local(std::int64_t world, const Origin& origin, bool onX) noexcept {
    return static_cast<float>(static_cast<double>(world) - (onX ? origin.x : origin.y));
}

void insertLine(std::vector<float>& out, bool vertical, std::int64_t pos, std::int64_t length,
                const Origin& origin) {
    const float fixed = local(pos, origin, vertical);
    const float start = local(0, origin, !vertical);
    const float end = local(length, origin, !vertical);
    if (vertical) {
        out.insert(out.end(), {fixed, start, fixed, end});
    } else {
        out.insert(out.end(), {start, fixed, end, fixed});
    }
}

void addAxis(std::vector<float>& minor, std::vector<float>& major, std::vector<float>& super,
             bool vertical, std::int64_t extent, std::int64_t length, std::int64_t step,
             const Origin& origin) {
    const std::int64_t s5 = 5 * step;
    const std::int64_t s25 = 25 * step;

    for (std::int64_t pos = 0; pos <= extent; pos += step) {
        if (pos == extent || pos % s25 == 0) {
            insertLine(super, vertical, pos, length, origin);
        } else if (pos % s5 == 0) {
            insertLine(major, vertical, pos, length, origin);
        } else {
            insertLine(minor, vertical, pos, length, origin);
        }
    }

    if (extent % step != 0) {
        insertLine(super, vertical, extent, length, origin);
    }
}

} // namespace

std::int64_t niceStep(double minStep) noexcept {
    if (!(minStep > 1.0) || std::isnan(minStep)) {
        return 1;
    }
    if (minStep > static_cast<double>(kStepCeiling)) {
        return kStepCeiling;
    }

    std::int64_t base = 1;
    while (static_cast<double>(base) * 10.0 <= minStep && base <= kStepCeiling / 10) {
        base *= 10;
    }

    const double f = minStep / static_cast<double>(base);
    std::int64_t mantissa;
    if (f <= 1.0 + kRelEps) {
        mantissa = 1;
    } else if (f <= 2.0 + kRelEps) {
        mantissa = 2;
    } else if (f <= 5.0 + kRelEps) {
        mantissa = 5;
    } else {
        mantissa = 10;
    }

    const std::int64_t step = base * mantissa;
    return std::min(step, kStepCeiling);
}

std::int64_t computeStep(double unitsPerPixel, double minPx) noexcept {
    if (!(unitsPerPixel > 0.0) || !std::isfinite(unitsPerPixel) || !(minPx > 0.0)) {
        return 1;
    }
    return niceStep(std::max(1.0, unitsPerPixel * minPx));
}

std::int64_t minStepForBudget(const Grid& grid) noexcept {
    const std::int64_t extent = std::max(grid.rows(), grid.cols());
    if (extent <= kMaxLodLinesPerAxis) {
        return 1;
    }
    return extent / kMaxLodLinesPerAxis + (extent % kMaxLodLinesPerAxis ? 1 : 0);
}

std::int64_t stepFor(const Grid& grid, double unitsPerPixel, double minPx) noexcept {
    return std::max(computeStep(unitsPerPixel, minPx), niceStep(minStepForBudget(grid)));
}

LodGeometry buildLodGeometry(const Grid& grid, double unitsPerPixel, const Origin& origin,
                             double minPx) {
    LodGeometry geometry;
    geometry.origin = origin;
    if (grid.empty()) {
        geometry.step = 0;
        return geometry;
    }
    geometry.step = stepFor(grid, unitsPerPixel, minPx);
    const std::int64_t step = geometry.step;

    const auto floatsFor = [step](std::int64_t extent) {
        return static_cast<std::size_t>(extent / step + 2) * 4u;
    };
    geometry.minor.reserve(floatsFor(grid.cols()) + floatsFor(grid.rows()));
    geometry.major.reserve(floatsFor(grid.cols() / 5 + 2) + floatsFor(grid.rows() / 5 + 2));
    geometry.super.reserve(8u * 4u);

    addAxis(geometry.minor, geometry.major, geometry.super, /*vertical=*/true, grid.cols(),
            grid.rows(), step, origin);
    addAxis(geometry.minor, geometry.major, geometry.super, /*vertical=*/false, grid.rows(),
            grid.cols(), step, origin);
    return geometry;
}

} // namespace scene
