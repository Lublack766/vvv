#include "editor.h"
#include "game.h"
#include "gfx.h"
#include "audio.h"

static Level ed;
static V2 cur, cam;
static float zoom = 1.0f;
static bool grid = true;
static int tool = 0;          /* 0 terreno, 1 objeto, */
static int objType = O_SPIKE;
static float objA = 0, objS = 1;
static std::vector<V2> pend;
static bool menuOpen = false;
static int menuSel = 0, slot = 0;
static char msg[64]; static float msgT = 0;
static int status = 0;

const char* mapPath(int s, char* buf, int n) { snprintf(buf, n, "%smaps/map%d.hwm", plat_dir(), s + 1); return buf; }
int editorSlot() { return slot; }
static void say(const char* m) { snprintf(msg, sizeof(msg), "%s", m); msgT = 2.5f; }

void editorOpen(const Level* L, int s) {
    if (L) ed = *L; else ed = makeTemplate();
    slot = s < 0 ? 0 : s; cur = V2(0, -20); cam = cur; zoom = 1.0f; pend.clear(); menuOpen = false; status = 0; tool = 0; objType = O_SPIKE; msgT = 0;
    ed.finalize();
}
static Level pendingTest;
int editorStatus(Level& out) { if (status == 2) out = pendingTest; return status; }
void editorReturnFromTest() { status = 0; menuOpen = false; }

static inline float EX(float v) { return (v - cam.x) * zoom + SW * 0.5f; }
static inline float EY(float v) { return (v - cam.y) * zoom + SH * 0.5f; }
static V2 snap(V2 p) { if (!grid) return p; return V2(floorf(p.x / 10 + 0.5f) * 10, floorf(p.y / 10 + 0.5f) * 10); }

static void placeObj() {
    if (objType == O_SPAWN || objType == O_FINISH) { for (size_t i = 0; i < ed.objs.size(); i++) if (ed.objs[i].t == objType) { ed.objs.erase(ed.objs.begin() + i); break; } }
    Obj o; o.t = objType; o.x = cur.x; o.y = cur.y; o.a = (objType == O_SPAWN || objType == O_FINISH || objType == O_CRATE || objType == O_BOULDER || objType == O_TOKEN || objType == O_SAW || objType == O_MINE || objType == O_CHECK) ? 0 : objA;
    o.s = objS;
    if (objType == O_SPAWN || objType == O_FINISH) o.s = 1;
    ed.objs.push_back(o); sfx(S_PLACE);
}
static void erase() {
    int best = -1; float bd = 22.0f / zoom;
    for (size_t i = 0; i < ed.objs.size(); i++) { float d = (V2(ed.objs[i].x, ed.objs[i].y) - cur).len(); if (d < bd) { bd = d; best = (int)i; } }
    if (best >= 0) { ed.objs.erase(ed.objs.begin() + best); sfx(S_BACK); return; }
    for (size_t i = 0; i < ed.polys.size(); i++) if (pointInPoly(ed.polys[i], cur)) { ed.polys.erase(ed.polys.begin() + i); ed.finalize(); sfx(S_BACK); return; }
}
static bool validate() {
    bool sp = false, fi = false;
    for (size_t i = 0; i < ed.objs.size(); i++) { if (ed.objs[i].t == O_SPAWN) sp = true; if (ed.objs[i].t == O_FINISH) fi = true; }
    if (!sp) { say("FALTA EL INICIO"); return false; }
    if (!fi) { say("FALTA LA META"); return false; }
    if (ed.polys.empty()) { say("FALTA EL SUELO"); return false; }
    return true;
}
static const char* menuItems[] = { "PROBAR MAPA", "GUARDAR", "CARGAR", "NUEVO (PLANTILLA)", "CAMBIAR TEMA", "VOLVER AL EDITOR", "SALIR AL MENU" };
#define NMENU 7

