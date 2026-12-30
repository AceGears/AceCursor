// Dev tool: one row per action, sampled over its length.
#include "../src/core/behavior.h"
#include <cstdlib>
using namespace ace;
int main(int argc, char** argv) {
    int from = atoi(argv[2]), n = atoi(argv[3]), spi = argc > 4 ? atoi(argv[4]) : 0; float h = argc > 5 ? atof(argv[5]) : .5f; const int C = 9;
    Surface s(C * 165, n * 165); auto c = s.canvas(); setColor(c, Color::hex(0xE9E4DA)); plutovg_canvas_paint(c); DrawStyle st; auto& sp = allSpecies()[spi];
    for (int r = 0; r < n; r++) for (int i = 0; i < C; i++) { int id = from + r; Pose p;
        if (id < 3) p = Character::sample(Act::Move, 0, id, i / (float)C, sp); else { Act a = (Act)(id - 3 + 2); float D = Character::duration(a); p = Character::sample(a, D < 1e8 ? D * (i + .5f) / C : i * .4f, 0, 0, sp); }
        drawCharacter(c, sp, p, h, {82.f + i * 165, 138.f + r * 165}, 1.6f, st); }
    plutovg_surface_write_to_png(s.raw(), argv[1]);
}
