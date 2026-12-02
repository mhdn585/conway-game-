#pragma once

#include <cstdint>
#include <chrono>
#include <memory>

#include "app/ExitReason.h"
#include "app/SimControls.h"
#include "life/GameOfLife.h"
#include "life/PopulationGeometry.h"
#include "render/Renderer.h"
#include "scene/Camera2D.h"
#include "scene/CellRange.h"
#include "scene/Grid.h"
#include "scene/GridLod.h"

struct GLFWwindow;

namespace app {

class Application {
public:
    static constexpr int kInitialWidth = 1280;
    static constexpr int kInitialHeight = 720;

    static bool initializeGLFW();
    static void shutdownGLFW();

    Application(const scene::Grid& grid, SimControls& controls);
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;
    ~Application();

    ExitReason run();

private:
    struct WindowDeleter {
        void operator()(GLFWwindow* window) const;
    };
    using WindowPtr = std::unique_ptr<GLFWwindow, WindowDeleter>;

    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void cursorPosCallback(GLFWwindow* window, double x, double y);
    static void scrollCallback(GLFWwindow* window, double xOffset, double yOffset);
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);
    static void windowRefreshCallback(GLFWwindow* window);

    [[nodiscard]] static Application* fromWindow(GLFWwindow* window);

    void closeSession(ExitReason reason);
    void refreshGeometry();
    void refreshPopulationGeometry();

    void consumeRequests();
    void advanceSimulation();
    void refreshStatus();
    void publishStats();
    [[nodiscard]] SimStatus status() const noexcept { return status_; }
    [[nodiscard]] scene::CellRange visibleCellRange() const;
    void updateTitle();
    [[nodiscard]] bool needsRebuild() const;

    void handleKey(int key, int action, int mods);
    void handleMouseButton(int button, int action);
    void handleCursorPos(double x, double y);
    void handleScroll(double yOffset);
    void handleFramebufferSize(int width, int height);

    const scene::Grid& grid_;
    life::GameOfLife sim_;
    SimControls& controls_;
    SimStatus status_ = SimStatus::Running;
    bool lastPaused_ = false;
    WindowPtr window_;
    scene::Camera2D camera_;
    render::Renderer renderer_;
    ExitReason reason_ = ExitReason::CloseButton;
    scene::Origin origin_{};
    std::int64_t lodStep_ = 0;
    bool geometryBuilt_ = false;
    bool dirty_ = true;
    bool popRangeValid_ = false;
    std::int64_t popStride_ = -1;
    double popQuadW_ = -1.0;
    scene::CellRange popRange_{};
    std::uint64_t drawnRevision_ = ~0ULL;
    std::chrono::steady_clock::time_point nextGen_{};
    bool dragging_ = false;
    double cursorX_ = 0.0;
    double cursorY_ = 0.0;
    int fbWidth_ = kInitialWidth;
    int fbHeight_ = kInitialHeight;
};

} // namespace app
