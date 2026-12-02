#pragma once

#include <cstdint>
#include <vector>

#include "scene/Grid.h"

namespace life {

inline constexpr std::int64_t kBoardSide = 1'000'000;

inline constexpr std::size_t kMaxLivingCells = 8'000'000;

using CellKey = std::uint64_t;

[[nodiscard]] constexpr CellKey packCell(std::int64_t col, std::int64_t row) noexcept {
    return (static_cast<std::uint64_t>(col) << 32) | static_cast<std::uint64_t>(row);
}
[[nodiscard]] constexpr std::int64_t cellCol(CellKey key) noexcept {
    return static_cast<std::int64_t>(key >> 32);
}
[[nodiscard]] constexpr std::int64_t cellRow(CellKey key) noexcept {
    return static_cast<std::int64_t>(key & 0xFFFFFFFFULL);
}

class GameOfLife {
public:
    explicit GameOfLife(const scene::Grid& grid);

    bool step();

    bool toggle(std::int64_t col, std::int64_t row);

    [[nodiscard]] bool isAlive(std::int64_t col, std::int64_t row) const noexcept;

    void clear() noexcept;

    [[nodiscard]] std::uint64_t generation() const noexcept { return generation_; }
    [[nodiscard]] const std::vector<CellKey>& population() const noexcept { return alive_; }
    [[nodiscard]] std::size_t populationSize() const noexcept { return alive_.size(); }
    [[nodiscard]] bool empty() const noexcept { return alive_.empty(); }
    [[nodiscard]] bool capped() const noexcept { return capped_; }
    [[nodiscard]] std::uint64_t revision() const noexcept { return revision_; }

    [[nodiscard]] std::int64_t rows() const noexcept { return rows_; }
    [[nodiscard]] std::int64_t cols() const noexcept { return cols_; }

private:
    std::int64_t rows_ = 0;
    std::int64_t cols_ = 0;
    std::vector<CellKey> alive_;
    std::uint64_t generation_ = 0;
    std::uint64_t revision_ = 0;
    bool capped_ = false;
};

} // namespace life
