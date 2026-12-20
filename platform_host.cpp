/* Plataforma de PRUEBA para PC (sin ventana): genera capturas PPM con un guion de botones. */
#include "../source/common.h"
#include <sys/stat.h>
#include <string.h>
extern int appMain();
static int frame = 0;
static double tm = 0;
static const char* script[][2] = {};
bool plat_init() { return true; }
void plat_present(const u32* fbp) {
    static const int shots[] = { 20, 90, 130, 170, 230, 300, 380, 470, 600, 700, 760, 800 };
    for (size_t i = 0; i < sizeof(shots) / sizeof(shots[0]); i++) if (frame == shots[i]) {
        char n[64]; snprintf(n, sizeof(n), "/tmp/shot_%03d.ppm", frame);
        FILE* o = fopen(n, "wb"); fprintf(o, "P6\n%d %d\n255\n", SW, SH);
        for (int k = 0; k < SW * SH; k++) { u32 c = fbp[k]; fputc((c >> 16) & 255, o); fputc((c >> 8) & 255, o); fputc(c & 255, o); }
        fclose(o);
    }
    frame++; tm += 1.0 / 60.0;
}
static void press(Pad& p, int b, int f, int at) { if (f == at || f == at + 1) p.b[b] = true; }
void plat_poll(Pad* pads) {
    for (int i = 0; i < 4; i++) { memset(&pads[i], 0, sizeof(Pad)); }
    pads[0].on = true; pads[1].on = true;
    int f = frame;
    Pad& p = pads[0];
    press(p, B_X, f, 40);      /* titulo -> menu */
    press(p, B_DOWN, f, 100); press(p, B_X, f, 140);  /* multijugador */
    press(p, B_X, f, 150); press(pads[1], B_X, f, 160);
    press(p, B_START, f, 175);
    press(p, B_X, f, 215); press(pads[1], B_X, f, 220);
    press(p, B_X, f, 300);     /* nivel 1 */
    if (f > 330 && f < 700) { p.b[B_UP] = true; pads[1].b[B_R2] = true; }
    if (f == 520) p.b[B_X] = true;
    if (f > 3 * 60 + 740) {}
    if (f >= 830) { extern bool g_quit; g_quit = true; }
}
bool plat_running() { return true; }
double plat_time() { return tm; }
const char* plat_dir() { return "/tmp/hwdata/"; }
void plat_audio_start(void (*mix)(float*, int)) { (void)mix; }
void plat_shutdown() {}
void plat_mkdir(const char* p) { mkdir(p, 0777); }
int main() { mkdir("/tmp/hwdata", 0777); return appMain(); }
