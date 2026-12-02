#pragma once

#include <cstdint>

namespace scene {

class Grid {
public:
    Grid(std::int64_t rows, std::int64_t cols);

    std::int64_t rows() const noexcept { return rows_; }
    std::int64_t cols() const noexcept { return cols_; }

    bool empty() const noexcept { return rows_ == 0 || cols_ == 0; }

    double worldWidth() const noexcept { return static_cast<double>(cols_); }
    double worldHeight() const noexcept { return static_cast<double>(rows_); }

private:
    std::int64_t rows_;
    std::int64_t cols_;
};

} // namespace scene
