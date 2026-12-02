cmake_minimum_required(VERSION 3.16)
project(conway VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Tipo de build" FORCE)
endif()

# Dependencias del sistema (GLFW 3.x, GLEW, OpenGL) vía pkg-config.
find_package(PkgConfig REQUIRED)
pkg_check_modules(GLFW REQUIRED IMPORTED_TARGET glfw3)
pkg_check_modules(GLEW REQUIRED IMPORTED_TARGET glew)
pkg_check_modules(GL   REQUIRED IMPORTED_TARGET gl)

# Panel de control: Qt6 Widgets (solo para el ejecutable; conway_core sigue
# libre de Qt y de OpenGL para poder testear headless).
find_package(Qt6 REQUIRED COMPONENTS Widgets)
set(CMAKE_AUTOMOC ON)

add_compile_options(-Wall -Wextra -Wpedantic -Werror)

# ---------------------------------------------------------------------------
# Núcleo sin OpenGL: lógica testeable con CTest (cuadrícula, cámara, CLI).
# ---------------------------------------------------------------------------
add_library(conway_core STATIC
    src/scene/Grid.cpp
    src/scene/GridLod.cpp
    src/scene/Camera2D.cpp
    src/scene/CellRange.cpp
    src/life/GameOfLife.cpp
    src/life/PopulationGeometry.cpp
    src/cli/MenuInput.cpp
    src/cli/Term.cpp
)
target_include_directories(conway_core PUBLIC src)

# ---------------------------------------------------------------------------
# Aplicación: ventana GLFW + pipeline de render OpenGL.
# ---------------------------------------------------------------------------
add_executable(conway
    src/main.cpp
    src/app/Application.cpp
    src/app/SignalHandler.cpp
    src/render/Shader.cpp
    src/render/Renderer.cpp
    src/ui/ControlPanel.cpp
)
target_link_libraries(conway
    PRIVATE
        conway_core
        PkgConfig::GLFW
        PkgConfig::GLEW
        PkgConfig::GL
        Qt6::Widgets
)

enable_testing()
add_subdirectory(tests)
