#include "../source/game.h"
#include "../source/gfx.h"
#include "../source/audio.h"
Pad padCur[4], padPrev[4];
bool anyHit(int b) { return false; }
static void ppm(const char* f) { FILE* o = fopen(f, "wb"); fprintf(o, "P6\n%d %d\n255\n", SW, SH); for (int i = 0; i < SW * SH; i++) { u32 c = fb[i]; fputc((c >> 16) & 255, o); fputc((c >> 8) & 255, o); fputc(c & 255, o); } fclose(o); }
int main(int argc, char** argv) {
    buildLevels();
    int lvl = argc > 1 ? atoi(argv[1]) : 0, veh = argc > 2 ? atoi(argv[2]) : 0, secs = argc > 3 ? atoi(argv[3]) : 30, hopMode = argc > 4 ? atoi(argv[4]) : 1;
    static Game g;
    int vs[4] = { veh, 1, 2, 3 }, ps[4] = { 0, 1, 2, 3 };
    g.init(builtin[lvl], 1, vs, ps);
    padCur[0].on = true;
    float lastx = 0;
    for (int f = 0; f < secs * 60; f++) {
        memcpy(padPrev, padCur, sizeof(padCur));
        padCur[0].b[B_UP] = true;
        padCur[0].b[B_X] = hopMode && ((f / 40) % 3 == 0) && (f % 40 == 0);
        if (g.pl[0].alive == false && g.pl[0].deadT > 0.5f) padCur[0].b[B_TR] = (f % 2 == 0); else padCur[0].b[B_TR] = false;
        g.update(1.0f / 60);
        float x = g.w.n[g.pl[0].seat].p.x, y = g.w.n[g.pl[0].seat].p.y;
        if (isnan(x) || isnan(y)) { printf("NAN at frame %d\n", f); return 1; }
        if (f % 120 == 0) printf("t=%4.1f x=%7.1f y=%7.1f alive=%d fin=%d tok=%d\n", f / 60.0f, x, y, g.pl[0].alive, g.pl[0].finished, g.pl[0].tokens);
        if (f == secs * 60 / 2 || f == secs * 60 - 1) { g.draw(); char n[64]; sprintf(n, "/tmp/frame_%d_%d_%d.ppm", lvl, veh, f); ppm(n); }
        lastx = x;
        if (g.state == 3) { printf("FINISHED at %.1f\n", g.time); break; }
    }
    printf("end x=%.1f\n", lastx);
    return 0;
}
