#include "level.h"

const char* objName[O_COUNT] = { "INICIO", "META", "PINCHOS", "SIERRA", "MINA", "TURBO", "RESORTE", "CAJA", "ROCA", "CHECKPOINT", "ESTRELLA" };
std::vector<Level> builtin;

void Poly::calc() {
    minx = miny = 1e9f; maxx = maxy = -1e9f;
    for (size_t i = 0; i < p.size(); i++) {
        if (p[i].x < minx) minx = p[i].x; if (p[i].x > maxx) maxx = p[i].x;
        if (p[i].y < miny) miny = p[i].y; if (p[i].y > maxy) maxy = p[i].y;
    }
}

void Level::finalize() {
    float k = -1e9f;
    for (size_t i = 0; i < polys.size(); i++) { polys[i].calc(); if (polys[i].miny > k) k = polys[i].miny; }
    if (polys.empty()) k = 0;
    killY = k + 900;
}

bool pointInPoly(const Poly& P, V2 p) {
    bool in = false;
    int n = (int)P.p.size();
    for (int i = 0, j = n - 1; i < n; j = i++) {
        const V2& a = P.p[j]; const V2& b = P.p[i];
        if ((a.y > p.y) != (b.y > p.y)) {
            float xi = a.x + (p.y - a.y) * (b.x - a.x) / (b.y - a.y);
            if (p.x < xi) in = !in;
        }
    }
    return in;
}

bool insideSolid(const Level& L, V2 p) {
    for (size_t i = 0; i < L.polys.size(); i++) {
        const Poly& P = L.polys[i];
        if (p.x < P.minx || p.x > P.maxx || p.y < P.miny || p.y > P.maxy) continue;
        if (pointInPoly(P, p)) return true;
    }
    return false;
}

int themeMusic(int theme) { return 1 + (theme % 6); }

/* ---------- save / load (texto simple) ---------- */
bool saveLevel(const Level& L, const char* path) {
    FILE* f = fopen(path, "w");
    if (!f) return false;
    fprintf(f, "HWM1\nN %s\nT %d\n", L.name.c_str(), L.theme);
    for (size_t i = 0; i < L.polys.size(); i++) {
        fprintf(f, "P %d", (int)L.polys[i].p.size());
        for (size_t k = 0; k < L.polys[i].p.size(); k++) fprintf(f, " %.1f %.1f", L.polys[i].p[k].x, L.polys[i].p[k].y);
        fprintf(f, "\n");
    }
    for (size_t i = 0; i < L.objs.size(); i++) fprintf(f, "O %d %.1f %.1f %.3f %.2f\n", L.objs[i].t, L.objs[i].x, L.objs[i].y, L.objs[i].a, L.objs[i].s);
    fclose(f);
    return true;
}

bool loadLevel(Level& L, const char* path) {
    FILE* f = fopen(path, "r");
    if (!f) return false;
    static char line[32768];
    if (!fgets(line, sizeof(line), f) || strncmp(line, "HWM1", 4)) { fclose(f); return false; }
    L = Level();
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == 'N' && line[1] == ' ') { L.name = line + 2; while (!L.name.empty() && (L.name[L.name.size() - 1] == '\n' || L.name[L.name.size() - 1] == '\r')) L.name.erase(L.name.size() - 1); }
        else if (line[0] == 'T') L.theme = atoi(line + 2);
        else if (line[0] == 'P') {
            char* s = line + 2; char* e;
            int n = (int)strtol(s, &e, 10); s = e;
            Poly P;
            for (int i = 0; i < n; i++) { float x = strtof(s, &e); s = e; float y = strtof(s, &e); s = e; P.p.push_back(V2(x, y)); }
            if (P.p.size() >= 3) L.polys.push_back(P);
        } else if (line[0] == 'O') {
            Obj o; int t;
            if (sscanf(line + 2, "%d %f %f %f %f", &t, &o.x, &o.y, &o.a, &o.s) == 5 && t >= 0 && t < O_COUNT) { o.t = t; L.objs.push_back(o); }
        }
    }
    fclose(f);
    L.finalize();
    return true;
}

