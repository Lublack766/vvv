#include "common.h"
#include "gfx.h"
#include "audio.h"
#include "level.h"
#include "game.h"
#include "editor.h"

Pad padCur[4], padPrev[4];
bool anyHit(int b) { for (int i = 0; i < 4; i++) if (padCur[i].on && pHit(i, b)) return true; return false; }

enum { ST_TITLE, ST_MAIN, ST_CHAR, ST_PLAYERS, ST_CHARM, ST_LEVELS, ST_MYMAPS, ST_GAME, ST_PAUSE, ST_RESULT, ST_EDIT, ST_OPTIONS, ST_MEANING, ST_CONTROLS };
static int st = ST_TITLE, sel = 0;
static float tAnim = 0;

/* --- progreso y opciones --- */
static float bestT[64]; static int bestTok[64];
static int optMusic = 6, optSfx = 8;
static void applyVol() { audioSetVolumes(optMusic / 10.0f, optSfx / 10.0f); }
static void savePrefs() {
    char p[256]; snprintf(p, sizeof(p), "%ssave.txt", plat_dir());
    FILE* f = fopen(p, "w"); if (!f) return;
    fprintf(f, "V %d %d %d\n", optMusic, optSfx, gBlood ? 1 : 0);
    for (size_t i = 0; i < builtin.size(); i++) fprintf(f, "L %d %.2f %d\n", (int)i, bestT[i], bestTok[i]);
    fclose(f);
}
static void loadPrefs() {
    for (int i = 0; i < 64; i++) { bestT[i] = 0; bestTok[i] = 0; }
    char p[256]; snprintf(p, sizeof(p), "%ssave.txt", plat_dir());
    FILE* f = fopen(p, "r"); if (!f) return;
    char line[128];
    while (fgets(line, sizeof(line), f)) {
        int a, b, c; float t;
        if (line[0] == 'V' && sscanf(line + 2, "%d %d %d", &a, &b, &c) == 3) { optMusic = clampf((float)a, 0, 10); optSfx = clampf((float)b, 0, 10); gBlood = c != 0; }
        if (line[0] == 'L' && sscanf(line + 2, "%d %f %d", &a, &t, &b) == 3 && a >= 0 && a < 64) { bestT[a] = t; bestTok[a] = b; }
    }
    fclose(f);
}

/* --- navegacion --- */
static int navV() {
    int d = 0;
    for (int p = 0; p < 4; p++) if (padCur[p].on) {
        if (pHit(p, B_UP) || (padCur[p].ly < -0.6f && padPrev[p].ly >= -0.6f)) d = -1;
        if (pHit(p, B_DOWN) || (padCur[p].ly > 0.6f && padPrev[p].ly <= 0.6f)) d = 1;
    }
    return d;
}
static int navH() {
    int d = 0;
    for (int p = 0; p < 4; p++) if (padCur[p].on) {
        if (pHit(p, B_LEFT) || (padCur[p].lx < -0.6f && padPrev[p].lx >= -0.6f)) d = -1;
        if (pHit(p, B_RIGHT) || (padCur[p].lx > 0.6f && padPrev[p].lx <= 0.6f)) d = 1;
    }
    return d;
}
static bool okHit() { return anyHit(B_X) || anyHit(B_START); }
static bool backHit() { return anyHit(B_O); }

/* --- partidas --- */
static Game G, ATT, PREV;
static int curLevel = 0;
static Level customLevel;
static bool isCustom = false, isTest = false;
static int nPlayers = 1, vehSel[4] = { 0, 1, 2, 3 }, padSel[4] = { 0, 1, 2, 3 };
static bool joined[4], confirmed[4];
static int prevVeh = -1;
static float resultT = 0;
static int mapSlot = 0;

