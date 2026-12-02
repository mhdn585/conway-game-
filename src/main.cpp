
#include <atomic>
#include <exception>
#include <iostream>
#include <memory>
#include <thread>

#include <QApplication>
#include <QMetaObject>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "app/Application.h"
#include "app/ExitReason.h"
#include "app/SignalHandler.h"
#include "app/SimControls.h"
#include "cli/MenuInput.h"
#include "cli/Term.h"
#include "life/GameOfLife.h"
#include "scene/Grid.h"
#include "ui/ControlPanel.h"

namespace {

app::ExitReason runSession(const scene::Grid& grid) {
    app::SimControls controls;
    std::atomic<app::ExitReason> reason{app::ExitReason::CloseButton};
    std::exception_ptr workerError;

    ui::ControlPanel panel{controls, [] { glfwPostEmptyEvent(); }};
    panel.show();

    std::thread worker{[&] {
        try {
            app::Application application{grid, controls};
            reason.store(application.run());
        } catch (...) {
            workerError = std::current_exception();
        }
        QMetaObject::invokeMethod(qApp, [] { qApp->quit(); }, Qt::QueuedConnection);
    }};

    qApp->exec();
    worker.join();

    if (workerError) {
        std::rethrow_exception(workerError);
    }
    return reason.load();
}

} // namespace

int main(int argc, char** argv) {
    app::SignalHandler::install();

    if (!app::Application::initializeGLFW()) {
        std::cerr << "Error: no se pudo inicializar GLFW. Este programa necesita una "
                     "sesión gráfica (X11 o Wayland).\n";
        return 1;
    }

    int exitCode = 0;
    std::unique_ptr<QApplication> qt;
    {
        cli::MenuInput menu;
        const scene::Grid grid{life::kBoardSide, life::kBoardSide};
        try {
            while (true) {
                if (!menu.readPlayPrompt(grid.rows(), grid.cols())) {
                    break;
                }

                std::cout << "\n  "
                          << cli::style("Abriendo ventana: pinta células con el botón derecho.",
                                        "2")
                          << "\n";

                if (!qt) {
                    qt = std::make_unique<QApplication>(argc, argv);
                    QApplication::setQuitOnLastWindowClosed(false);
                }

                const app::ExitReason outcome = runSession(grid);
                if (outcome == app::ExitReason::Quit) {
                    break;
                }
            }
        } catch (const std::exception& error) {
            std::cerr << "\nError: " << error.what() << '\n';
            exitCode = 1;
        }
    }

    app::Application::shutdownGLFW();
    std::cout << "\nPrograma finalizado.\n";
    return exitCode;
}
