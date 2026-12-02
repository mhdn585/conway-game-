#include "app/Application.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <format>
#include <stdexcept>
#include <string>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "app/SignalHandler.h"

namespace app {

namespace {

void glfwErrorCallback(int /*error*/, const char* description) {
    std::fprintf(stderr, "[GLFW] %s\n", description);
}

constexpr double kFloatPrecisionUnits = 131'072.0;

} // namespace

// ---------------------------------------------------------------------------
// Ciclo de vida de GLFW (una vez por proceso, alrededor del bucle de sesiones)
// ---------------------------------------------------------------------------

bool Application::initializeGLFW() {
    glfwSetErrorCallback(glfwErrorCallback);
    return glfwInit() == GLFW_TRUE;
}

void Application::shutdownGLFW() {
    glfwTerminate();
}

void Application::WindowDeleter::operator()(GLFWwindow* window) const {
    glfwDestroyWindow(window);
}

// ---------------------------------------------------------------------------
// Callbacks estáticos de GLFW -> métodos de instancia
// ---------------------------------------------------------------------------

Application* Application::fromWindow(GLFWwindow* window) {
    return static_cast<Application*>(glfwGetWindowUserPointer(window));
}

void Application::keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action,
                              int mods) {
    if (auto* self = fromWindow(window)) {
        self->handleKey(key, action, mods);
    }
}

void Application::mouseButtonCallback(GLFWwindow* window, int button, int action,
                                      int /*mods*/) {
    if (auto* self = fromWindow(window)) {
        self->handleMouseButton(button, action);
    }
}

void Application::cursorPosCallback(GLFWwindow* window, double x, double y) {
    if (auto* self = fromWindow(window)) {
        self->handleCursorPos(x, y);
    }
}

void Application::scrollCallback(GLFWwindow* window, double /*xOffset*/, double yOffset) {
    if (auto* self = fromWindow(window)) {
        self->handleScroll(yOffset);
    }
}

void Application::framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    if (auto* self = fromWindow(window)) {
        self->handleFramebufferSize(width, height);
    }
}

void Application::windowRefreshCallback(GLFWwindow* window) {
    if (auto* self = fromWindow(window)) {
        self->dirty_ = true;
    }
}

// ---------------------------------------------------------------------------
// Application
// ---------------------------------------------------------------------------

Application::Application(const scene::Grid& grid, SimControls& controls)
    : grid_{grid}, sim_{grid}, controls_{controls} {
    const std::string title = std::format("El juego de la vida — {} x {} celdas", grid_.rows(),
                                          grid_.cols());

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    window_.reset(
        glfwCreateWindow(kInitialWidth, kInitialHeight, title.c_str(), nullptr, nullptr));
    if (!window_) {
        const char* description = nullptr;
        glfwGetError(&description);
        throw std::runtime_error(std::string{"No se pudo crear la ventana OpenGL: "} +
                                 (description ? description : "error desconocido"));
    }

    glfwSetWindowUserPointer(window_.get(), this);
    glfwMakeContextCurrent(window_.get());
    glfwSwapInterval(1);

    glewExperimental = GL_TRUE;
    if (const GLenum err = glewInit(); err != GLEW_OK) {
        const auto* message = glewGetErrorString(err);
        throw std::runtime_error(std::string{"No se pudo inicializar GLEW: "} +
                                 reinterpret_cast<const char*>(message));
    }
    (void)glGetError();

    glfwSetKeyCallback(window_.get(), keyCallback);
    glfwSetMouseButtonCallback(window_.get(), mouseButtonCallback);
    glfwSetCursorPosCallback(window_.get(), cursorPosCallback);
    glfwSetScrollCallback(window_.get(), scrollCallback);
    glfwSetFramebufferSizeCallback(window_.get(), framebufferSizeCallback);
    glfwSetWindowRefreshCallback(window_.get(), windowRefreshCallback);

    glfwGetFramebufferSize(window_.get(), &fbWidth_, &fbHeight_);
    glfwGetCursorPos(window_.get(), &cursorX_, &cursorY_);
}

Application::~Application() = default;