static void attractReset() {
    int v[4] = { rand() % NVEH, 1, 2, 3 }, p[4] = { 0, 1, 2, 3 };
    ATT.init(builtin[rand() % 8], 1, v, p, true);
}
static void startGame(const Level& L, bool custom, bool test) {
    isCustom = custom; isTest = test;
    int v[4], p[4];
    for (int i = 0; i < 4; i++) { v[i] = vehSel[i]; p[i] = padSel[i]; }
    G.init(L, nPlayers, v, p, false);
    G.test = test;
    audioPlayMusic(themeMusic(L.theme));
    st = ST_GAME; sel = 0;
}
static void startCampaign(int idx) { curLevel = idx; startGame(builtin[idx], false, false); }
static void goMain() { st = ST_MAIN; sel = 0; audioPlayMusic(0); }

/* --- dibujo comun --- */
static void drawLogo(int y, int sc) {
    const char* t = GAME_TITLE;
    int n = (int)strlen(t), w = n * 6 * sc, x = SW / 2 - w / 2;
    for (int i = 0; i < n; i++) {
        char s[2] = { t[i], 0 };
        float h = tAnim * 1.5f + i * 0.35f;
        u32 c = rgb((int)(200 + 55 * sinf(h)), (int)(180 + 70 * sinf(h + 2.1f)), (int)(90 + 90 * sinf(h + 4.2f)));
        int dy = (int)(sinf(tAnim * 3 + i * 0.5f) * 2);
        gTextS(x + i * 6 * sc, y + dy, s, c, sc);
    }
}
static void drawAttract(float dt, int dim) {
    ATT.update(dt);
    if (ATT.state == 3 || ATT.attractT > 40 || (!ATT.pl[0].alive && ATT.pl[0].deadT > 2.4f)) attractReset();
    ATT.draw();
    gRectA(0, 0, SW, SH, rgb(0, 0, 20), dim);
}
static void drawList(const char** items, int n, int y0, int step, int sc) {
    for (int i = 0; i < n; i++) {
        bool s = i == sel;
        int y = y0 + i * step;
        if (s) { gRectA(SW / 2 - 150, y - 4, 300, 8 * sc + 8, rgb(255, 255, 255), 50); gText(SW / 2 - 150 + 8, y, ">", rgb(255, 230, 60), sc); }
        gTextCS(SW / 2, y, items[i], s ? rgb(255, 255, 255) : rgb(170, 175, 200), sc);
    }
}
static void panelBG(float dt) { drawAttract(dt, 140); }

/* --- pantallas --- */
static const char* mainItems[] = { "JUGAR", "MULTIJUGADOR LOCAL", "CREADOR DE MAPAS", "MIS MAPAS", "CONTROLES", "OPCIONES", "SIGNIFICADO DEL NOMBRE", "SALIR" };
#define NMAIN 8
static const char* pauseItems[] = { "CONTINUAR", "REINTENTAR", "SALIR" };

static void drawVehPreview(int veh, int px) {
    (void)px;
    if (prevVeh != veh) {
        prevVeh = veh;
        int v[4] = { veh, 0, 0, 0 }, p[4] = { 0, 1, 2, 3 };
        PREV.init(makeTemplate(), 1, v, p, false);
        PREV.hideHud = true;
        for (int i = 0; i < 90; i++) PREV.update(1.0f / 60);
        PREV.cam = PREV.w.n[PREV.pl[0].seat].p + V2(0, -6); PREV.zoom = 3.0f;
    }
}