void editorUpdate(float dt) {
    if (msgT > 0) msgT -= dt;
    const Pad& p = padCur[0];
    if (menuOpen) {
        if (pHit(0, B_UP)) { menuSel = (menuSel + NMENU - 1) % NMENU; sfx(S_CLICK); }
        if (pHit(0, B_DOWN)) { menuSel = (menuSel + 1) % NMENU; sfx(S_CLICK); }
        if (pHit(0, B_LEFT)) { slot = (slot + 7) % 8; sfx(S_CLICK); }
        if (pHit(0, B_RIGHT)) { slot = (slot + 1) % 8; sfx(S_CLICK); }
        if (pHit(0, B_O) || pHit(0, B_START)) { menuOpen = false; sfx(S_BACK); }
        if (pHit(0, B_X)) {
            sfx(S_SELECT);
            char path[256];
            switch (menuSel) {
            case 0: if (validate()) { ed.finalize(); pendingTest = ed; status = 2; menuOpen = false; } break;
            case 1: { char nm[32]; snprintf(nm, sizeof(nm), "MAPA %d", slot + 1); ed.name = nm; ed.finalize(); char dir[256]; snprintf(dir, sizeof(dir), "%smaps", plat_dir()); plat_mkdir(dir); say(saveLevel(ed, mapPath(slot, path, sizeof(path))) ? "GUARDADO" : "ERROR AL GUARDAR"); break; }
            case 2: { Level t; if (loadLevel(t, mapPath(slot, path, sizeof(path)))) { ed = t; pend.clear(); say("CARGADO"); menuOpen = false; } else say("RANURA VACIA"); break; }
            case 3: ed = makeTemplate(); pend.clear(); say("PLANTILLA LISTA"); menuOpen = false; break;
            case 4: ed.theme = (ed.theme + 1) % 6; break;
            case 5: menuOpen = false; break;
            case 6: status = 1; break;
            }
        }
        return;
    }
    float sp = 260.0f * (p.b[B_O] ? 3.0f : 1.0f) / zoom;
    cur.x += p.lx * fabsf(p.lx) * sp * dt; cur.y += p.ly * fabsf(p.ly) * sp * dt;
    if (pHit(0, B_LEFT)) cur.x -= 10; if (pHit(0, B_RIGHT)) cur.x += 10;
    if (pHit(0, B_UP)) cur.y -= 10; if (pHit(0, B_DOWN)) cur.y += 10;
    if (p.b[B_L2]) zoom = maxf(0.35f, zoom - dt * 0.8f);
    if (p.b[B_R2]) zoom = minf(2.5f, zoom + dt * 0.8f);
    objA += p.rx * dt * 2.5f; objS = clampf(objS - p.ry * dt * 1.2f, 0.4f, 3.0f);
    if (fabsf(p.rx) < 0.25f) { /* ajuste de angulo en pasos con R1/L1 si se mantiene R3 */ }
    if (pHit(0, B_L3)) { grid = !grid; say(grid ? "REJILLA SI" : "REJILLA NO"); }
    if (pHit(0, B_SELECT)) { tool = 1 - tool; sfx(S_CLICK); }
    if (tool == 1) {
        if (pHit(0, B_R1)) { objType = (objType + 1) % O_COUNT; sfx(S_CLICK); }
        if (pHit(0, B_L1)) { objType = (objType + O_COUNT - 1) % O_COUNT; sfx(S_CLICK); }
    }
    V2 c = snap(cur);
    if (pHit(0, B_X)) {
        cur = c;
        if (tool == 0) { pend.push_back(cur); sfx(S_PLACE); }
        else placeObj();
    }
    if (pHit(0, B_TR) && tool == 0) {
        if (pend.size() >= 3) { Poly P; P.p = pend; P.calc(); ed.polys.push_back(P); ed.finalize(); pend.clear(); sfx(S_SELECT); }
        else say("MINIMO 3 PUNTOS");
    }
    if (pHit(0, B_SQ)) { if (tool == 0 && !pend.empty()) { pend.pop_back(); sfx(S_BACK); } else erase(); }
    if (pHit(0, B_START)) { menuOpen = true; menuSel = 0; sfx(S_CLICK); }
    cam.x += (cur.x - cam.x) * clampf(dt * 6, 0, 1); cam.y += (cur.y - cam.y) * clampf(dt * 6, 0, 1);
}