ExitReason Application::run() {
    SignalHandler::reset();

    camera_.fit(grid_.worldWidth(), grid_.worldHeight(), fbWidth_, fbHeight_);
    renderer_.initialize();
    refreshGeometry();
    refreshStatus();
    publishStats();

    nextGen_ = std::chrono::steady_clock::now();

    GLFWwindow* window = window_.get();
    while (!glfwWindowShouldClose(window)) {
        if (SignalHandler::interrupted()) {
            reason_ = ExitReason::ReturnToMenu;
            break;
        }

        double wait = 0.25;
        if (status_ == SimStatus::Running) {
            const auto until = std::chrono::duration<double>(
                                   nextGen_ - std::chrono::steady_clock::now())
                                   .count();
            wait = std::clamp(until, 0.0, 0.25);
        }
        glfwWaitEventsTimeout(wait);

        consumeRequests();
        advanceSimulation();
        publishStats();

        if (needsRebuild()) {
            refreshGeometry();
        }

        refreshPopulationGeometry();

        if (!dirty_ || fbWidth_ <= 0 || fbHeight_ <= 0) {
            continue;
        }

        const scene::Camera2D::Vec2 origin{origin_.x, origin_.y};
        renderer_.draw(camera_.projectionMatrix(fbWidth_, fbHeight_, origin), fbWidth_,
                       fbHeight_);
        glfwSwapBuffers(window);
        dirty_ = false;
    }

    glfwSetWindowShouldClose(window, GLFW_TRUE);
    return reason_;
}

void Application::consumeRequests() {
    const bool pausedNow = controls_.paused.load();
    if (pausedNow != lastPaused_) {
        lastPaused_ = pausedNow;
        if (!pausedNow) {
            nextGen_ = std::chrono::steady_clock::now();
        }
        refreshStatus();
    }

    if (controls_.clearRequested.exchange(false)) {
        sim_.clear();
        status_ = SimStatus::Finished;
        dirty_ = true;
    }
    if (controls_.stepOnce.exchange(false)) {
        nextGen_ = std::chrono::steady_clock::now();
        if (!sim_.step()) {
            controls_.paused.store(true);
            lastPaused_ = true;
            status_ = SimStatus::Capped;
        } else if (sim_.empty()) {
            status_ = SimStatus::Finished;
        } else if (!controls_.paused.load()) {
            status_ = SimStatus::Running;
        }
        dirty_ = true;
    }
}

void Application::advanceSimulation() {
    if (status_ != SimStatus::Running) {
        return;
    }
    using clock = std::chrono::steady_clock;
    const auto now = clock::now();
    if (now < nextGen_) {
        return;
    }
    const int speed = std::clamp(controls_.speedX.load(), 1, 20);
    const std::chrono::duration<double> interval{1.0 / static_cast<double>(speed)};

    if (!sim_.step()) {
        controls_.paused.store(true);
        lastPaused_ = true;
        status_ = SimStatus::Capped;
        dirty_ = true;
        return;
    }
    nextGen_ = now + std::chrono::duration_cast<clock::duration>(interval);
    if (sim_.empty()) {
        status_ = SimStatus::Finished;
    }
    dirty_ = true;
}

void Application::refreshStatus() {
    if (controls_.paused.load()) {
        status_ = SimStatus::Paused;
    } else if (sim_.empty()) {
        status_ = SimStatus::Finished;
    } else {
        status_ = SimStatus::Running;
    }
}

void Application::publishStats() {
    controls_.generation.store(sim_.generation());
    controls_.living.store(sim_.populationSize());
    controls_.status.store(static_cast<int>(status_));
}

void Application::closeSession(ExitReason reason) {
    reason_ = reason;
    glfwSetWindowShouldClose(window_.get(), GLFW_TRUE);
}

void Application::refreshGeometry() {
    origin_ = {std::round(camera_.center().x), std::round(camera_.center().y)};

    const scene::LodGeometry geometry = scene::buildLodGeometry(grid_, camera_.unitsPerPixel(),
                                                                origin_);
    lodStep_ = geometry.step;
    renderer_.uploadLevels(geometry);
    geometryBuilt_ = true;
    drawnRevision_ = ~0ULL;
    dirty_ = true;

    updateTitle();
}