static void stepLogic(float dt) {
    tAnim += dt;
    switch (st) {
    case ST_TITLE:
        if (okHit() || anyHit(B_X)) { sfx(S_SELECT); goMain(); }
        break;
    case ST_MAIN: {
        int d = navV(); if (d) { sel = (sel + NMAIN + d) % NMAIN; sfx(S_CLICK); }
        if (okHit()) {
            sfx(S_SELECT);
            switch (sel) {
            case 0: nPlayers = 1; padSel[0] = 0; for (int i = 0; i < 4; i++) if (padCur[i].on && pDown(i, B_X)) { padSel[0] = i; } st = ST_CHAR; sel = vehSel[0]; prevVeh = -1; break;
            case 1: st = ST_PLAYERS; for (int i = 0; i < 4; i++) joined[i] = false; break;
            case 2: editorOpen(0, 0); audioPlayMusic(0); st = ST_EDIT; break;
            case 3: st = ST_MYMAPS; sel = 0; break;
            case 4: st = ST_CONTROLS; break;
            case 5: st = ST_OPTIONS; sel = 0; break;
            case 6: st = ST_MEANING; break;
            case 7: savePrefs(); extern bool g_quit; g_quit = true; break;
            }
        }
        break; }
    case ST_CHAR: {
        int d = navH(); if (d) { vehSel[0] = (vehSel[0] + NVEH + d) % NVEH; sfx(S_CLICK); }
        if (okHit()) { sfx(S_SELECT); st = ST_LEVELS; sel = curLevel; }
        if (backHit()) { sfx(S_BACK); goMain(); }
        break; }
    case ST_PLAYERS: {
        for (int i = 0; i < 4; i++) if (padCur[i].on) {
            if (pHit(i, B_X)) { joined[i] = true; sfx(S_SELECT); }
            if (pHit(i, B_O)) { if (joined[i]) { joined[i] = false; sfx(S_BACK); } else { goMain(); } }
        }
        int cnt = 0; for (int i = 0; i < 4; i++) if (joined[i]) cnt++;
        for (int i = 0; i < 4; i++) if (padCur[i].on && joined[i] && pHit(i, B_START) && cnt >= 2) {
            nPlayers = 0; for (int k = 0; k < 4; k++) if (joined[k]) { padSel[nPlayers] = k; vehSel[nPlayers] = nPlayers % NVEH; confirmed[nPlayers] = false; nPlayers++; }
            st = ST_CHARM; sfx(S_SELECT); break;
        }
        break; }
    case ST_CHARM: {
        bool all = true;
        for (int i = 0; i < nPlayers; i++) {
            int p = padSel[i];
            if (!confirmed[i]) {
                if (pHit(p, B_LEFT)) { vehSel[i] = (vehSel[i] + NVEH - 1) % NVEH; sfx(S_CLICK); }
                if (pHit(p, B_RIGHT)) { vehSel[i] = (vehSel[i] + 1) % NVEH; sfx(S_CLICK); }
                if (pHit(p, B_X)) { confirmed[i] = true; sfx(S_SELECT); }
            } else if (pHit(p, B_O)) { confirmed[i] = false; sfx(S_BACK); }
            if (!confirmed[i]) all = false;
        }
        if (all) { st = ST_LEVELS; sel = curLevel; }
        if (padCur[padSel[0]].on && pHit(padSel[0], B_START) && !all) { st = ST_PLAYERS; }
        break; }
    case ST_LEVELS: {
        int n = (int)builtin.size();
        int dh = navH(), dv = navV();
        if (dh) { sel = (sel + n + dh) % n; sfx(S_CLICK); }
        if (dv) { sel = sel + dv * 6; if (sel < 0) sel += n; if (sel >= n) sel -= n; sfx(S_CLICK); }
        if (anyHit(B_R1)) { sel = (sel + 24) % n; sfx(S_CLICK); }
        if (anyHit(B_L1)) { sel = (sel + n - 24) % n; sfx(S_CLICK); }
        if (okHit()) { sfx(S_SELECT); startCampaign(sel); }
        if (backHit()) { sfx(S_BACK); if (nPlayers > 1) st = ST_CHARM; else st = ST_CHAR; }
        break; }
    case ST_MYMAPS: {
        int d = navV(); if (d) { sel = (sel + 8 + d) % 8; sfx(S_CLICK); }
        char path[256];
        if (okHit()) {
            Level L;
            if (loadLevel(L, mapPath(sel, path, sizeof(path)))) { sfx(S_SELECT); nPlayers = 1; padSel[0] = 0; customLevel = L; mapSlot = sel; startGame(L, true, false); }
            else sfx(S_BACK);
        }
        if (anyHit(B_TR) || anyHit(B_SQ)) {
            Level L; bool ok = loadLevel(L, mapPath(sel, path, sizeof(path)));
            editorOpen(ok ? &L : 0, sel); st = ST_EDIT; sfx(S_SELECT);
        }
        if (backHit()) { sfx(S_BACK); goMain(); }
        break; }
    case ST_GAME: {
        G.update(dt);
        if (anyHit(B_START) && G.state != 3) { st = ST_PAUSE; sel = 0; sfx(S_CLICK); }
        if (G.state == 3) {
            if (nPlayers == 1 && !isCustom && !isTest && G.pl[0].finished) {
                float t = G.pl[0].finishT;
                if (bestT[curLevel] <= 0 || t < bestT[curLevel]) bestT[curLevel] = t;
                if (G.pl[0].tokens > bestTok[curLevel]) bestTok[curLevel] = G.pl[0].tokens;
                savePrefs();
            }
            if (isTest) { editorReturnFromTest(); st = ST_EDIT; audioPlayMusic(0); }
            else { st = ST_RESULT; sel = 0; resultT = 0; }
        }
        break; }
    case ST_PAUSE: {
        int d = navV(); if (d) { sel = (sel + 3 + d) % 3; sfx(S_CLICK); }
        if (anyHit(B_START) && false) {}
        if (okHit() || backHit()) {
            sfx(S_SELECT);
            if (backHit() || sel == 0) st = ST_GAME;
            else if (sel == 1) { G.restartLevel(); st = ST_GAME; }
            else { if (isTest) { editorReturnFromTest(); st = ST_EDIT; } else goMain(); }
        }
        break; }
    case ST_RESULT: {
        resultT += dt;
        int items = (nPlayers == 1 && !isCustom && curLevel + 1 < (int)builtin.size() && G.pl[0].finished) ? 3 : 2;
        int d = navV(); if (d) { sel = (sel + items + d) % items; sfx(S_CLICK); }
        if (okHit() && resultT > 0.4f) {
            sfx(S_SELECT);
            if (items == 3) { if (sel == 0) startCampaign(curLevel + 1); else if (sel == 1) startCampaign(curLevel); else { goMain(); } }
            else { if (sel == 0) { if (isCustom) startGame(customLevel, true, false); else startCampaign(curLevel); } else goMain(); }
        }
        break; }
    case ST_EDIT: {
        editorUpdate(dt);
        Level out; int s = editorStatus(out);
        if (s == 1) { goMain(); }
        if (s == 2) { nPlayers = 1; padSel[0] = 0; customLevel = out; startGame(out, true, true); }
        break; }
    case ST_OPTIONS: {
        int d = navV(); if (d) { sel = (sel + 4 + d) % 4; sfx(S_CLICK); }
        int h = navH();
        if (h) {
            if (sel == 0) optMusic = (int)clampf((float)(optMusic + h), 0, 10);
            if (sel == 1) optSfx = (int)clampf((float)(optSfx + h), 0, 10);
            if (sel == 2) gBlood = !gBlood;
            applyVol(); sfx(S_CLICK);
        }
        if (okHit() && sel == 3) { savePrefs(); sfx(S_BACK); goMain(); }
        if (okHit() && sel == 2) { gBlood = !gBlood; sfx(S_CLICK); }
        if (backHit()) { savePrefs(); sfx(S_BACK); goMain(); }
        break; }
    case ST_MEANING: case ST_CONTROLS:
        if (okHit() || backHit()) { sfx(S_BACK); goMain(); }
        break;
    }
}

