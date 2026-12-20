#include "game.h"
#include "gfx.h"

struct Theme { u32 skyT, skyB, hill1, hill2, fill, fill2, top, line; };
static Theme TH[6];
static bool thInit = false;
static void initThemes() {
    if (thInit) return; thInit = true;
    TH[0] = { rgb(110, 185, 235), rgb(225, 244, 252), rgb(120, 180, 125), rgb(95, 155, 105), rgb(160, 112, 64), rgb(135, 92, 52), rgb(96, 186, 62), rgb(40, 28, 16) };
    TH[1] = { rgb(238, 170, 100), rgb(252, 228, 170), rgb(220, 155, 92), rgb(196, 126, 76), rgb(208, 152, 88), rgb(182, 128, 70), rgb(238, 200, 120), rgb(70, 40, 20) };
    TH[2] = { rgb(18, 14, 34), rgb(54, 42, 78), rgb(46, 38, 70), rgb(32, 26, 52), rgb(88, 78, 100), rgb(68, 60, 80), rgb(125, 112, 150), rgb(14, 10, 22) };
    TH[3] = { rgb(140, 185, 230), rgb(236, 244, 255), rgb(205, 225, 245), rgb(172, 198, 226), rgb(122, 142, 176), rgb(100, 120, 154), rgb(248, 252, 255), rgb(30, 40, 64) };
    TH[4] = { rgb(80, 82, 96), rgb(152, 152, 158), rgb(112, 112, 124), rgb(94, 94, 106), rgb(118, 100, 86), rgb(94, 80, 70), rgb(220, 178, 52), rgb(30, 24, 20) };
    TH[5] = { rgb(70, 8, 10), rgb(230, 92, 22), rgb(118, 26, 22), rgb(84, 16, 16), rgb(76, 44, 44), rgb(58, 32, 34), rgb(240, 100, 24), rgb(20, 6, 6) };
}

static V2 gC; static float gZ = 1;
static inline float SX(float x) { return (x - gC.x) * gZ + SW * 0.5f; }
static inline float SY(float y) { return (y - gC.y) * gZ + SH * 0.5f; }

void drawStar(float x, float y, float r, u32 c) {
    V2 p[10];
    for (int i = 0; i < 10; i++) { float a = -1.5708f + i * 0.62832f; float rr = (i & 1) ? r * 0.45f : r; p[i] = V2(x + cosf(a) * rr, y + sinf(a) * rr); }
    gPoly(p, 10, c);
}

void drawBackground(int theme, V2 cam, float zoom, float t) {
    initThemes();
    const Theme& T = TH[theme % 6];
    gGradient(0, SH, T.skyT, T.skyB);
    float camy = cam.y * zoom;
    /* sol / luna */
    if (theme == 0 || theme == 1 || theme == 3) { gCircle(500, 70, 28, mixc(T.skyB, rgb(255, 245, 190), 0.8f)); gCircle(500, 70, 20, rgb(255, 245, 190)); }
    if (theme == 2) { for (int i = 0; i < 40; i++) { int sx = (i * 97 + 13) % SW, sy = (i * 53 + 7) % 160; gRect(sx, sy, 1, 1, rgb(200, 200, 255)); } }
    if (theme == 5) { gCircle(320, 200, 90, mixc(T.skyB, rgb(255, 180, 60), 0.5f)); }
    /* nubes */
    if (theme == 0 || theme == 1 || theme == 3) {
        for (int i = 0; i < 6; i++) {
            float cx = fmodf(i * 260.0f - cam.x * 0.12f * zoom + 4000.0f, 1560.0f) - 260.0f;
            float cy = 50 + (i * 37) % 70 - camy * 0.03f;
            u32 cc = theme == 1 ? rgb(255, 238, 205) : rgb(255, 255, 255);
            gCircle(cx, cy, 16, cc); gCircle(cx + 18, cy + 4, 13, cc); gCircle(cx - 18, cy + 5, 12, cc); gCircle(cx + 6, cy - 8, 13, cc);
        }
    }
    /* colinas parallax */
    for (int layer = 0; layer < 2; layer++) {
        float par = layer == 0 ? 0.18f : 0.38f;
        u32 col = layer == 0 ? T.hill1 : T.hill2;
        float base = SH * (layer == 0 ? 0.60f : 0.72f) - camy * par * 0.4f;
        for (int x = 0; x < SW; x += 4) {
            float wx = x + cam.x * zoom * par;
            float h;
            if (theme == 2) h = fabsf(sinf(wx * 0.017f + layer)) * 60 + fabsf(sinf(wx * 0.041f)) * 24;
            else if (theme == 4) h = (fmodf(wx * 0.7f, 90.0f) < 60 ? 46.0f : 18.0f) + sinf(wx * 0.01f) * 12;
            else h = sinf(wx * 0.011f + layer * 2) * 30 + sinf(wx * 0.027f) * 14 + 34;
            int y = (int)(base - h);
            gRect(x, y, 4, SH - y, col);
        }
    }
    if (theme == 2) { /* estalactitas */
        for (int x = 0; x < SW; x += 24) { float wx = x + cam.x * zoom * 0.5f; int h = 20 + (int)(fabsf(sinf(wx * 0.05f)) * 50); V2 p[3] = { V2((float)x, 0), V2((float)x + 24, 0), V2((float)x + 12, (float)h) }; gPoly(p, 3, rgb(36, 30, 54)); }
    }
    if (theme == 3) { for (int i = 0; i < 70; i++) { float fx = fmodf(i * 53.0f + t * (14 + i % 5 * 6) * 0.3f + sinf(t + i) * 8, SW); float fy = fmodf(i * 31.0f + t * (40 + i % 4 * 18), SH); gRect((int)fx, (int)fy, 2, 2, rgb(255, 255, 255)); } }
    if (theme == 5) { gRectA(0, SH - 60, SW, 60, rgb(255, 90, 20), 70); for (int i = 0; i < 30; i++) { float fx = fmodf(i * 71.0f + sinf(t * 0.7f + i) * 20, SW); float fy = SH - fmodf(t * (30 + i % 5 * 12) + i * 47.0f, SH); gRect((int)fx, (int)fy, 2, 2, rgb(255, 170, 40)); } }
    if (theme == 4) { for (int i = 0; i < 4; i++) { float gx = fmodf(i * 220.0f - cam.x * zoom * 0.25f + 4000, 900.0f) - 100; float gyy = 90 + (i % 2) * 70 - camy * 0.05f; float rot = t * (i % 2 ? 0.4f : -0.4f); gCircle(gx, gyy, 34, rgb(100, 100, 112)); for (int k = 0; k < 8; k++) { float a = rot + k * 0.7854f; gLine(gx, gyy, gx + cosf(a) * 42, gyy + sinf(a) * 42, rgb(100, 100, 112), 7); } gCircle(gx, gyy, 12, rgb(70, 70, 80)); } }
}

