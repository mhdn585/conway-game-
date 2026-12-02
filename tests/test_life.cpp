#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <set>
#include <source_location>
#include <stdexcept>
#include <utility>
#include <vector>

#include "life/GameOfLife.h"
#include "scene/Grid.h"

namespace {

int failures = 0;

std::set<int> assertSites;

void check(bool condition, const char* what,
           std::source_location loc = std::source_location::current()) {
    assertSites.insert(loc.line());
    if (!condition) {
        ++failures;
        std::printf("FALLO: %s\n", what);
    }
}

using life::CellKey;
using life::GameOfLife;
using Pair = std::pair<std::int64_t, std::int64_t>;

[[nodiscard]] std::vector<CellKey> cells(std::vector<Pair> raw) {
    std::vector<CellKey> out;
    for (const auto& [c, f] : raw) {
        out.push_back(life::packCell(c, f));
    }
    std::sort(out.begin(), out.end());
    return out;
}

[[nodiscard]] std::vector<CellKey> shifted(std::vector<Pair> raw, std::int64_t dc,
                                           std::int64_t df) {
    for (auto& p : raw) {
        p.first += dc;
        p.second += df;
    }
    return cells(std::move(raw));
}

void place(GameOfLife& g, std::vector<Pair> raw) {
    g.clear();
    for (const auto& [c, f] : raw) {
        (void)g.toggle(c, f);
    }
}

const std::vector<Pair> kGlider = {{1, 0}, {2, 1}, {0, 2}, {1, 2}, {2, 2}};

[[nodiscard]] std::vector<CellKey> beehive() {
    return cells({{3, 2}, {4, 2}, {2, 3}, {5, 3}, {3, 4}, {4, 4}});
}

} // namespace