static void drawPlayerTag(int i, int x, int y, const char* extra) {
    static const u32 C[4] = { 0xE03030, 0x3070E0, 0x30B050, 0xE0C020 };
    char b[48]; snprintf(b, sizeof(b), "JUGADOR %d %s", i + 1, extra);
    gRect(x, y, 140, 16, C[i]); gTextS(x + 6, y + 4, b, rgb(255, 255, 255), 1);
}

static void drawScreen(float dt) {
    switch (st) {
    case ST_TITLE:
        drawAttract(dt, 60);
        drawLogo(70, 3);
        gTextCS(SW / 2, 120, "EDICION PS3 HEN", rgb(255, 255, 255), 2);
        if (fmodf(tAnim, 1.0f) < 0.6f) gTextCS(SW / 2, 250, "PULSA X PARA EMPEZAR", rgb(255, 255, 255), 2);
        gTextCS(SW / 2, 330, "Desarrollado por " GAME_AUTHOR, rgb(255, 220, 120), 2);
        break;
    case ST_MAIN:
        panelBG(dt);
        drawLogo(26, 3);
        drawList(mainItems, NMAIN, 96, 26, 2);
        gRectA(0, SH - 26, SW, 26, rgb(0, 0, 0), 150);
        gTextCS(SW / 2, SH - 19, "Desarrollado por " GAME_AUTHOR, rgb(255, 220, 120), 2);
        break;
    case ST_CHAR: {
        panelBG(dt);
        gTextCS(SW / 2, 20, "ELIGE TU VEHICULO", rgb(255, 230, 60), 3);
        drawVehPreview(vehSel[0], 0);
        { int cx = SW / 2, cy = 190; gRectA(cx - 120, cy - 90, 240, 160, rgb(120, 190, 240), 200); 
          PREV.cam = PREV.w.n[PREV.pl[0].seat].p + V2(0, -4);
          /* dibujamos el vehiculo en una ventana: renderizamos a pantalla completa y recortamos mezclando */
          static u32 save[SW * SH];
          memcpy(save, fb, sizeof(fb));
          PREV.zoom = 3.0f; PREV.draw();
          for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) { bool in = x >= cx - 120 && x < cx + 120 && y >= cy - 90 && y < cy + 70; if (!in) fb[y * SW + x] = save[y * SW + x]; }
          gFrame(cx - 120, cy - 90, 240, 160, rgb(255, 255, 255)); }
        gTextCS(SW / 2, 270, vehName[vehSel[0]], rgb(255, 255, 255), 3);
        gTextCS(SW / 2, 300, vehDesc[vehSel[0]], rgb(200, 210, 230), 2);
        gTextCS(SW / 2, 335, "< IZQ / DER >   X ACEPTAR   O VOLVER", rgb(170, 180, 200), 1);
        break; }
    case ST_PLAYERS: {
        panelBG(dt);
        gTextCS(SW / 2, 24, "MULTIJUGADOR LOCAL", rgb(255, 230, 60), 3);
        gTextCS(SW / 2, 64, "CADA JUGADOR PULSA X EN SU MANDO PARA UNIRSE", rgb(255, 255, 255), 1);
        for (int i = 0; i < 4; i++) {
            int x = 60 + (i % 2) * 280, y = 110 + (i / 2) * 90;
            gRectA(x, y, 240, 70, rgb(0, 0, 0), 150);
            if (padCur[i].on) { if (joined[i]) drawPlayerTag(i, x + 8, y + 8, "LISTO"); else gTextS(x + 10, y + 12, "MANDO CONECTADO - PULSA X", rgb(220, 220, 220), 1); }
            else gTextS(x + 10, y + 12, "SIN MANDO", rgb(120, 120, 130), 1);
        }
        gTextCS(SW / 2, 300, "START: CONTINUAR (MINIMO 2)   O: SALIR", rgb(200, 210, 230), 1);
        break; }
    case ST_CHARM: {
        panelBG(dt);
        gTextCS(SW / 2, 14, "ELIGE VEHICULO", rgb(255, 230, 60), 3);
        for (int i = 0; i < nPlayers; i++) {
            int x = 20 + i * 155;
            gRectA(x, 60, 145, 220, rgb(0, 0, 0), 160);
            drawPlayerTag(i, x + 2, 64, confirmed[i] ? "OK" : "");
            gTextCS(x + 72, 100, vehName[vehSel[i]], rgb(255, 255, 255), 1);
            gTextCS(x + 72, 116, vehDesc[vehSel[i]], rgb(190, 200, 220), 1);
            gTextCS(x + 72, 150, confirmed[i] ? "LISTO" : "< IZQ  DER >", confirmed[i] ? rgb(120, 255, 120) : rgb(255, 255, 255), 1);
            /* mini vehiculo dibujado con ruedas */
            int cx = x + 72, cy = 215;
            gRect(cx - 30, cy + 14, 60, 3, rgb(60, 60, 60));
            gCircle((float)cx - 14, (float)cy, 12, rgb(30, 30, 34)); gCircle((float)cx + 18, (float)cy + 4, vehSel[i] == 1 ? 12.0f : 7.0f, rgb(30, 30, 34));
            gLine((float)cx - 14, (float)cy, (float)cx + 4, (float)cy - 22, rgb(150, 150, 160), 4);
        }
        gTextCS(SW / 2, 310, "X CONFIRMAR   O CAMBIAR   TODOS LISTOS -> NIVELES", rgb(200, 210, 230), 1);
        break; }
    case ST_LEVELS: {
        panelBG(dt);
        gTextCS(SW / 2, 10, nPlayers > 1 ? "ELIGE NIVEL - CARRERA" : "ELIGE NIVEL", rgb(255, 230, 60), 3);
        int n = (int)builtin.size();
        int pg = sel / 24;
        { char pb[32]; snprintf(pb, sizeof(pb), "PAGINA %d/%d", pg + 1, (n + 23) / 24); gTextS(SW - 110, 14, pb, rgb(255, 255, 255), 1); }
        for (int i = pg * 24; i < n && i < pg * 24 + 24; i++) {
            int cx = 32 + ((i % 24) % 6) * 100, cy = 50 + ((i % 24) / 6) * 60;
            u32 bg = i == sel ? rgb(255, 230, 60) : rgb(30, 36, 70);
            gRect(cx - 1, cy - 1, 94, 54, rgb(0, 0, 0)); gRect(cx, cy, 92, 52, bg);
            char b[16]; snprintf(b, sizeof(b), "%d", i + 1);
            gTextS(cx + 6, cy + 6, b, i == sel ? rgb(0, 0, 0) : rgb(255, 255, 255), 3);
            if (bestT[i] > 0) { snprintf(b, sizeof(b), "%.1fS", bestT[i]); gText(cx + 6, cy + 40, b, i == sel ? rgb(0, 0, 0) : rgb(180, 255, 180), 1); }
            for (int k = 0; k < 3 && bestTok[i] > 0; k++) drawStar((float)(cx + 62 + k * 10), (float)(cy + 10), 4, k < (bestTok[i] >= 5 ? 3 : (bestTok[i] >= 3 ? 2 : 1)) ? rgb(255, 214, 40) : rgb(70, 70, 90));
        }
        gRectA(0, SH - 34, SW, 34, rgb(0, 0, 0), 170);
        gTextCS(SW / 2, SH - 28, builtin[sel].name.c_str(), rgb(255, 255, 255), 2);
        gTextCS(SW / 2, SH - 10, "X JUGAR   O VOLVER   L1/R1 PAGINA", rgb(180, 190, 210), 1);
        break; }
    case ST_MYMAPS: {
        panelBG(dt);
        gTextCS(SW / 2, 20, "MIS MAPAS", rgb(255, 230, 60), 3);
        for (int i = 0; i < 8; i++) {
            Level L; char path[256]; bool ok = false;
            FILE* f = fopen(mapPath(i, path, sizeof(path)), "r"); if (f) { ok = true; fclose(f); }
            char b[64]; snprintf(b, sizeof(b), "RANURA %d  %s", i + 1, ok ? "- MAPA GUARDADO" : "- VACIA");
            int y = 70 + i * 24;
            if (i == sel) gRectA(120, y - 4, 400, 20, rgb(255, 255, 255), 60);
            gTextCS(SW / 2, y, b, i == sel ? rgb(255, 255, 255) : rgb(160, 170, 200), 2);
        }
        gTextCS(SW / 2, 280, "X JUGAR   TRIANGULO EDITAR   O VOLVER", rgb(200, 210, 230), 1);
        gTextCS(SW / 2, 300, "CREA MAPAS EN EL CREADOR Y GUARDALOS AQUI", rgb(160, 170, 200), 1);
        break; }
    case ST_GAME: G.draw(); break;
    case ST_PAUSE:
        G.draw(); gRectA(0, 0, SW, SH, rgb(0, 0, 0), 150);
        gTextCS(SW / 2, 80, "PAUSA", rgb(255, 230, 60), 5);
        { const char* it[3] = { pauseItems[0], pauseItems[1], isTest ? "VOLVER AL EDITOR" : "SALIR AL MENU" }; drawList(it, 3, 160, 34, 2); }
        break;
    case ST_RESULT: {
        G.draw(); gRectA(0, 0, SW, SH, rgb(0, 0, 20), 170);
        if (nPlayers == 1) {
            bool win = G.pl[0].finished;
            gTextCS(SW / 2, 40, win ? "NIVEL COMPLETADO!" : "NIVEL TERMINADO", win ? rgb(255, 230, 60) : rgb(255, 120, 100), 4);
            char b[64];
            snprintf(b, sizeof(b), "TIEMPO %.2f S", win ? G.pl[0].finishT : G.time); gTextCS(SW / 2, 110, b, rgb(255, 255, 255), 2);
            snprintf(b, sizeof(b), "ESTRELLAS %d / %d", G.pl[0].tokens, G.tokensTotal); gTextCS(SW / 2, 136, b, rgb(255, 214, 40), 2);
            if (!isCustom && bestT[curLevel] > 0) { snprintf(b, sizeof(b), "MEJOR %.2f S", bestT[curLevel]); gTextCS(SW / 2, 162, b, rgb(150, 255, 150), 2); }
        } else {
            gTextCS(SW / 2, 30, "RESULTADOS", rgb(255, 230, 60), 4);
            for (int pos = 1; pos <= nPlayers; pos++) {
                int who = -1;
                for (int i = 0; i < nPlayers; i++) if (G.pl[i].finished && G.pl[i].place == pos) who = i;
                char b[64];
                if (who >= 0) { snprintf(b, sizeof(b), "%d. JUGADOR %d   %.2f S   %d ESTRELLAS", pos, who + 1, G.pl[who].finishT, G.pl[who].tokens); drawPlayerTag(who, 120, 90 + pos * 30 - 4, ""); gTextS(270, 90 + pos * 30, b, rgb(255, 255, 255), 1); }
            }
        }
        int items = (nPlayers == 1 && !isCustom && curLevel + 1 < (int)builtin.size() && G.pl[0].finished) ? 3 : 2;
        const char* it3[3] = { "SIGUIENTE NIVEL", "REINTENTAR", "MENU" }; const char* it2[2] = { "REINTENTAR", "MENU" };
        drawList(items == 3 ? it3 : it2, items, 230, 30, 2);
        break; }
    case ST_EDIT: editorDraw(); break;
    case ST_OPTIONS: {
        panelBG(dt);
        gTextCS(SW / 2, 20, "OPCIONES", rgb(255, 230, 60), 4);
        char a[48], b[48], c[48];
        snprintf(a, sizeof(a), "MUSICA   < %d >", optMusic); snprintf(b, sizeof(b), "EFECTOS  < %d >", optSfx); snprintf(c, sizeof(c), "SANGRE   < %s >", gBlood ? "SI" : "NO");
        const char* it[4] = { a, b, c, "VOLVER" };
        drawList(it, 4, 80, 30, 2);
        gRectA(60, 215, 520, 110, rgb(30, 40, 110), 210); gFrame(60, 215, 520, 110, rgb(114, 137, 218));
        gTextCS(SW / 2, 226, "UNETE A MI SERVIDOR DE DISCORD", rgb(255, 255, 255), 2);
        gTextCS(SW / 2, 256, DISCORD_URL, rgb(150, 190, 255), 2);
        gTextCS(SW / 2, 290, "NOVEDADES, MAPAS DE LA COMUNIDAD Y SOPORTE", rgb(200, 210, 240), 1);
        gTextCS(SW / 2, 306, "Desarrollado por " GAME_AUTHOR, rgb(255, 220, 120), 1);
        break; }
    case ST_MEANING: {
        panelBG(dt);
        gTextCS(SW / 2, 14, "SIGNIFICADO DEL NOMBRE", rgb(255, 230, 60), 3);
        static const char* A[6] = { "WILD", "OUTRAGEOUS", "BUMPY", "BRUTAL", "LOONY", "YEEHAW" };
        static const char* Bw[5] = { "RECKLESS", "ABSURD", "LEGENDARY", "LAUNCHING", "YIPPEE" };
        const char* l1 = "WOBBLY"; const char* l2 = "RALLY";
        for (int i = 0; i < 6; i++) { char s[2] = { l1[i], 0 }; gTextS(120, 60 + i * 22, s, rgb(255, 214, 40), 2); gTextS(150, 60 + i * 22, A[i], rgb(255, 255, 255), 2); }
        for (int i = 0; i < 5; i++) { char s[2] = { l2[i], 0 }; gTextS(360, 60 + i * 22, s, rgb(255, 214, 40), 2); gTextS(390, 60 + i * 22, Bw[i], rgb(255, 255, 255), 2); }
        drawLogo(220, 3);
        gTextCS(SW / 2, 270, "UN JUEGO DE FISICAS ABSURDAS PARA PS3", rgb(200, 210, 240), 1);
        gTextCS(SW / 2, 300, "Desarrollado por " GAME_AUTHOR, rgb(255, 220, 120), 2);
        gTextCS(SW / 2, 335, "O VOLVER", rgb(160, 170, 200), 1);
        break; }
    case ST_CONTROLS: {
        panelBG(dt);
        gTextCS(SW / 2, 14, "CONTROLES", rgb(255, 230, 60), 3);
        const char* L[] = { "ARRIBA / R2 ........ ACELERAR", "ABAJO / L2 ......... FRENAR Y MARCHA ATRAS", "IZQ / DER ......... INCLINARSE (STICK TAMBIEN)", "X ................. SALTAR (HOP)", "CIRCULO ........... SALIR DISPARADO", "TRIANGULO ......... REINTENTAR DESDE CHECKPOINT", "START ............. PAUSA", "", "RECOGE ESTRELLAS, EVITA PINCHOS, SIERRAS Y MINAS", "LLEGA A LA META ANTES QUE TUS AMIGOS" };
        for (int i = 0; i < 10; i++) gTextCS(SW / 2, 64 + i * 22, L[i], i < 7 ? rgb(255, 255, 255) : rgb(180, 220, 255), 1 + (i < 7 ? 1 : 0));
        gTextCS(SW / 2, 335, "O VOLVER", rgb(160, 170, 200), 1);
        break; }
    }
}