void drawTerrain(const Level& L, V2 cam, float zoom) {
    initThemes();
    const Theme& T = TH[L.theme % 6];
    gC = cam; gZ = zoom;
    for (size_t pi = 0; pi < L.polys.size(); pi++) {
        const Poly& P = L.polys[pi];
        if (SX(P.maxx) < -4 || SX(P.minx) > SW + 4 || SY(P.maxy) < -4 || SY(P.miny) > SH + 4) continue;
        int n = (int)P.p.size();
        static std::vector<V2> sp; sp.resize(n);
        double area = 0;
        for (int i = 0; i < n; i++) { sp[i] = V2(SX(P.p[i].x), SY(P.p[i].y)); const V2& a = P.p[i]; const V2& b = P.p[(i + 1) % n]; area += a.x * b.y - b.x * a.y; }
        gPoly(&sp[0], n, T.fill);
        /* bandas de profundidad */
        gPoly(&sp[0], n, T.fill);
        float sgn = area > 0 ? 1.0f : -1.0f;
        for (int i = 0, j = n - 1; i < n; j = i++) {
            V2 a = sp[j], b = sp[i];
            if ((a.x < -8 && b.x < -8) || (a.x > SW + 8 && b.x > SW + 8)) continue;
            V2 d = P.p[i] - P.p[j];
            float l = d.len(); if (l < 1e-3f) continue;
            V2 out = V2(d.y, -d.x) * (sgn / l);
            if (out.y < -0.30f) {
                /* franja superior (cesped/nieve/arena) */
                gLine(a.x, a.y + 2.5f * zoom, b.x, b.y + 2.5f * zoom, T.top, 6.0f * zoom);
                gLine(a.x, a.y + 6.5f * zoom, b.x, b.y + 6.5f * zoom, T.fill2, 3.0f * zoom);
            }
        }
        for (int i = 0, j = n - 1; i < n; j = i++) {
            V2 a = sp[j], b = sp[i];
            if ((a.x < -8 && b.x < -8) || (a.x > SW + 8 && b.x > SW + 8)) continue;
            if ((a.y > SH + 8 && b.y > SH + 8)) continue;
            gLine(a.x, a.y, b.x, b.y, T.line, 2.0f * zoom < 1.6f ? 1.0f : 2.0f * zoom);
        }
    }
}

static void dline(V2 a, V2 b, u32 c, float th) { gLine(SX(a.x), SY(a.y), SX(b.x), SY(b.y), c, th * gZ); }

static V2 rot(V2 v, float a) { float c = cosf(a), s = sinf(a); return V2(v.x * c - v.y * s, v.x * s + v.y * c); }