void Application::refreshPopulationGeometry() {
    const scene::CellRange view = visibleCellRange();
    const bool covered =
        popRangeValid_ && view.col0 >= popRange_.col0 && view.col1 <= popRange_.col1 &&
        view.fila0 >= popRange_.fila0 && view.fila1 <= popRange_.fila1;

    scene::CellRange padded = view;
    if (!scene::isEmpty(view)) {
        const std::int64_t padCol = std::max<std::int64_t>(1, (view.col1 - view.col0 + 1) / 5);
        const std::int64_t padFila =
            std::max<std::int64_t>(1, (view.fila1 - view.fila0 + 1) / 5);
        padded.col0 = std::max<std::int64_t>(0, view.col0 - padCol);
        padded.col1 = std::min<std::int64_t>(grid_.cols() - 1, view.col1 + padCol);
        padded.fila0 = std::max<std::int64_t>(0, view.fila0 - padFila);
        padded.fila1 = std::min<std::int64_t>(grid_.rows() - 1, view.fila1 + padFila);
    }

    const std::int64_t stride = life::computePopulationStride(camera_.unitsPerPixel(), padded);
    const double quadWidth = life::populationQuadWidth(camera_.unitsPerPixel(), stride);
    if (drawnRevision_ == sim_.revision() && stride == popStride_ && quadWidth == popQuadW_ &&
        covered) {
        return;
    }

    const std::vector<float> triangles = life::buildPopulationGeometry(
        grid_, origin_, sim_.population(), padded, stride, camera_.unitsPerPixel());
    renderer_.uploadFill(triangles);
    popRange_ = padded;
    popRangeValid_ = true;
    popStride_ = stride;
    popQuadW_ = quadWidth;
    drawnRevision_ = sim_.revision();
    dirty_ = true;
    updateTitle();
}

scene::CellRange Application::visibleCellRange() const {
    const auto center = camera_.center();
    const double halfW = 0.5 * static_cast<double>(fbWidth_) * camera_.unitsPerPixel();
    const double halfH = 0.5 * static_cast<double>(fbHeight_) * camera_.unitsPerPixel();
    return scene::cellRangeFor(grid_, center.x - halfW, center.y - halfH, center.x + halfW,
                               center.y + halfH);
}

void Application::updateTitle() {
    std::string title = std::format("El juego de la vida — generacion {} — vivas {} — paso {}",
                                    sim_.generation(), sim_.populationSize(), lodStep_);
    if (popStride_ > 1) {
        title += " — (1px)";
    }
    glfwSetWindowTitle(window_.get(), title.c_str());
}

bool Application::needsRebuild() const {
    if (!geometryBuilt_) {
        return true;
    }

    if (scene::stepFor(grid_, camera_.unitsPerPixel()) != lodStep_) {
        return true;
    }

    const auto center = camera_.center();
    const double drift = std::hypot(center.x - origin_.x, center.y - origin_.y);
    const double halfSpan = 0.5 * static_cast<double>(std::max(fbWidth_, fbHeight_)) *
                            camera_.unitsPerPixel();
    const double spacing = static_cast<double>(lodStep_);
    const double budget = std::max(halfSpan, spacing * kFloatPrecisionUnits);
    return drift > budget;
}

// ---------------------------------------------------------------------------
// Entrada del usuario
// ---------------------------------------------------------------------------

void Application::handleKey(int key, int action, int mods) {
    if (action != GLFW_PRESS && action != GLFW_REPEAT) {
        return;
    }

    const bool ctrl = (mods & GLFW_MOD_CONTROL) != 0;
    if (!ctrl) {
        return;
    }

    if (key == GLFW_KEY_Q) {
        closeSession(ExitReason::Quit);
    } else if (key == GLFW_KEY_C) {
        closeSession(ExitReason::ReturnToMenu);
    }
}

void Application::handleMouseButton(int button, int action) {
    if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        if (action != GLFW_PRESS) {
            return;
        }
        double x = 0.0;
        double y = 0.0;
        glfwGetCursorPos(window_.get(), &x, &y);
        const auto world = camera_.screenToWorld(x, y, fbWidth_, fbHeight_);
        const auto col = static_cast<std::int64_t>(std::floor(world.x));
        const auto fila = static_cast<std::int64_t>(std::floor(world.y));
        if (col < 0 || col >= grid_.cols() || fila < 0 || fila >= grid_.rows()) {
            return;
        }
        (void)sim_.toggle(col, fila);
        refreshStatus();
        dirty_ = true;
        updateTitle();
        return;
    }

    if (button != GLFW_MOUSE_BUTTON_LEFT) {
        return;
    }

    dragging_ = (action == GLFW_PRESS);
    if (dragging_) {
        glfwGetCursorPos(window_.get(), &cursorX_, &cursorY_);
    }
}

void Application::handleCursorPos(double x, double y) {
    if (dragging_) {
        camera_.panByPixels(x - cursorX_, y - cursorY_);
        dirty_ = true;
    }
    cursorX_ = x;
    cursorY_ = y;
}

void Application::handleScroll(double yOffset) {
    camera_.zoomByScroll(yOffset, cursorX_, cursorY_, fbWidth_, fbHeight_);
    dirty_ = true;
}

void Application::handleFramebufferSize(int width, int height) {
    fbWidth_ = width;
    fbHeight_ = height;
    dirty_ = true;
}

} // namespace app