int main() {
    // --- packCell: ida y vuelta y orden lexicografico (col primero) ---
    {
        const CellKey k = life::packCell(1234, 567);
        check(life::cellCol(k) == 1234 && life::cellRow(k) == 567, "packCell conserva coord");
        check(life::packCell(0, 999'999) < life::packCell(1, 0), "clave ordena por columna");
    }

    // --- Supervivencia: bloque 2x2 (still life) ---
    {
        GameOfLife g{scene::Grid{6, 6}};
        place(g, {{1, 1}, {2, 1}, {1, 2}, {2, 2}});
        check(g.step(), "step del bloque ok");
        check(g.population() == cells({{1, 1}, {2, 1}, {1, 2}, {2, 2}}),
              "el bloque es estable celda a celda");
        (void)g.step();
        (void)g.step();
        check(g.populationSize() == 4 && g.generation() == 3, "el bloque no se extingue");
    }

    // --- Oscilador: blinker de periodo 2 ---
    {
        GameOfLife g{scene::Grid{6, 6}};
        place(g, {{1, 2}, {2, 2}, {3, 2}});
        check(g.step(), "step blinker ok");
        check(g.population() == cells({{2, 1}, {2, 2}, {2, 3}}), "blinker -> vertical");
        check(g.step(), "step 2 blinker ok");
        check(g.population() == cells({{1, 2}, {2, 2}, {3, 2}}), "blinker vuelve a horizontal");
        check(g.generation() == 2, "contador de generaciones");
    }

    // --- Muerte por soledad ---
    {
        GameOfLife g{scene::Grid{10, 10}};
        place(g, {{2, 2}, {6, 6}});
        check(g.step(), "step soledad ok");
        check(g.empty(), "las aisladas mueren por soledad");
        check(g.generation() == 1, "la generacion avanza aunque la poblacion muera");
        check(g.step() && g.step(), "el tiempo sigue corriendo con tablero vacio");
        check(g.generation() == 3 && g.empty(), "de vacio no nace nada");
    }

    {
        GameOfLife g{scene::Grid{10, 10}};
        std::vector<Pair> cuadro;
        for (std::int64_t c = 3; c <= 5; ++c) {
            for (std::int64_t f = 3; f <= 5; ++f) {
                cuadro.push_back({c, f});
            }
        }
        place(g, cuadro);
        check(g.step(), "step superpoblacion ok");
        check(g.population() == cells({{2, 4}, {3, 3}, {3, 5}, {4, 2}, {4, 6}, {5, 3},
                                       {5, 5}, {6, 4}}),
              "cuadro 3x3: 8 celulas en gen 1 (esquinas + nacimientos)");
        for (int i = 0; i < 9; ++i) {
            (void)g.step();
        }
        check(g.population() == cells({{0, 4}, {1, 4}, {2, 4}, {4, 0}, {4, 1}, {4, 2},
                                       {4, 6}, {4, 7}, {4, 8}, {6, 4}, {7, 4}, {8, 4}}),
              "cuadro 3x3 se resuelve en 4 blinkers (gen 10)");
    }

    // --- Nacimiento: muerta con EXACTAMENTE 3 vecinas ---
    {
        GameOfLife g{scene::Grid{8, 8}};
        place(g, {{2, 2}, {2, 3}, {3, 2}});
        check(g.step(), "step nacimiento ok");
        check(g.population() == cells({{2, 2}, {2, 3}, {3, 2}, {3, 3}}),
              "nacimiento en L -> bloque 2x2 (gen 2 estable)");
        check(g.step() && g.populationSize() == 4, "el bloque nacido se mantiene");
    }

    // --- Simultaneidad fina: fila de 4 -> bloque 2x3 -> panal estable ---
    {
        GameOfLife g{scene::Grid{8, 8}};
        place(g, {{2, 3}, {3, 3}, {4, 3}, {5, 3}});
        check(g.step(), "step fila4 ok");
        check(g.population() == cells({{3, 2}, {4, 2}, {3, 3}, {4, 3}, {3, 4}, {4, 4}}),
              "fila de 4 -> bloque 2x3 en gen 1");
        check(g.step(), "step fila4 gen2 ok");
        check(g.population() == beehive(), "gen 2 -> panal");
        check(g.step() && g.population() == beehive(), "el panal es still life");
    }

    // --- Glider: 5 celulas constantes y traslado (+1,+1) cada 4 generaciones ---
    {
        GameOfLife g{scene::Grid{30, 30}};
        place(g, kGlider);
        bool ok = true;
        bool sizes = true;
        for (int i = 0; i < 4; ++i) {
            ok = ok && g.step();
            sizes = sizes && g.populationSize() == 5;
        }
        check(ok, "4 steps del glider ok");
        check(sizes, "el glider conserva 5 celulas cada generacion");
        check(g.population() == shifted(kGlider, 1, 1),
              "el glider se traslada exactamente (+1,+1) en 4 generaciones");
    }

    {
        GameOfLife g{scene::Grid{10, 10}};
        std::vector<Pair> inverso;
        for (const auto& [c, f] : kGlider) {
            inverso.push_back({2 - c, 2 - f});
        }
        place(g, inverso);
        for (int i = 0; i < 20; ++i) {
            check(g.step(), "step del glider hacia el borde ok");
        }
        check(g.population() == cells({{0, 0}, {1, 0}, {0, 1}, {1, 1}}),
              "el glider muere contra el borde dejando solo el bloque de esquina");
    }

    // --- Esquina: la unica vecina que podria "entrar por envoltura" no existe ---
    {
        GameOfLife g{scene::Grid{6, 6}};
        place(g, {{0, 0}});
        check(g.step() && g.empty(), "la esquina no recibe vecinas del exterior");
    }

    {
        GameOfLife g{scene::Grid{40, 40}};
        place(g, {{11, 10}, {12, 10}, {10, 11}, {11, 11}, {11, 12}});
        int pops[8] = {0};
        for (int i = 0; i < 8; ++i) {
            check(g.step(), "step R-pentomino ok");
            pops[i] = static_cast<int>(g.populationSize());
        }
        check(pops[0] == 6 && pops[1] == 7 && pops[2] == 9 && pops[3] == 8 &&
                  pops[4] == 9 && pops[5] == 12 && pops[6] == 11 && pops[7] == 18,
              "R-pentomino: 6,7,9,8,9,12,11,18 (caos creciente, no extincion)");
    }

    // --- toggle/isAlive/clear: pintar, despintar y limites ---
    {
        GameOfLife g{scene::Grid{5, 5}};
        check(g.toggle(2, 2), "toggle pinta");
        check(g.isAlive(2, 2), "isAlive ve la celula pintada");
        check(!g.isAlive(2, 3), "isAlive no ve celulas fantasma");
        check(!g.toggle(2, 2), "toggle despinta");
        check(g.populationSize() == 0, "poblacion vacia tras despintar");
        check(!g.toggle(-1, 0) && !g.toggle(0, 5) && !g.toggle(5, 0),
              "toggle fuera del mapa se rechaza");
        const std::uint64_t rev = g.revision();
        (void)g.toggle(9, 9);
        check(g.revision() == rev, "toggle rechazado no sube la revision");
        (void)g.toggle(1, 1);
        check(g.isAlive(1, 1) && g.revision() == rev + 1, "toggle valido pinta y sube revision");
        g.clear();
        check(g.empty() && g.generation() == 0, "clear vacia sin tocar generaciones");
    }

    // --- Invariante: population() ordenada tras pintar y evolucionar ---
    {
        GameOfLife g{scene::Grid{64, 64}};
        for (std::int64_t col = 8; col < 40; ++col) {
            for (std::int64_t row = 8; row < 24; ++row) {
                (void)g.toggle(col, row);
            }
        }
        const auto& pop = g.population();
        bool sorted = !pop.empty();
        for (std::size_t i = 1; i < pop.size(); ++i) {
            sorted = sorted && pop[i - 1] < pop[i];
        }
        check(sorted && pop.size() == 32u * 16u, "bloque pintado: ordenado y completo");
        check(g.step() && g.step(), "steps sobre bloque denso ok");
        const auto& p2 = g.population();
        bool sorted2 = true;
        for (std::size_t i = 1; i < p2.size(); ++i) {
            sorted2 = sorted2 && p2[i - 1] < p2[i];
        }
        check(sorted2, "la poblacion sigue ordenada tras evolucionar");
        check(g.generation() == 2, "contadores tras pintar y evolucionar");
    }

    // --- Constructores invalidos ---
    {
        bool lanzo = false;
        try {
            GameOfLife g{scene::Grid{0, 10}};
            (void)g;
        } catch (const std::invalid_argument&) {
            lanzo = true;
        }
        check(lanzo, "cuadrícula sin celdas: el motor se niega a nacer");

        lanzo = false;
        try {
            GameOfLife g{scene::Grid{2'000'000'000'000LL, 4}};
            (void)g;
        } catch (const std::invalid_argument&) {
            lanzo = true;
        }
        check(lanzo, "ejes de 2e12: fuera del codificado de CellKey, se rechaza");
    }

    if (failures != 0) {
        std::printf("test_life: %d fallo(s) (tras %d asserts)\n", failures,
                    static_cast<int>(assertSites.size()));
        return 1;
    }
    std::printf("test_life: OK (%d asserts)\n", static_cast<int>(assertSites.size()));
    return 0;
}