void drawObjStatic(const Obj& o, V2 cam, float zoom, float t, bool dyn) {
    gC = cam; gZ = zoom;
    V2 P(o.x, o.y);
    float s = o.s;
    switch (o.t) {
    case O_SPAWN: {
        gRect((int)(SX(o.x) - 14 * zoom), (int)SY(o.y) - 1, (int)(28 * zoom), 3, rgb(255, 255, 255));
        for (int i = 0; i < 3; i++) gRect((int)(SX(o.x) - 12 * zoom + i * 9 * zoom), (int)(SY(o.y) - 4 * zoom), (int)(5 * zoom), (int)(4 * zoom), rgb(60, 200, 80));
        break; }
    case O_FINISH: {
        float px = SX(o.x), py = SY(o.y);
        gRect((int)(px - 1.5f * zoom), (int)(py - 90 * zoom), (int)(3 * zoom) + 1, (int)(90 * zoom), rgb(230, 230, 230));
        float fw = 34 * zoom, fh = 24 * zoom;
        for (int i = 0; i < 4; i++) for (int j = 0; j < 3; j++) {
            float wv = sinf(t * 5 + i * 0.9f) * 2.0f * zoom;
            gRect((int)(px + 2 * zoom + i * fw / 4), (int)(py - 90 * zoom + j * fh / 3 + wv), (int)(fw / 4) + 1, (int)(fh / 3) + 1, ((i + j) & 1) ? rgb(20, 20, 20) : rgb(250, 250, 250));
        }
        gCircle(px, py - 91 * zoom, 3 * zoom, rgb(255, 210, 40));
        for (int i = 0; i < 3; i++) gRect((int)(px - 30 * zoom + i * 24 * zoom), (int)py - 1, (int)(12 * zoom), 3, (i & 1) ? rgb(20, 20, 20) : rgb(255, 255, 255));
        break; }
    case O_SPIKE: {
        float W = 60 * s, H = 14;
        int n = (int)(W / 10);
        V2 base[2] = { rot(V2(-W / 2, 0), o.a) + P, rot(V2(W / 2, 0), o.a) + P };
        dline(base[0], base[1], rgb(90, 90, 100), 4);
        for (int i = 0; i < n; i++) {
            float lx = -W / 2 + (i + 0.5f) * (W / n);
            V2 a = rot(V2(lx - 5.0f * (W / n) / 10.0f, 0), o.a) + P, b = rot(V2(lx + 5.0f * (W / n) / 10.0f, 0), o.a) + P, c = rot(V2(lx, -H), o.a) + P;
            V2 q[3] = { V2(SX(a.x), SY(a.y)), V2(SX(b.x), SY(b.y)), V2(SX(c.x), SY(c.y)) };
            gPoly(q, 3, rgb(210, 214, 224));
            gLine(q[0].x, q[0].y, q[2].x, q[2].y, rgb(70, 70, 82), 1);
            gLine(q[1].x, q[1].y, q[2].x, q[2].y, rgb(70, 70, 82), 1);
        }
        break; }
    case O_SAW: {
        float r = 20 * s; float px = SX(o.x), py = SY(o.y);
        int teeth = 12;
        float a0 = t * 9.0f;
        V2 q[24];
        for (int i = 0; i < teeth; i++) {
            float a = a0 + i * 6.2831853f / teeth;
            q[i * 2] = V2(px + cosf(a) * r * zoom, py + sinf(a) * r * zoom);
            float a2 = a + 3.1415926f / teeth;
            q[i * 2 + 1] = V2(px + cosf(a2) * r * 0.72f * zoom, py + sinf(a2) * r * 0.72f * zoom);
        }
        gPoly(q, 24, rgb(190, 196, 206));
        gCircle(px, py, r * 0.55f * zoom, rgb(150, 155, 168));
        gCircle(px, py, r * 0.2f * zoom, rgb(70, 70, 80));
        gRing(px, py, r * 0.6f * zoom, rgb(110, 40, 40), 1.5f);
        break; }
    case O_MINE: {
        float px = SX(o.x), py = SY(o.y); float r = 11 * zoom;
        for (int i = 0; i < 8; i++) { float a = i * 0.7854f; gLine(px + cosf(a) * r * 0.8f, py + sinf(a) * r * 0.8f, px + cosf(a) * r * 1.35f, py + sinf(a) * r * 1.35f, rgb(60, 60, 66), 2.5f * zoom); }
        gCircle(px, py, r, rgb(70, 74, 80));
        gCircle(px - r * 0.25f, py - r * 0.25f, r * 0.45f, rgb(110, 114, 122));
        bool blink = fmodf(t, 0.6f) < 0.3f;
        gCircle(px, py, r * 0.3f, blink ? rgb(255, 40, 30) : rgb(110, 20, 20));
        break; }
    case O_BOOST: {
        float L = 48 * s;
        V2 a = rot(V2(-L / 2, 0), o.a) + P, b = rot(V2(L / 2, 0), o.a) + P;
        dline(a, b, rgb(255, 200, 30), 7);
        dline(a, b, rgb(40, 40, 40), 1.5f);
        int n = (int)(L / 12);
        for (int i = 0; i < n; i++) {
            float ph = fmodf(t * 2.0f + i / (float)n, 1.0f);
            float lx = -L / 2 + (i + 0.5f) * 12;
            V2 c0 = rot(V2(lx - 3, -6), o.a) + P, c1 = rot(V2(lx + 3, -3), o.a) + P, c2 = rot(V2(lx - 3, 0), o.a) + P;
            u32 cc = mixc(rgb(255, 230, 80), rgb(255, 120, 20), ph);
            V2 q[3] = { V2(SX(c0.x), SY(c0.y)), V2(SX(c1.x), SY(c1.y)), V2(SX(c2.x), SY(c2.y)) };
            gPoly(q, 3, cc);
        }
        break; }
    case O_SPRING: {
        float px = SX(o.x), py = SY(o.y);
        gRect((int)(px - 16 * zoom), (int)(py - 3 * zoom), (int)(32 * zoom), (int)(3 * zoom) + 1, rgb(80, 80, 90));
        float top = py - 18 * zoom;
        for (int i = 0; i < 4; i++) { float y0 = py - 3 * zoom - i * 3.6f * zoom; gLine(px - 9 * zoom, y0, px + 9 * zoom, y0 - 3.6f * zoom, rgb(220, 50, 50), 2 * zoom); }
        gRect((int)(px - 16 * zoom), (int)(top - 3 * zoom), (int)(32 * zoom), (int)(4 * zoom), rgb(240, 200, 40));
        break; }
    case O_CHECK: {
        float px = SX(o.x), py = SY(o.y);
        gRect((int)(px - zoom), (int)(py - 56 * zoom), (int)(2 * zoom) + 1, (int)(56 * zoom), rgb(200, 200, 205));
        V2 q[3] = { V2(px + zoom, py - 56 * zoom), V2(px + 24 * zoom, py - 48 * zoom + sinf(t * 4) * 2 * zoom), V2(px + zoom, py - 38 * zoom) };
        gPoly(q, 3, rgb(60, 200, 255));
        break; }
    case O_TOKEN: {
        float px = SX(o.x), py = SY(o.y + sinf(t * 3 + o.x * 0.1f) * 2);
        float w = fabsf(cosf(t * 2.5f + o.x * 0.05f));
        gCircle(px, py, 8 * zoom, rgb(150, 100, 10));
        V2 p[10];
        float r = 7 * zoom;
        for (int i = 0; i < 10; i++) { float a = -1.5708f + i * 0.62832f; float rr = (i & 1) ? r * 0.45f : r; p[i] = V2(px + cosf(a) * rr * (0.35f + 0.65f * w), py + sinf(a) * rr); }
        gPoly(p, 10, rgb(255, 214, 40));
        break; }
    case O_CRATE: if (dyn) {
        float sz = 28 * s; V2 q[4] = { V2(-sz / 2, -sz / 2), V2(sz / 2, -sz / 2), V2(sz / 2, sz / 2), V2(-sz / 2, sz / 2) };
        V2 sq[4]; for (int i = 0; i < 4; i++) { V2 w = rot(q[i], o.a) + P; sq[i] = V2(SX(w.x), SY(w.y)); }
        gPoly(sq, 4, rgb(205, 150, 76));
        for (int i = 0; i < 4; i++) gLine(sq[i].x, sq[i].y, sq[(i + 1) % 4].x, sq[(i + 1) % 4].y, rgb(100, 60, 24), 2 * zoom);
        gLine(sq[0].x, sq[0].y, sq[2].x, sq[2].y, rgb(120, 76, 30), 1.5f * zoom); gLine(sq[1].x, sq[1].y, sq[3].x, sq[3].y, rgb(120, 76, 30), 1.5f * zoom);
        } break;
    case O_BOULDER: if (dyn) {
        float r = 26 * s * zoom; float px = SX(o.x), py = SY(o.y);
        gCircle(px, py, r, rgb(110, 108, 112)); gCircle(px - r * 0.12f, py - r * 0.12f, r * 0.82f, rgb(142, 140, 146));
        for (int i = 0; i < 5; i++) { float a = o.a + i * 1.2566f; gCircle(px + cosf(a) * r * 0.5f, py + sinf(a) * r * 0.5f, r * 0.14f, rgb(95, 93, 98)); }
        gRing(px, py, r, rgb(40, 38, 42), 2);
        } break;
    }
}