void editorDraw() {
    drawBackground(ed.theme, cam, zoom, 0);
    drawTerrain(ed, cam, zoom);
    for (size_t i = 0; i < ed.objs.size(); i++) drawObjStatic(ed.objs[i], cam, zoom, 1.0f, true);
    if (grid) { for (int gx = -4000; gx < 8000; gx += 100) { float sx = EX(gx); if (sx > 0 && sx < SW) gRectA((int)sx, 0, 1, SH, rgb(255, 255, 255), 28); } for (int gy = -2000; gy < 3000; gy += 100) { float sy = EY(gy); if (sy > 0 && sy < SH) gRectA(0, (int)sy, SW, 1, rgb(255, 255, 255), 28); } }
    for (size_t i = 0; i < pend.size(); i++) {
        gCircle(EX(pend[i].x), EY(pend[i].y), 3, rgb(255, 230, 40));
        if (i > 0) gLine(EX(pend[i - 1].x), EY(pend[i - 1].y), EX(pend[i].x), EY(pend[i].y), rgb(255, 230, 40), 1);
    }
    V2 c = snap(cur);
    if (!pend.empty()) gLine(EX(pend.back().x), EY(pend.back().y), EX(c.x), EY(c.y), rgb(255, 255, 255), 1);
    if (tool == 1) { Obj o; o.t = objType; o.x = c.x; o.y = c.y; o.a = objA; o.s = objS; drawObjStatic(o, cam, zoom, 1.0f, true); }
    float cx = EX(c.x), cy = EY(c.y);
    gLine(cx - 8, cy, cx + 8, cy, rgb(255, 60, 60), 1); gLine(cx, cy - 8, cx, cy + 8, rgb(255, 60, 60), 1);
    gRectA(0, 0, SW, 16, rgb(0, 0, 0), 150);
    char b[128];
    snprintf(b, sizeof(b), "EDITOR  %s  TEMA %d  RANURA %d", tool == 0 ? "TERRENO" : objName[objType], ed.theme + 1, slot + 1);
    gTextS(6, 4, b, rgb(255, 255, 255), 1);
    gRectA(0, SH - 24, SW, 24, rgb(0, 0, 0), 150);
    if (tool == 0) gTextS(6, SH - 20, "X PUNTO  TRIANGULO CERRAR FORMA  CUADRADO BORRAR  SELECT OBJETOS", rgb(220, 220, 220), 1);
    else gTextS(6, SH - 20, "X COLOCAR  L1/R1 TIPO  STICK DER GIRAR/TAMANO  CUADRADO BORRAR  SELECT TERRENO", rgb(220, 220, 220), 1);
    gTextS(6, SH - 10, "STICK MOVER  CIRCULO RAPIDO  L2/R2 ZOOM  L3 REJILLA  START MENU", rgb(180, 180, 180), 1);
    if (msgT > 0) gTextCS(SW / 2, 40, msg, rgb(255, 230, 80), 2);
    if (menuOpen) {
        gRectA(180, 60, 280, 240, rgb(10, 10, 30), 220); gFrame(180, 60, 280, 240, rgb(255, 255, 255));
        gTextCS(SW / 2, 70, "MENU DEL EDITOR", rgb(255, 230, 80), 2);
        for (int i = 0; i < NMENU; i++) {
            char t[64]; snprintf(t, sizeof(t), "%s", menuItems[i]);
            if (i == 1 || i == 2) snprintf(t, sizeof(t), "%s  < %d >", menuItems[i], slot + 1);
            gTextCS(SW / 2, 105 + i * 26, t, i == menuSel ? rgb(255, 255, 255) : rgb(150, 150, 170), 2);
            if (i == menuSel) { gText(200, 105 + i * 26, ">", rgb(255, 230, 80), 2); }
        }
    }
}