Level makeTemplate() {
    Level L; L.name = "MI MAPA"; L.theme = 0;
    Poly P;
    P.p.push_back(V2(-400, 0)); P.p.push_back(V2(2400, 0)); P.p.push_back(V2(2400, 800)); P.p.push_back(V2(-400, 800));
    L.polys.push_back(P);
    Obj s = { O_SPAWN, 0, 0, 0, 1 }; L.objs.push_back(s);
    Obj e = { O_FINISH, 2200, 0, 0, 1 }; L.objs.push_back(e);
    L.finalize();
    return L;
}

/* ---------- constructor de niveles por recetas ---------- */
struct Builder {
    Level L;
    std::vector<V2> run;
    float x, y;
    int fcount;
    void begin() { run.clear(); x = -400; y = 0; run.push_back(V2(x, y)); fcount = 0; }
    void pt(float nx, float ny) { run.push_back(V2(nx, ny)); x = nx; y = ny; }
    void flat(float len) { pt(x + len, y); }
    void slope(float len, float dy) {
        float x0 = x, y0 = y; int n = (int)(len / 24); if (n < 2) n = 2;
        for (int i = 1; i <= n; i++) { float t = i / (float)n; float s = t * t * (3 - 2 * t); pt(x0 + len * t, y0 + dy * s); }
    }
    float gy(float xq) {
        for (int i = (int)run.size() - 1; i > 0; i--)
            if (run[i - 1].x <= xq && xq <= run[i].x) { float t = (xq - run[i - 1].x) / (run[i].x - run[i - 1].x + 1e-6f); return run[i - 1].y + (run[i].y - run[i - 1].y) * t; }
        return y;
    }
    void obj(int t, float ox, float oy, float a = 0, float s = 1) { Obj o; o.t = t; o.x = ox; o.y = oy; o.a = a; o.s = s; L.objs.push_back(o); }
    void closeRun() {
        if (run.size() < 2) { run.clear(); return; }
        Poly P; P.p = run;
        float maxy = -1e9f; for (size_t i = 0; i < run.size(); i++) if (run[i].y > maxy) maxy = run[i].y;
        P.p.push_back(V2(run.back().x, maxy + 900)); P.p.push_back(V2(run.front().x, maxy + 900));
        P.calc(); L.polys.push_back(P); run.clear();
    }
    void pit(float len) {
        float gx = x, gy0 = y; closeRun();
        float fy = gy0 + 260;
        Poly F; F.p.push_back(V2(gx - 60, fy)); F.p.push_back(V2(gx + len + 60, fy)); F.p.push_back(V2(gx + len + 60, fy + 500)); F.p.push_back(V2(gx - 60, fy + 500));
        F.calc(); L.polys.push_back(F);
        obj(O_SPIKE, gx + len / 2, fy, 0, (len + 90) / 60.0f);
        x = gx + len; run.push_back(V2(x, y));
    }
    void crate(float cx, float cy) { obj(O_CRATE, cx, cy, 0, 1); }
    void cmd(char c) {
        float x0 = x;
        switch (c) {
        case 'f': flat(120); if ((++fcount) % 3 == 0) obj(O_TOKEN, x0 + 60, y - 34); break;
        case 'F': flat(260); break;
        case 'u': slope(160, -50); break;
        case 'U': slope(170, -65); break;
        case 'd': slope(160, 50); break;
        case 'D': slope(170, 65); break;
        case 'h': slope(120, -40); slope(120, 40); break;
        case 'v': slope(100, 35); slope(100, -35); break;
        case 'j': flat(40); obj(O_BOOST, x + 30, y, 0, 1.2f); flat(80); slope(90, -34); pit(120); flat(140); break;
        case 'J': flat(40); obj(O_BOOST, x + 30, y, 0, 1.2f); obj(O_BOOST, x + 90, y, 0, 1.2f); flat(130); slope(100, -45); pit(190); flat(160); break;
        case 's': flat(170); obj(O_SPIKE, x0 + 85, y, 0, 1.0f); break;
        case 'S': flat(220); obj(O_SPIKE, x0 + 110, y, 0, 1.7f); break;
        case 'w': flat(170); obj(O_SAW, x0 + 85, y - 3, 0, 1.0f); break;
        case 'm': flat(170); obj(O_MINE, x0 + 85, y - 10, 0, 1.0f); break;
        case 'b': flat(130); obj(O_BOOST, x0 + 65, y, 0, 1.0f); break;
        case 'r': flat(150); obj(O_SPRING, x0 + 75, y, 0, 1.0f); break;
        case 'c': flat(220); crate(x0 + 120, y - 14); crate(x0 + 150, y - 14); crate(x0 + 135, y - 43); break;
        case 'C': flat(260); for (int r = 0; r < 2; r++) for (int k = 0; k < 3; k++) crate(x0 + 120 + k * 30, y - 14 - r * 29); break;
        case 'o': slope(170, -65); { float bx = x - 22; obj(O_BOULDER, bx, gy(bx) - 44, 0, 1); } flat(160); break;
        case 'k': flat(100); obj(O_CHECK, x0 + 50, y); break;
        case 't': flat(190); for (int i = 0; i < 5; i++) obj(O_TOKEN, x0 + 40 + i * 28, y - 32 - 20 * sinf(3.14159f * i / 4.0f)); break;
        case 'T': flat(120); for (int i = 0; i < 3; i++) obj(O_TOKEN, x0 + 30 + i * 30, y - 28); break;
        case 'E': flat(160); obj(O_FINISH, x - 30, y); flat(300); closeRun(); break;
        }
    }
    void build(const char* name, int theme, const char* recipe) {
        L = Level(); L.name = name; L.theme = theme; begin();
        flat(560);
        obj(O_SPAWN, 0, 0);
        for (const char* c = recipe; *c; c++) cmd(*c);
        if (!run.empty()) closeRun();
        L.finalize();
    }
};

