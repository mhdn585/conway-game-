#include "cli/MenuInput.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>

#include "cli/Term.h"

namespace cli {

namespace {

std::string_view trimmed(std::string_view text) {
    constexpr auto isSpace = [](char c) {
        return c == ' ' || c == '\t' || c == '\r' || c == '\n';
    };
    while (!text.empty() && isSpace(text.front())) {
        text.remove_prefix(1);
    }
    while (!text.empty() && isSpace(text.back())) {
        text.remove_suffix(1);
    }
    return text;
}

bool equalsIgnoreCase(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) {
        return false;
    }
    const auto lower = [](char c) {
        return (c >= 'A' && c <= 'Z') ? static_cast<char>(c + 32) : c;
    };
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (lower(a[i]) != lower(b[i])) {
            return false;
        }
    }
    return true;
}

bool isQuitWord(std::string_view text) {
    return equalsIgnoreCase(text, "q") || equalsIgnoreCase(text, "salir");
}

} // namespace

MenuAnswer parseMenuAnswer(std::string_view text) noexcept {
    const std::string_view value = trimmed(text);
    if (value.empty()) {
        return MenuAnswer::Play;
    }
    if (isQuitWord(value)) {
        return MenuAnswer::Quit;
    }
    return MenuAnswer::Invalid;
}

bool MenuInput::readPlayPrompt(std::int64_t rows, std::int64_t cols) {
    std::cout << '\n';
    std::cout << "  " << style("El juego de la vida (Conway)", "1;32") << "\n\n";
    std::cout << "  " << style("Tablero fijo: " + std::to_string(rows) + " x " +
                                   std::to_string(cols) + " celdas.",
                               "2")
              << "\n\n";

    std::cout << "  " << style("Controles", "1;36") << "\n";
    std::cout << "    Ratón:      arrastrar = mover  ·  rueda = zoom hacia el cursor\n";
    std::cout << "    Células:    clic derecho = pinta/despinta (el tablero arranca vacío)\n";
    std::cout << "    Teclado:    Ctrl+C = volver al menú  ·  Ctrl+Q = salir\n";
    std::cout << "                (con la ventana del tablero enfocada)\n";
    std::cout << "    Panel Qt:   pausa  ·  velocidad 1x-20x  ·  avanzar 1  ·  limpiar\n";
    std::cout << "\n";

    while (true) {
        std::cout << "  "
                  << style("¿Jugar una partida nueva? [Enter] jugar · [q] salir: ", "1;33")
                  << std::flush;

        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cout << "\n";
            return false;
        }

        switch (parseMenuAnswer(line)) {
        case MenuAnswer::Play:
            return true;
        case MenuAnswer::Quit:
            return false;
        case MenuAnswer::Invalid:
            std::cout << "  "
                      << style("Error: pulsa Enter para jugar o escribe q para salir.", "31")
                      << "\n";
            break;
        }
    }
}

} // namespace cli
