#pragma once

#include <array>

namespace scene {

class Camera2D {
public:
    struct Vec2 {
        double x = 0.0;
        double y = 0.0;
    };

    static constexpr double kZoomBase = 1.15;

    Camera2D() = default;

    void fit(double worldWidth, double worldHeight, int viewportW, int viewportH,
             double margin = 0.10);

    void lookAt(Vec2 center, double unitsPerPixel);

    void panByPixels(double dx, double dy) noexcept;

    void zoomByScroll(double scrollOffset, double mouseXPixels, double mouseYPixels,
                      int viewportW, int viewportH);

    [[nodiscard]] Vec2 screenToWorld(double px, double py, int viewportW, int viewportH) const;

    [[nodiscard]] std::array<float, 16> projectionMatrix(int viewportW, int viewportH) const;

    [[nodiscard]] std::array<float, 16> projectionMatrix(int viewportW, int viewportH,
                                                         Vec2 origin) const;

    [[nodiscard]] double unitsPerPixel() const noexcept { return unitsPerPixel_; }
    [[nodiscard]] Vec2 center() const noexcept { return center_; }

private:
    Vec2 center_{0.0, 0.0};
    double unitsPerPixel_ = 1.0;
    double baseUnitsPerPixel_ = 1.0;
    double minUnitsPerPixel_ = 0.01;
    double maxUnitsPerPixel_ = 100.0;
};

} // namespace scene
