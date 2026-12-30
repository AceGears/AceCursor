// Dev tool: simulates a real pointer session and writes a contact strip of what happens.
#include "../src/core/behavior.h"
#include <cstdio>
using namespace ace;
int main(int, char** argv) {
    Character c(3); Motion m; Pointer p; p.pos = {200, 200}; Surface s(10 * 160, 5 * 150); auto cv = s.canvas(); setColor(cv, Color::hex(0xE9E4DA)); plutovg_canvas_paint(cv); DrawStyle st; int shot = 0; Act last = (Act)-1;
    for (int f = 0; f < 60 * 75; f++) { float t = f / 60.f; Pointer q = p; if (t < 4) q.pos = {200 + t * 60, 200}; else if (t < 6) q.pos = {440 - (t - 4) * 330, 200 + (t - 4) * 160}; else q.pos = {-220, 520}; if (f == 420) q.leftDown = 1, q.left = true; if (f == 480) q.rightDown = 1; if (f == 540) q.doubleClick = 1; if (t > 71) q.pos = {200, 300}; p.pos = q.pos;
        c.update(1 / 60.f, q, m, Mode::Companion); if (c.act() != last) { printf("%.2f %s h=%.2f\n", t, actName(c.act()), c.heading()); last = c.act(); }
        if (f % 90 == 45 && shot < 50) { c.drawAt(cv, {80.f + shot % 10 * 160, 125.f + shot / 10 * 150}, 1.45f, st); shot++; } }
    plutovg_surface_write_to_png(s.raw(), argv[1]);
}
