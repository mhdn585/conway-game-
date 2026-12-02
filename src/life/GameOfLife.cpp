#include "life/GameOfLife.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace life {

namespace {

constexpr std::int64_t kMaxCoordPerAxis = (1LL << 20) - 1;

constexpr std::uint64_t kGold64 = 0x9e3779b97f4a7c15ULL;

std::uint64_t splitmix64(std::uint64_t x) noexcept {
    x += kGold64;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

class NeighborMap {
public:
    static constexpr std::uint64_t kEmpty = ~0ULL;
    static constexpr std::uint64_t kCoordMask = (1ULL << 52) - 1ULL;
    static constexpr std::uint64_t kCountDelta = 1ULL << 52;
    static constexpr std::uint64_t kAliveFlag = 1ULL << 56;

    void reserve(std::size_t expected) {
        std::size_t cap = 1024;
        while (cap < expected + expected / 4) {
            cap <<= 1;
        }
        slots_.assign(cap, kEmpty);
        mask_ = cap - 1;
    }

    void bump(std::uint64_t coord, std::uint64_t delta) noexcept {
        std::size_t i = static_cast<std::size_t>(splitmix64(coord)) & mask_;
        while (true) {
            std::uint64_t& slot = slots_[i];
            if (slot == kEmpty) {
                slot = coord | delta;
                return;
            }
            if ((slot & kCoordMask) == coord) {
                slot += delta;
                return;
            }
            i = (i + 1) & mask_;
        }
    }

    [[nodiscard]] const std::vector<std::uint64_t>& slots() const noexcept { return slots_; }

private:
    std::vector<std::uint64_t> slots_;
    std::size_t mask_ = 0;
};

} // namespace

GameOfLife::GameOfLife(const scene::Grid& grid) : rows_{grid.rows()}, cols_{grid.cols()} {
    if (grid.empty()) {
        throw std::invalid_argument("El motor de vida necesita una cuadrícula con celdas.");
    }
    if (rows_ > kMaxCoordPerAxis || cols_ > kMaxCoordPerAxis) {
        throw std::invalid_argument(
            "El motor de vida solo admite cuadrículas de hasta 2^20-1 celdas por eje.");
    }
}

bool GameOfLife::step() {
    if (alive_.empty()) {
        ++generation_;
        return true;
    }

    NeighborMap map;
    map.reserve(alive_.size() * 9u);
    for (const CellKey key : alive_) {
        map.bump(key & NeighborMap::kCoordMask, NeighborMap::kAliveFlag);
    }
    for (const CellKey key : alive_) {
        const std::int64_t col = cellCol(key);
        const std::int64_t row = cellRow(key);
        for (std::int64_t dc = -1; dc <= 1; ++dc) {
            const std::int64_t ncol = col + dc;
            if (ncol < 0 || ncol >= cols_) {
                continue;
            }
            for (std::int64_t dr = -1; dr <= 1; ++dr) {
                if (dc == 0 && dr == 0) {
                    continue;
                }
                const std::int64_t nrow = row + dr;
                if (nrow < 0 || nrow >= rows_) {
                    continue;
                }
                map.bump(packCell(ncol, nrow), NeighborMap::kCountDelta);
            }
        }
    }

    std::vector<CellKey> next;
    next.reserve(alive_.size());
    for (const std::uint64_t slot : map.slots()) {
        if (slot == NeighborMap::kEmpty) {
            continue;
        }
        const std::uint64_t count = (slot >> 52) & 0xFULL;
        const bool wasAlive = (slot & NeighborMap::kAliveFlag) != 0;
        const bool lives = wasAlive ? (count == 2 || count == 3) : (count == 3);
        if (lives) {
            next.push_back(slot & NeighborMap::kCoordMask);
        }
    }

    if (next.size() > kMaxLivingCells) {
        capped_ = true;
        return false;
    }

    std::sort(next.begin(), next.end());
    alive_.swap(next);
    ++generation_;
    ++revision_;
    capped_ = false;
    return true;
}

bool GameOfLife::toggle(std::int64_t col, std::int64_t row) {
    if (col < 0 || col >= cols_ || row < 0 || row >= rows_) {
        return false;
    }
    const CellKey key = packCell(col, row);
    const auto it = std::lower_bound(alive_.begin(), alive_.end(), key);
    if (it != alive_.end() && *it == key) {
        alive_.erase(it);
        ++revision_;
        return false;
    }
    alive_.insert(it, key);
    ++revision_;
    return true;
}

bool GameOfLife::isAlive(std::int64_t col, std::int64_t row) const noexcept {
    return std::binary_search(alive_.begin(), alive_.end(), packCell(col, row));
}

void GameOfLife::clear() noexcept {
    alive_.clear();
    capped_ = false;
    ++revision_;
}

} // namespace life
