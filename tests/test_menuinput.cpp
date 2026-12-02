#include <cstdio>
#include <set>
#include <source_location>
#include <string>
#include <string_view>

#include "cli/MenuInput.h"

namespace {

int failures = 0;

std::set<int> assertSites;

void checkAnswer(std::string_view text, cli::MenuAnswer expected, const char* what,
                 std::source_location loc = std::source_location::current()) {
    assertSites.insert(loc.line());
    if (cli::parseMenuAnswer(text) != expected) {
        ++failures;
        std::printf("FALLO: parseMenuAnswer(\"%s\") != %s\n", std::string(text).c_str(), what);
    }
}

} // namespace

int main() {
    using cli::MenuAnswer;

    // --- parseMenuAnswer: Enter juega, q/salir termina, resto re-pregunta ---
    checkAnswer("", MenuAnswer::Play, "vacio (Enter) juega");
    checkAnswer("   ", MenuAnswer::Play, "solo espacios cuenta como Enter");
    checkAnswer("\t ", MenuAnswer::Play, "tab + espacios tambien es Enter");
    checkAnswer("q", MenuAnswer::Quit, "'q' sale");
    checkAnswer("Q", MenuAnswer::Quit, "'Q' sale");
    checkAnswer(" q ", MenuAnswer::Quit, "'q' con espacios sale");
    checkAnswer("salir", MenuAnswer::Quit, "'salir' sale");
    checkAnswer("Salir", MenuAnswer::Quit, "'Salir' sale");
    checkAnswer("SALIR", MenuAnswer::Quit, "'SALIR' sale");

    checkAnswer("1", MenuAnswer::Invalid, "'1' (metodo clic) ya no existe");
    checkAnswer("2", MenuAnswer::Invalid, "'2' (siembra aleatoria) ya no existe");
    checkAnswer("clic", MenuAnswer::Invalid, "texto no: solo Enter o q");
    checkAnswer("que", MenuAnswer::Invalid, "'que' no es 'q'");
    checkAnswer("salirX", MenuAnswer::Invalid, "'salirX' no es 'salir'");
    checkAnswer("25", MenuAnswer::Invalid, "porcentajes no se preguntan");

    if (failures != 0) {
        std::printf("test_menuinput: %d fallo(s) (tras %d asserts)\n", failures,
                    static_cast<int>(assertSites.size()));
        return 1;
    }
    std::printf("test_menuinput: OK (%d asserts)\n", static_cast<int>(assertSites.size()));
    return 0;
}
