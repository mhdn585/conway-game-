#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <set>
#include <source_location>
#include <vector>

#include "life/GameOfLife.h"
#include "life/PopulationGeometry.h"
#include "scene/CellRange.h"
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

[[nodiscard]] std::vector<life::CellKey> population(std::vector<std::pair<int, int>> raw) {
    std::vector<life::CellKey> out;
    for (const auto& [c, f] : raw) {
        out.push_back(life::packCell(c, f));
    }
    std::sort(out.begin(), out.end());
    return out;
}

[[nodiscard]] std::size_t quads(const std::vector<float>& v) { return v.size() / 12u; }

[[nodiscard]] bool hasAnchor(const std::vector<float>& v, float col, float fila) {
    for (std::size_t i = 0; i + 11 < v.size(); i += 12) {
        if (v[i] == col && v[i + 1] == fila) {
            return true;
        }
    }
    return v.size() >= 12 && v[0] == col && v[1] == fila;
}

} // namespace

int main() {
    using life::buildPopulationGeometry;
    using life::computePopulationStride;
    using life::populationQuadWidth;
    using scene::CellRange;
    using scene::Grid;
    using scene::Origin;

    // --- cellRangeFor (modulo CellRange compartido con el motor) ---
    const Grid grid{5, 8};
    {
        const auto r = scene::cellRangeFor(grid, 0.0, 0.0, 8.0, 5.0);
        check(r.col0 == 0 && r.col1 == 7 && r.fila0 == 0 && r.fila1 == 4, "view completa");
    }
    {
        const auto r = scene::cellRangeFor(grid, 8.0, 5.0, 0.0, 0.0);
        check(r.col0 == 0 && r.col1 == 7 && r.fila0 == 0 && r.fila1 == 4, "esquinas sin ordenar");
    }
    {
        const auto r = scene::cellRangeFor(grid, 2.3, 1.1, 2.3, 1.1);
        check(r.col0 == 2 && r.col1 == 2 && r.fila0 == 1 && r.fila1 == 1, "rect angosto");
    }
    {
        const auto r = scene::cellRangeFor(grid, -3.0, -2.0, 1.0, 1.0);
        check(r.col0 == 0 && r.col1 == 0 && r.fila0 == 0 && r.fila1 == 0, "clamp esquina -inf");
    }
    {
        const auto r = scene::cellRangeFor(grid, 8.5, 0.0, 9.0, 5.0);
        check(scene::isEmpty(r), "totalmente a la derecha => vacio");
    }
    {
        const auto r = scene::cellRangeFor(grid, 8.0, 0.0, 9.0, 1.0);
        check(scene::isEmpty(r), "tocando el borde derecho exacto => vacio");
    }
    {
        const Grid deg{0, 0};
        check(scene::isEmpty(scene::cellRangeFor(deg, 0, 0, 10, 10)), "grid 0x0 => vacio");
    }
    {
        const Grid enorme{1, 2'000'000'000'000LL};
        const auto r = scene::cellRangeFor(enorme, 1'999'999'999'996.3, 0.2,
                                           1'999'999'999'999.5, 1.0);
        check(r.col0 == 1'999'999'999'996LL && r.col1 == 1'999'999'999'999LL && r.fila0 == 0 &&
                  r.fila1 == 0,
              "indices exactos a escala 2e12");
    }

    // --- computePopulationStride: ceil continuo + doblado por presupuesto ---
    {
        const CellRange chico{0, 99, 0, 49};
        check(computePopulationStride(0.2, chico) == 1, "upx < 1 => stride 1 (camino exacto)");
        check(computePopulationStride(1.0, chico) == 1, "upx = 1 => stride 1 (la celda mide 1 px)");
        check(computePopulationStride(1.5, chico) == 2, "upx = 1.5 => ceil 2 (minimo 1 px)");
        check(computePopulationStride(3.0, chico) == 3, "upx = 3 => ceil 3 exacto (no niceStep)");
        check(computePopulationStride(12.0, chico) == 12, "upx = 12 => ceil 12 (cada punto, 1 px)");
        check(computePopulationStride(0.0, chico) == 1, "upx basura => 1 (defensivo)");
    }
    {
        const CellRange medio{0, 1999, 0, 1999};
        check(computePopulationStride(1.0, medio) == 2, "2000^2: el presupuesto dobla el stride");
        const CellRange franja{0, 0, 0, 1'999'999'999'999LL};
        const std::int64_t s = computePopulationStride(1.0, franja);
        check(s >= 1'000'000, "franja de 2e12: stride >= 1e6 (cabida garantizada)");
        check(computePopulationStride(2.0, franja) >= s, "stride monotono con el zoom-out");
    }

    // --- populationQuadWidth ---
    {
        check(populationQuadWidth(2.1, 3) == 2.1, "ancho == upx (1 px exactos)");
        check(populationQuadWidth(0.2, 1) == 1.0, "celda > 1 px: se pinta la celda entera");
        check(populationQuadWidth(1.0, 1) == 1.0, "upx = 1: celda exacta");
        check(populationQuadWidth(5.0, 3) == 3.0, "stride doblado: ancho topado en stride");
    }

    // --- buildPopulationGeometry ---
    const Origin origen{0.0, 0.0};
    const CellRange todo{0, 7, 0, 4};

    {
        const auto pop = population({{3, 2}});
        const std::vector<float> esperado = {3, 2, 4, 2, 4, 3,
                                             3, 2, 4, 3, 3, 3};
        check(buildPopulationGeometry(grid, origen, pop, todo, 1, 1.0) == esperado,
              "celula viva: 12 floats exactos (dos triangulos)");
    }
    {
        check(buildPopulationGeometry(grid, origen, {}, todo, 1, 1.0).empty(),
              "poblacion vacia => sin geometria");
        check(buildPopulationGeometry(grid, origen, population({{1, 1}}), CellRange{}, 1, 1.0)
                  .empty(),
              "rango vacio => sin geometria");
        check(buildPopulationGeometry(Grid{0, 0}, origen, population({{1, 1}}), todo, 1, 1.0)
                  .empty(),
              "grid vacia => sin geometria");
    }
    {
        const auto pop = population({{9, 9}});
        check(buildPopulationGeometry(grid, origen, pop, todo, 1, 1.0).empty(),
              "culling: celula fuera del rango visible no se dibuja");
    }
    {
        const auto pop = population({{3, 2}});
        const Origin rebase{3.0, 2.0};
        const auto v = buildPopulationGeometry(grid, rebase, pop, todo, 1, 1.0);
        check(v.size() == 12 && v[0] == 0.0f && v[1] == 0.0f && v[4] == 1.0f && v[5] == 1.0f,
              "rebasing: vertices relativos al origin");
    }
    {
        const Grid g10{10, 10};
        const auto pop = population({{6, 6}, {7, 7}});
        const CellRange v10{0, 9, 0, 9};
        const auto v = buildPopulationGeometry(g10, origen, pop, v10, 4, 4.2);
        check(quads(v) == 1 && hasAnchor(v, 4.0f, 4.0f),
              "dos celulas del mismo bloque => un punto en el ancla (4,4)");
        const CellRange franja{6, 7, 6, 7};
        const auto f = buildPopulationGeometry(g10, origen, pop, franja, 4, 4.2);
        check(quads(f) == 1 && f[0] == 4.0f && f[1] == 4.0f,
              "franja dentro de un bloque: se pinta el ancla absoluta");
    }
    {
        const Grid g100{100, 100};
        const auto pop = population({{0, 0}, {5, 0}});
        const CellRange v100{0, 99, 0, 99};
        const auto v = buildPopulationGeometry(g100, origen, pop, v100, 2, 2.0);
        check(quads(v) == 2 && hasAnchor(v, 0.0f, 0.0f) && hasAnchor(v, 4.0f, 0.0f),
              "celulas en bloques distintos => un punto por bloque");

        const CellRange panA{0, 29, 0, 29};
        const CellRange panB{4, 33, 0, 29};
        const auto a = buildPopulationGeometry(g100, origen, pop, panA, 2, 2.0);
        const auto b = buildPopulationGeometry(g100, origen, pop, panB, 2, 2.0);
        check(hasAnchor(a, 4.0f, 0.0f) && hasAnchor(b, 4.0f, 0.0f),
              "pan: el ancla absoluta (4,0) sale en ambos rangos");
    }
    {
        const Grid g8{8, 8};
        const auto pop = population({{7, 7}});
        const CellRange v8{0, 7, 0, 7};
        const auto v = buildPopulationGeometry(g8, origen, pop, v8, 4, 4.5);
        check(quads(v) == 1 && v[0] == 4.0f && v[1] == 4.0f && v[4] == 8.0f && v[5] == 8.0f,
              "punto del bloque de borde clampeado exactamente al borde");
    }
    {
        const Grid g2k{2000, 2000};
        std::vector<life::CellKey> llenos;
        llenos.reserve(2000u * 2000u);
        for (std::int64_t c = 0; c < 2000; ++c) {
            for (std::int64_t f = 0; f < 2000; ++f) {
                llenos.push_back(life::packCell(c, f));
            }
        }
        const CellRange v2k{0, 1999, 0, 1999};
        const std::int64_t s = computePopulationStride(1.0, v2k);
        const auto v = buildPopulationGeometry(g2k, origen, llenos, v2k, s, 1.0);
        check(s == 2, "stride 2 para el cuadrado lleno");
        check(quads(v) == 1'000'000u, "cada bloque vivo cuenta (nada desaparece)");
        check(quads(v) <= static_cast<std::size_t>(life::kMaxPointsPerUpload),
              "y nunca pasa del presupuesto de la subida");
    }
    {
        const Grid g100{100, 100};
        const auto pop = population({{3, 3}, {4, 3}, {50, 50}, {99, 99}});
        const CellRange v100{0, 99, 0, 99};
        const auto a = buildPopulationGeometry(g100, origen, pop, v100, 4, 3.5);
        const auto b = buildPopulationGeometry(g100, origen, pop, v100, 4, 3.5);
        check(a == b && quads(a) == 4, "geometria determinista (4 bloques: (0,0)x2,(48,48),(96,96))");
        check(hasAnchor(a, 96.0f, 96.0f), "el bloque (99,99) ancla en (96,96)");
    }

    if (failures != 0) {
        std::printf("test_population: %d fallo(s) (tras %d asserts)\n", failures,
                    static_cast<int>(assertSites.size()));
        return 1;
    }
    std::printf("test_population: OK (%d asserts)\n", static_cast<int>(assertSites.size()));
    return 0;
}