bool g_quit = false;

int appMain() {
    if (!plat_init()) return 1;
    buildLevels();
    loadPrefs();
    audioInitSynth(); applyVol();
    plat_audio_start(audioMix);
    char dir[256]; snprintf(dir, sizeof(dir), "%smaps", plat_dir()); plat_mkdir(dir);
    srand(12345);
    attractReset();
    audioPlayMusic(0);
    double prev = plat_time(), acc = 0;
    memset(padCur, 0, sizeof(padCur)); memset(padPrev, 0, sizeof(padPrev));
    while (plat_running() && !g_quit) {
        double now = plat_time();
        double fr = now - prev; prev = now;
        if (fr > 0.1) fr = 0.1;
        acc += fr;
        memcpy(padPrev, padCur, sizeof(padCur));
        plat_poll(padCur);
        int steps = 0;
        while (acc >= 1.0 / 60.0 && steps < 3) {
            stepLogic(1.0f / 60.0f);
            memcpy(padPrev, padCur, sizeof(padCur));
            acc -= 1.0 / 60.0; steps++;
        }
        if (steps == 3) acc = 0;
        drawScreen(1.0f / 60.0f * (st == ST_TITLE || st == ST_MAIN || st == ST_CHAR || st == ST_PLAYERS || st == ST_CHARM || st == ST_LEVELS || st == ST_MYMAPS || st == ST_OPTIONS || st == ST_MEANING || st == ST_CONTROLS ? 1 : 0));
        plat_present(fb);
    }
    savePrefs();
    plat_shutdown();
    return 0;
}