void buildLevels() {
    builtin.clear();
    struct R { const char* n; int t; const char* r; };
    static const R recs[] = {
        { "PASEO SOLEADO", 0, "FfuhfdfkfbftfhfdfE" },
        { "COLINAS VERDES", 0, "FfuhhdfsfkfbfvTfuhfdfE" },
        { "CAMINO DE CAJAS", 0, "FcfhfdfkfcfuhfvbfCfE" },
        { "SALTO DE FE", 0, "FfbjfdfkfjfhdfTfJfE" },
        { "CUIDADO PINCHOS", 0, "FfsfuhfSfdfkfsfvfsfbfE" },
        { "DESIERTO ARDIENTE", 1, "FfuhdfmfbfkfhfmfjfsfdfE" },
        { "DUNAS LOCAS", 1, "FhhhdfvvfkufhhdfwfhfbfE" },
        { "LA ROCA RODANTE", 1, "FfuofdfkfbfuoffhfdfE" },
        { "CANON SALVAJE", 1, "FfDfuUfdfkfmfjfsfwfUdfE" },
        { "CUEVA OSCURA", 2, "FfuhfwfmfdfkfSfhfwfbfjfsfE" },
        { "MINAS EXPLOSIVAS", 2, "FfmfmfkfumfdfmfbfsfmfjfwfE" },
        { "TUNELES DE SIERRA", 2, "FfwfwfhfkfwfbfwfjfSfwfdfE" },
        { "VALLE HELADO", 3, "FfhdfbfkfvvfbfjfuhfrfdfE" },
        { "MONTANA NEVADA", 3, "FfuuhhdfbfkfuuuhdfrjfhfE" },
        { "AVALANCHA", 3, "FfuofdfkfuofhfbjfuofdfE" },
        { "FABRICA LOCA", 4, "FfcfwfbfkfsfrmfcfjfwfSfE" },
        { "LINEA DE MONTAJE", 4, "FfCfwfmfkfbJfsfcfmfwfE" },
        { "REACTOR", 4, "FfmfwfSfkfJfmfwfCfrfsfE" },
        { "RAMPAS INFERNALES", 5, "FfbjfkfJfmfjfSfJfwfmfE" },
        { "LAGO DE LAVA", 5, "FfsfwfmfkfbjfSfmfJfswfE" },
        { "CAOS TOTAL", 5, "FfcowfmkfbjfsSfrfCfJfwmfE" },
        { "TORRE LOCA", 0, "FUfdUfdfkUfdUfbJfE" },
        { "MARATON", 0, "FfuhfdfbfkfsfwfmfjfhdfkfcfbJfsfwfmfkfCfuofdfE" },
        { "LA GRAN META", 5, "FfsmwfbjfkfJmSfrCfowfmJfsfwmfE" },
        { "AUTOPISTA VERDE", 0, "FfbtfuhhfdfkfsbfjfhfcfdfwfE" },
        { "PRADERA TRAICIONERA", 0, "FfmfhfscfkfuhfdfwfrfbjfsfE" },
        { "CIRCUITO DE CAJAS", 0, "FcfCfkfcfhdfCfbfcfjfsfE" },
        { "SALTOS Y PINCHOS", 0, "FfJfsfkfjfSfhfJfsfwfjfE" },
        { "PUEBLO FANTASMA", 1, "FfwfkfmfhfSfdfbfjfmfwfsfE" },
        { "MESETA DE FUEGO", 1, "FfuhfmfSfkfbJfhdfmfwfsfE" },
        { "OASIS ROTO", 1, "FfvvfrfkfwfbfjfCfmfhfE" },
        { "TORMENTA DE ARENA", 1, "FfmfwfuohfkfbJfsfmfSfE" },
        { "GRUTA DE CRISTAL", 2, "FfhfwfkfvfmfbjfSfhfwfJfE" },
        { "RIO SUBTERRANEO", 2, "FfvfsfwfkfvfmfrfjfhfSfwfE" },
        { "PASADIZO SECRETO", 2, "FfcfwfmfkfbJfhfsfwfmfE" },
        { "ABISMO", 2, "FfmfjfwfkfJfSfmfJfwfsfE" },
        { "TOBOGAN HELADO", 3, "FfdfbfdfkfvfrfjfhfdfbfJfE" },
        { "CUMBRE BLANCA", 3, "FfuUhfkfwfrfbjfsfhfSfE" },
        { "LAGO CONGELADO", 3, "FfsfrfkfmfbjfcfhfwfJfE" },
        { "VENTISQUERO", 3, "FfuofkfbjfmfuofsfJfwfE" },
        { "CINTA TRANSPORTADORA", 4, "FfbfsfwfkfcfmfJfSfrfwfE" },
        { "PRENSA INDUSTRIAL", 4, "FfCfmfkfwfbfjfCfsfrfSfE" },
        { "ALTO HORNO", 4, "FfwfmfsfkfJfwfmfCfSfrfE" },
        { "SALA DE MAQUINAS", 4, "FfcmwfkfbjfSfwfmfCfJfsfE" },
        { "PUENTE DE LAVA", 5, "FfbjfmfkfJfwfSfmfjfsfE" },
        { "VOLCAN", 5, "FfuUfmfkfwfbJfSfhdfmfsfE" },
        { "CAMINO AL INFIERNO", 5, "FfmwsfkfJfSfmfwfJfsfmfE" },
        { "GRAN FINAL DEL CAOS", 5, "FfsmwbjfkfJmSfCfowfmJfsfwmfJfE" }
    };
    for (size_t i = 0; i < sizeof(recs) / sizeof(recs[0]); i++) {
        Builder b; b.build(recs[i].n, recs[i].t, recs[i].r);
        builtin.push_back(b.L);
    }
}
