#include "scene/Grid.h"

#include <algorithm>

namespace scene {

namespace {
constexpr std::int64_t notNegative(std::int64_t value) noexcept {
    return std::max(value, std::int64_t{0});
}
} // namespace

Grid::Grid(std::int64_t rows, std::int64_t cols)
    : rows_{notNegative(rows)}, cols_{notNegative(cols)} {}

} // namespace scene
