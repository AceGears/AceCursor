// Dev tool: renders contact sheets for visual review.
#include "../src/core/rig.h"
#include <cstdio>
using namespace ace;
int main(int argc, char** argv) {
    auto& all = allSpecies(); Surface s(8 * 190, 7 * 170); plutovg_canvas_t* c = s.canvas();
    setColor(c, Color::hex(0xE9E4DA)); plutovg_canvas_paint(c);
    DrawStyle st; Pose p;
    for (int i = 0; i < 8; i++) drawCharacter(c, all[0], p, i * PI / 4, {95.f + i * 190, 140}, 1.6f, st);
    for (size_t i = 0; i < all.size(); i++) drawCharacter(c, all[i], p, PI / 4 + (i % 2 ? .35f : 0), {95.f + (i % 8) * 190, 310.f + (i / 8) * 170}, 1.6f, st);
    for (int i = 0; i < 8; i++) drawCharacter(c, all[i], p, PI / 2, {95.f + i * 190, 140.f + 170 * 4}, 1.6f, st);
    for (int i = 0; i < 8; i++) drawCharacter(c, all[12 + i % 7], p, 0, {95.f + i * 190, 140.f + 170 * 5}, 1.6f, st);
    setColor(c, Color::hex(0x1b1d26)); plutovg_canvas_fill_rect(c, 0, 1020, 1520, 170);
    for (int i = 0; i < 8; i++) drawCharacter(c, all[(i * 5 + 1) % 12], p, PI / 3, {95.f + i * 190, 1160}, 1.6f, st);
    plutovg_surface_write_to_png(s.raw(), argv[1]);
}
