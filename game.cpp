#include "game.h"
#include "gfx.h"
#include "audio.h"

bool gBlood = true;
const char* vehName[NVEH] = { "SILLA DE RUEDAS", "MOTO LOCA", "SEGWAY", "TRICICLO" };
const char* vehDesc[NVEH] = { "Clasico y ligero", "Rapida y wheelies", "Estable y corto", "Lento pero fuerte" };

struct WDef { float x, y, r, mass, accel, maxSpin, grip; bool drive; };
struct VDef {
    int nw; WDef w[2];
    V2 seat, back, front, handle;
    V2 hip, chest, head, hand0, hand1, foot0, foot1;
    float wheelie, hopV;
    u32 body, accent;
};
static const VDef VD[NVEH] = {
    /* silla de ruedas */
    { 2, { { -6, 14, 15, 1.2f, 34, 30, 0.7f, true }, { 28, 22, 6, 0.4f, 0, 0, 0.1f, false } },
      V2(0, 0), V2(-14, -24), V2(26, 8), V2(12, -10),
      V2(0, -6), V2(-4, -23), V2(-3, -37), V2(12, -10), V2(10, -8), V2(26, 10), V2(24, 12),
      0, 430, 0, 0 },
    /* moto */
    { 2, { { -26, 16, 13, 1.4f, 50, 50, 0.7f, true }, { 26, 16, 13, 1.0f, 0, 0, 0.2f, false } },
      V2(0, 0), V2(-14, -14), V2(8, 14), V2(22, -20),
      V2(0, -6), V2(7, -23), V2(10, -36), V2(22, -20), V2(20, -18), V2(8, 12), V2(10, 14),
      230, 400, 0, 0 },
    /* segway */
    { 2, { { -5, 24, 17, 1.2f, 36, 34, 0.6f, true }, { 5, 24, 17, 1.2f, 36, 34, 0.6f, true } },
      V2(0, 18), V2(-12, 18), V2(12, 18), V2(14, -22),
      V2(0, -12), V2(2, -32), V2(3, -46), V2(14, -22), V2(12, -20), V2(-6, 16), V2(8, 16),
      0, 440, 0, 0 },
    /* triciclo */
    { 2, { { 24, 16, 14, 1.4f, 42, 30, 0.6f, true }, { -20, 20, 9, 0.8f, 0, 0, 0.2f, false } },
      V2(-2, 0), V2(-9, -12), V2(14, 12), V2(22, -6),
      V2(-2, -6), V2(2, -22), V2(6, -35), V2(22, -6), V2(20, -4), V2(14, 12), V2(12, 14),
      0, 440, 0, 0 }
};
static const u32 SHIRT[4] = { 0xE03030, 0x3070E0, 0x30B050, 0xE0C020 };
static const u32 PANTS[4] = { 0x2A2A5A, 0x2A2A5A, 0x4A3A2A, 0x3A3A3A };
static const u32 SKIN = 0xF0C8A0;

void Game::addPart(int kind, V2 p, V2 v, float life, float sz, u32 col) {
    if (parts.size() > 700) return;
    Particle q; q.p = p; q.v = v; q.life = q.max = life; q.sz = sz; q.col = col; q.kind = kind;
    parts.push_back(q);
}
void Game::blood(V2 p, V2 v, int count) {
    if (!gBlood) return;
    for (int i = 0; i < count; i++) addPart(0, p, v * 0.3f + V2(frange(-120, 120), frange(-220, 40)), frange(0.8f, 2.2f), frange(1.2f, 2.4f), rgb(160 + rand() % 60, 8, 10));
}

void Game::init(const Level& L, int n, const int* veh, const int* pads, bool att) {
    lv = L; lv.finalize();
    w = World(); w.lv = &lv;
    np = n; attract = att; test = false; hideHud = false;
    hz.clear(); parts.clear(); stains.clear(); stainHead = 0;
    time = 0; countdown = att ? 0.0f : 3.2f; endT = 0; shake = 0; state = att ? 1 : 0; winner = -1; finishedCount = 0; attractT = 0;
    tokensTotal = 0;
    V2 spawn(0, 0); bool haveSpawn = false;
    int bodyId = 10;
    for (size_t i = 0; i < lv.objs.size(); i++) {
        Obj& o = lv.objs[i];
        HZ h; h.o = o; h.active = true; h.body = -1; h.n0 = -1; h.anim = 0; h.cd = 0;
        if (o.t == O_SPAWN) { spawn = V2(o.x, o.y); haveSpawn = true; }
        if (o.t == O_TOKEN) tokensTotal++;
        if (o.t == O_CRATE) {
            float sz = 7.0f * o.s;
            h.body = bodyId++;
            int a = w.add(V2(o.x - sz, o.y - sz), sz, 1.2f, h.body, NK_OBJ);
            int b = w.add(V2(o.x + sz, o.y - sz), sz, 1.2f, h.body, NK_OBJ);
            int c = w.add(V2(o.x + sz, o.y + sz), sz, 1.2f, h.body, NK_OBJ);
            int d = w.add(V2(o.x - sz, o.y + sz), sz, 1.2f, h.body, NK_OBJ);
            h.n0 = a;
            w.link(a, b); w.link(b, c); w.link(c, d); w.link(d, a); w.link(a, c); w.link(b, d);
            for (int k = a; k <= d; k++) w.n[k].mu = 0.55f;
        }
        if (o.t == O_BOULDER) {
            h.body = bodyId++;
            int a = w.add(V2(o.x, o.y), 26.0f * o.s, 7.0f * o.s, h.body, NK_OBJ);
            w.n[a].wheel = true; w.n[a].reac = 0.9f; w.n[a].grip = 0.3f; w.n[a].maxSpin = 80; w.n[a].spin = 0;
            h.n0 = a;
            w.sleepBody(h.body, true);
        }
        hz.push_back(h);
    }
    if (!haveSpawn) spawn = V2(0, 0);
    for (int i = 0; i < 4; i++) { vehSel[i] = veh ? veh[i] : 0; padSel[i] = pads ? pads[i] : i; }
    for (int i = 0; i < np; i++) spawnPlayer(i, vehSel[i], padSel[i], spawn);
    cam = V2(spawn.x, spawn.y - 30); zoom = 1.6f;
}

void Game::spawnPlayer(int pi, int veh, int pad, V2 ground) {
    Player& P = pl[pi];
    const VDef& D = VD[veh];
    P = Player();
    P.pad = pad; P.veh = veh; P.col = pi; P.idx = pi;
    float bottom = -1e9f;
    for (int i = 0; i < D.nw; i++) bottom = maxf(bottom, D.w[i].y + D.w[i].r);
    V2 org(ground.x - pi * 70.0f, ground.y - bottom - 4);
    int body = pi;
    P.l0 = (int)w.l.size();
    P.nw = D.nw;
    std::vector<int> chassis;
    for (int i = 0; i < D.nw; i++) {
        int k = w.add(org + V2(D.w[i].x, D.w[i].y), D.w[i].r, D.w[i].mass, body, NK_VEH);
        Node& nd = w.n[k]; nd.wheel = true; nd.grip = D.w[i].grip; nd.mu = 0.3f;
        nd.reac = D.w[i].drive ? 0.16f : 0.95f; nd.accel = D.w[i].drive ? D.w[i].accel : 0; nd.maxSpin = D.w[i].drive ? D.w[i].maxSpin : 40;
        P.w[i] = k; chassis.push_back(k);
    }
    P.seat = w.add(org + D.seat, 3, 1.6f, body, NK_VEH);
    P.back = w.add(org + D.back, 3, 1.2f, body, NK_VEH);
    P.front = w.add(org + D.front, 3, 1.0f, body, NK_VEH);
    P.handle = w.add(org + D.handle, 3, 0.8f, body, NK_VEH);
    chassis.push_back(P.seat); chassis.push_back(P.back); chassis.push_back(P.front); chassis.push_back(P.handle);
    for (size_t i = 0; i < chassis.size(); i++) for (size_t j = i + 1; j < chassis.size(); j++) w.link(chassis[i], chassis[j], 1.0f, 0, LK_RIGID);
    /* ragdoll */
    V2 hip = org + D.hip, chest = org + D.chest, head = org + D.head;
    V2 h0 = org + D.hand0, h1 = org + D.hand1, f0 = org + D.foot0, f1 = org + D.foot1;
    P.head = w.add(head, 6.5f, 1.2f, body, NK_HEAD);
    P.chest = w.add(chest, 4.5f, 2.2f, body, NK_CHEST);
    P.hip = w.add(hip, 4.5f, 2.2f, body, NK_HIP);
    P.eA = w.add((chest + h0) * 0.5f + V2(-2, 5), 2.5f, 0.5f, body, NK_LIMB);
    P.hA = w.add(h0, 2.5f, 0.4f, body, NK_LIMB);
    P.eB = w.add((chest + h1) * 0.5f + V2(-2, 5), 2.5f, 0.5f, body, NK_LIMB);
    P.hB = w.add(h1, 2.5f, 0.4f, body, NK_LIMB);
    P.kA = w.add((hip + f0) * 0.5f + V2(4, -5), 3.0f, 0.6f, body, NK_LIMB);
    P.fA = w.add(f0, 3.0f, 0.5f, body, NK_LIMB);
    P.kB = w.add((hip + f1) * 0.5f + V2(4, -5), 3.0f, 0.6f, body, NK_LIMB);
    P.fB = w.add(f1, 3.0f, 0.5f, body, NK_LIMB);
    for (int k = P.head; k <= P.fB; k++) w.n[k].mu = 0.4f;
    struct BL { int a, b, layer; u32 col; float th; };
    int sp = w.link(P.hip, P.chest, 0.9f, 0, LK_SPINE);
    int nk = w.link(P.chest, P.head, 0.9f, 0, LK_NECK);
    float dhh = (w.n[P.head].p - w.n[P.hip].p).len();
    w.limit(P.head, P.hip, dhh * 0.55f, dhh * 1.02f, LK_SPINE);
    int ids[8];
    ids[0] = w.link(P.chest, P.eA, 1, 0, LK_BONE); ids[1] = w.link(P.eA, P.hA, 1, 0, LK_BONE);
    ids[2] = w.link(P.chest, P.eB, 1, 0, LK_BONE); ids[3] = w.link(P.eB, P.hB, 1, 0, LK_BONE);
    ids[4] = w.link(P.hip, P.kA, 1, 0, LK_BONE); ids[5] = w.link(P.kA, P.fA, 1, 0, LK_BONE);
    ids[6] = w.link(P.hip, P.kB, 1, 0, LK_BONE); ids[7] = w.link(P.kB, P.fB, 1, 0, LK_BONE);
    float la = w.l[ids[0]].maxL + w.l[ids[1]].maxL, lb = w.l[ids[2]].maxL + w.l[ids[3]].maxL;
    float lc = w.l[ids[4]].maxL + w.l[ids[5]].maxL, ld = w.l[ids[6]].maxL + w.l[ids[7]].maxL;
    w.limit(P.chest, P.hA, la * 0.35f, la * 0.99f); w.limit(P.chest, P.hB, lb * 0.35f, lb * 0.99f);
    w.limit(P.hip, P.fA, lc * 0.30f, lc * 0.99f); w.limit(P.hip, P.fB, ld * 0.30f, ld * 0.99f);
    /* sujeciones al vehiculo */
    w.link(P.hip, P.seat, 0.7f, 14, LK_ATTACH); w.link(P.hip, P.back, 0.7f, 14, LK_ATTACH);
    w.link(P.chest, P.back, 0.6f, 16, LK_ATTACH);
    w.link(P.hA, P.handle, 0.35f, 24, LK_ATTACH); w.link(P.hB, P.handle, 0.35f, 24, LK_ATTACH);
    w.link(P.fA, P.front, 0.45f, 20, LK_ATTACH); w.link(P.fB, P.front, 0.45f, 20, LK_ATTACH);
    w.link(P.chest, P.handle, 0.20f, 22, LK_ATTACH);
    P.l1 = (int)w.l.size();
    P.nodes.clear(); P.local.clear();
    for (size_t i = 0; i < w.n.size(); i++) if (w.n[i].body == body) { P.nodes.push_back((int)i); P.local.push_back(w.n[i].p - org); }
    for (int i = P.l0; i < P.l1; i++) P.backup.push_back(w.l[i]);
    u32 shirt = SHIRT[pi], pants = PANTS[pi];
    P.bones.clear();
    Bone b;
    b.a = P.hip; b.b = P.kB; b.li = ids[6]; b.col = pants; b.th = 5; b.layer = 0; P.bones.push_back(b);
    b.a = P.kB; b.b = P.fB; b.li = ids[7]; P.bones.push_back(b);
    b.a = P.chest; b.b = P.eB; b.li = ids[2]; b.col = shirt; b.th = 4; P.bones.push_back(b);
    b.a = P.eB; b.b = P.hB; b.li = ids[3]; b.col = SKIN; b.th = 3.2f; P.bones.push_back(b);
    b.a = P.hip; b.b = P.chest; b.li = sp; b.col = shirt; b.th = 9; b.layer = 1; P.bones.push_back(b);
    b.a = P.chest; b.b = P.head; b.li = nk; b.col = SKIN; b.th = 3; P.bones.push_back(b);
    b.a = P.hip; b.b = P.kA; b.li = ids[4]; b.col = pants; b.th = 5.5f; b.layer = 2; P.bones.push_back(b);
    b.a = P.kA; b.b = P.fA; b.li = ids[5]; P.bones.push_back(b);
    b.a = P.chest; b.b = P.eA; b.li = ids[0]; b.col = shirt; b.th = 4.4f; P.bones.push_back(b);
    b.a = P.eA; b.b = P.hA; b.li = ids[1]; b.col = SKIN; b.th = 3.4f; P.bones.push_back(b);
    P.alive = true; P.ejected = false; P.finished = false; P.hadAnySever = false;
    P.deadT = P.finishT = P.hopCD = P.springCD = P.boostCD = P.sndCD = 0; P.tokens = 0; P.place = 0; P.cp = -1; P.hopHold = 0;
    P.respawn = org;
}

void Game::placePlayer(Player& P, V2 org) {
    for (size_t i = 0; i < P.nodes.size(); i++) {
        Node& nd = w.n[P.nodes[i]];
        nd.p = nd.o = org + P.local[i]; nd.spin = 0; nd.drv = 0; nd.brake = 0; nd.ang = 0;
    }
    for (int i = P.l0; i < P.l1; i++) w.l[i] = P.backup[i - P.l0];
    P.alive = true; P.ejected = false; P.deadT = 0; P.finished = false; P.finishT = 0;
}
void Game::respawnPlayer(int i) { placePlayer(pl[i], pl[i].respawn + V2(i * 0.0f, 0)); }
void Game::restartLevel() {
    int v[4], p[4];
    for (int i = 0; i < 4; i++) { v[i] = vehSel[i]; p[i] = padSel[i]; }
    Level L = lv; bool t = test;
    init(L, np, v, p, attract);
    test = t;
}

void Game::severNode(Player& P, int node) {
    bool any = false;
    for (int i = P.l0; i < P.l1; i++) {
        Link& L = w.l[i];
        if (!L.alive) continue;
        if ((L.a == node || L.b == node) && (L.kind == LK_BONE || L.kind == LK_NECK || L.kind == LK_ATTACH)) { L.alive = false; any = true; }
    }
    if (any) {
        Node& nd = w.n[node];
        blood(nd.p, V2(0, 0), 14);
        sfx(S_BONE, 1);
        P.hadAnySever = true;
    }
}

void Game::killPlayer(Player& P, V2 where, bool bl) {
    if (!P.alive) return;
    P.alive = false; P.deadT = 0;
    for (int i = P.l0; i < P.l1; i++) if (w.l[i].kind == LK_ATTACH) w.l[i].alive = false;
    P.ejected = true;
    if (bl) blood(where, V2(0, 0), 26);
    sfx(S_DIE, 1);
    for (int i = 0; i < P.nw; i++) { w.n[P.w[i]].drv = 0; w.n[P.w[i]].brake = 0; }
}

void Game::explode(V2 pos) {
    const float R = 150;
    for (size_t i = 0; i < w.n.size(); i++) {
        Node& nd = w.n[i];
        V2 d = nd.p - pos; float dist = d.len();
        if (dist < R && nd.im > 0) {
            V2 dir = dist > 1e-3f ? d * (1.0f / dist) : V2(0, -1);
            float f = 1.0f - dist / R;
            w.kick((int)i, dir * (f * 1100.0f) + V2(0, -f * 250.0f));
        }
    }
    for (int p = 0; p < np; p++) {
        Player& P = pl[p];
        for (size_t k = 0; k < P.nodes.size(); k++) {
            Node& nd = w.n[P.nodes[k]];
            float dist = (nd.p - pos).len();
            if (nd.kind == NK_HEAD || nd.kind == NK_CHEST || nd.kind == NK_HIP) { if (dist < 80) killPlayer(P, nd.p, true); }
            else if (nd.kind == NK_LIMB && dist < 105 && frand() < 0.7f) severNode(P, P.nodes[k]);
        }
    }
    for (int i = 0; i < 46; i++) { float a = frange(0, 6.283f), sp = frange(40, 360); addPart(1, pos, V2(cosf(a), sinf(a)) * sp, frange(0.3f, 0.9f), frange(4, 11), rgb(255, 150 + rand() % 90, 20)); }
    for (int i = 0; i < 26; i++) { float a = frange(0, 6.283f), sp = frange(20, 160); addPart(2, pos, V2(cosf(a), sinf(a) - 0.6f) * sp, frange(0.8f, 1.8f), frange(8, 16), rgb(60, 60, 64)); }
    for (int i = 0; i < 24; i++) { float a = frange(0, 6.283f), sp = frange(150, 520); addPart(4, pos, V2(cosf(a), sinf(a) - 0.3f) * sp, frange(0.3f, 0.8f), 1.5f, rgb(255, 230, 120)); }
    shake = 14;
    sfx(S_EXPLODE, 1);
}

void Game::control(Player& P, const Pad& pd, const Pad& prev) {
    const VDef& D = VD[P.veh];
    bool up = pd.b[B_UP] || pd.b[B_R2] || pd.ly < -0.5f;
    bool dn = pd.b[B_DOWN] || pd.b[B_L2] || pd.ly > 0.5f;
    float lean = 0;
    if (pd.b[B_LEFT] || pd.lx < -0.35f) lean -= 1;
    if (pd.b[B_RIGHT] || pd.lx > 0.35f) lean += 1;
    if (fabsf(pd.lx) > 0.35f && !pd.b[B_LEFT] && !pd.b[B_RIGHT]) lean = clampf(pd.lx * 1.3f, -1, 1);
    bool hop = pd.b[B_X] && !prev.b[B_X];
    bool eject = pd.b[B_O] && !prev.b[B_O];
    bool grounded = false;
    for (int i = 0; i < P.nw; i++) if (w.n[P.w[i]].ground) grounded = true;
    float gas = up ? 1.0f : 0.0f, rev = dn ? 1.0f : 0.0f;
    for (int i = 0; i < P.nw; i++) {
        Node& nd = w.n[P.w[i]];
        float spin = nd.spin;
        bool brake = (rev > 0 && gas <= 0 && spin > 6);
        nd.brake = brake ? 1.0f : 0.0f;
        nd.drv = brake ? 0.0f : (gas - rev);
    }
    const float dt = 1.0f / 60.0f;
    if (lean != 0) {
        float K = grounded ? 620.0f : 980.0f;
        w.kick(P.front, V2(0, lean * K * dt));
        w.kick(P.back, V2(0, -lean * K * dt));
        if (!grounded) { /* control aereo: tambien al jinete */
            w.kick(P.head, V2(0, lean * K * 0.5f * dt)); w.kick(P.hip, V2(0, -lean * K * 0.3f * dt));
        }
    }
    if (D.wheelie > 0 && gas > 0 && grounded) { w.kick(P.front, V2(0, -D.wheelie * dt)); w.kick(P.back, V2(0, D.wheelie * dt)); }
    if (hop && grounded && P.hopCD <= 0) {
        for (size_t k = 0; k < P.nodes.size(); k++) w.kick(P.nodes[k], V2(0, -D.hopV));
        P.hopCD = 0.55f; sfx(S_HOP, 1);
    }
    if (eject && !P.ejected) {
        for (int i = P.l0; i < P.l1; i++) if (w.l[i].kind == LK_ATTACH) w.l[i].alive = false;
        P.ejected = true;
        V2 v = (w.n[P.hip].p - w.n[P.hip].o) * (1.0f / w.dt);
        for (int k = P.head; k <= P.fB; k++) w.kick(k, V2(v.x * 0.15f, -280));
        sfx(S_EJECT, 1);
    }
}

void Game::hazards(Player& P) {
    float t = time;
    (void)t;
    for (size_t hi = 0; hi < hz.size(); hi++) {
        HZ& h = hz[hi];
        if (!h.active) continue;
        const Obj& o = h.o;
        float ca = cosf(o.a), sa = sinf(o.a);
        switch (o.t) {
        case O_TOKEN: {
            for (size_t k = 0; k < P.nodes.size(); k++) {
                Node& nd = w.n[P.nodes[k]];
                if (fabsf(nd.p.x - o.x) < 20 && fabsf(nd.p.y - o.y) < 20 && (nd.p - V2(o.x, o.y)).len() < nd.r + 9) { h.active = false; P.tokens++; sfx(S_COIN, 1); for (int i = 0; i < 8; i++) addPart(4, V2(o.x, o.y), V2(frange(-90, 90), frange(-130, 20)), 0.5f, 1.5f, rgb(255, 220, 60)); break; }
            }
            break; }
        case O_SPIKE: case O_SAW: {
            if (!P.alive && P.hadAnySever) break;
            for (size_t k = 0; k < P.nodes.size(); k++) {
                Node& nd = w.n[P.nodes[k]];
                if (nd.kind == NK_VEH) continue;
                bool hit = false;
                if (o.t == O_SPIKE) {
                    float dx = nd.p.x - o.x, dy = nd.p.y - o.y;
                    float lx = ca * dx + sa * dy, ly = -sa * dx + ca * dy;
                    float W = 30 * o.s;
                    hit = fabsf(lx) < W + nd.r * 0.5f && ly < nd.r * 0.5f && ly > -14 - nd.r * 0.5f;
                } else hit = (nd.p - V2(o.x, o.y)).len() < 20 * o.s + nd.r;
                if (!hit) continue;
                if (nd.kind == NK_HEAD || nd.kind == NK_CHEST || nd.kind == NK_HIP) {
                    if (P.alive) { killPlayer(P, nd.p, true); sfx(o.t == O_SAW ? S_SAW : S_SPIKE, 1); if (o.t == O_SAW) for (int i = 0; i < 10; i++) addPart(4, nd.p, V2(frange(-300, 300), frange(-300, 50)), 0.4f, 1.5f, rgb(255, 220, 130)); }
                } else if (nd.kind == NK_LIMB) {
                    int n0 = P.nodes[k];
                    bool attached = false;
                    for (int i = P.l0; i < P.l1; i++) if (w.l[i].alive && (w.l[i].a == n0 || w.l[i].b == n0) && w.l[i].kind != LK_RIGID) attached = true;
                    if (attached) { severNode(P, n0); sfx(o.t == O_SAW ? S_SAW : S_SPIKE, 0.8f); }
                }
            }
            break; }
        case O_MINE: {
            for (size_t k = 0; k < P.nodes.size(); k++) {
                Node& nd = w.n[P.nodes[k]];
                if ((nd.p - V2(o.x, o.y)).len() < nd.r + 13) { h.active = false; explode(V2(o.x, o.y)); break; }
            }
            break; }
        case O_BOOST: {
            bool in = false;
            for (size_t k = 0; k < P.nodes.size(); k++) {
                Node& nd = w.n[P.nodes[k]];
                float dx = nd.p.x - o.x, dy = nd.p.y - o.y;
                float lx = ca * dx + sa * dy, ly = -sa * dx + ca * dy;
                if (fabsf(lx) < 24 * o.s + 2 && ly > -22 && ly < 10) {
                    in = true;
                    if (nd.kind == NK_VEH || nd.kind == NK_CHEST || nd.kind == NK_HIP) w.kick(P.nodes[k], V2(ca, sa) * (2200.0f / 60.0f));
                }
            }
            if (in && P.boostCD <= 0) { sfx(S_BOOST, 1); P.boostCD = 0.7f; for (int i = 0; i < 6; i++) addPart(1, V2(o.x, o.y), V2(frange(-60, 60), frange(-120, -20)), 0.4f, 3, rgb(255, 200, 40)); }
            break; }
        case O_SPRING: {
            bool in = false;
            for (size_t k = 0; k < P.nodes.size() && !in; k++) {
                Node& nd = w.n[P.nodes[k]];
                if (nd.kind != NK_VEH) continue;
                float dx = nd.p.x - o.x, dy = nd.p.y - o.y;
                if (fabsf(dx) < 18 * o.s + nd.r && dy > -24 && dy < 6) in = true;
            }
            if (in && P.springCD <= 0) {
                P.springCD = 0.5f; sfx(S_SPRING, 1);
                for (size_t k = 0; k < P.nodes.size(); k++) {
                    Node& nd = w.n[P.nodes[k]];
                    V2 v = (nd.p - nd.o) * (1.0f / w.dt);
                    if (v.y > 0) w.kick(P.nodes[k], V2(0, -v.y * 1.9f));
                    w.kick(P.nodes[k], V2(0, -860));
                }
            }
            break; }
        case O_CHECK: {
            if ((int)hi > P.cp && w.n[P.seat].p.x > o.x) {
                P.cp = (int)hi; sfx(S_CHECK, 1);
                const VDef& D = VD[P.veh];
                float bottom = -1e9f; for (int i = 0; i < D.nw; i++) bottom = maxf(bottom, D.w[i].y + D.w[i].r);
                P.respawn = V2(o.x - P.idx * 6.0f, o.y - bottom - 6);
                for (int i = 0; i < 14; i++) addPart(3, V2(o.x, o.y - 45), V2(frange(-100, 100), frange(-220, -40)), 1.2f, 2.5f, rgb(80 + rand() % 150, 120 + rand() % 130, 255));
            }
            break; }
        case O_FINISH: {
            if (P.finished || !P.alive) break;
            for (size_t k = 0; k < P.nodes.size(); k++) {
                Node& nd = w.n[P.nodes[k]];
                if (fabsf(nd.p.x - o.x) < 26 && nd.p.y > o.y - 110 && nd.p.y < o.y + 12) {
                    P.finished = true; P.finishT = time; finishedCount++;
                    P.place = finishedCount;
                    if (winner < 0) { winner = P.idx; sfx(S_WIN, 1); }
                    for (int i = 0; i < 40; i++) addPart(3, V2(o.x, o.y - 60), V2(frange(-200, 200), frange(-380, -60)), frange(1.0f, 2.2f), 3, rgb(120 + rand() % 130, 80 + rand() % 170, 80 + rand() % 170));
                    break;
                }
            }
            break; }
        }
    }
}

void Game::update(float dt) {
    shake = maxf(0, shake - dt * 30);
    attractT += dt;
    if (state == 0) {
        float before = countdown;
        countdown -= dt;
        if ((int)ceilf(before) != (int)ceilf(countdown) && countdown > 0) sfx(S_COUNT3, 1);
        if (countdown <= 0) { state = 1; sfx(S_GO, 1); }
    }
    if (state >= 1) time += dt;
    /* sueno de rocas */
    for (size_t i = 0; i < hz.size(); i++) {
        HZ& h = hz[i];
        if (h.o.t == O_BOULDER && h.active && w.n[h.n0].asleep) {
            for (int p = 0; p < np; p++) if (fabsf(w.n[pl[p].seat].p.x - w.n[h.n0].p.x) < 330) { w.sleepBody(h.body, false); break; }
        }
    }
    /* controles */
    for (int i = 0; i < np; i++) {
        Player& P = pl[i];
        P.hopCD -= dt; P.springCD -= dt; P.boostCD -= dt; P.sndCD -= dt;
        Pad pd, pv;
        memset(&pd, 0, sizeof(pd)); memset(&pv, 0, sizeof(pv));
        if (attract) {
            pd.b[B_UP] = true;
            if (P.ejected) pd.b[B_UP] = false;
            int ph = (int)(attractT * 0.6f);
            pv.b[B_X] = (((int)((attractT - dt) * 1.4f)) % 2) == 0;
            pd.b[B_X] = (((int)(attractT * 1.4f)) % 2) == 0 && (ph % 3 != 1);
            if (w.n[P.seat].p.x > 0 && (int)(attractT * 2) % 7 == 0) pd.lx = 0.6f;
        } else if (padCur[P.pad].on) { pd = padCur[P.pad]; pv = padPrev[P.pad]; }
        if (state == 1 && P.alive && !P.finished) control(P, pd, pv);
        else for (int k = 0; k < P.nw; k++) { w.n[P.w[k]].drv = 0; w.n[P.w[k]].brake = P.finished ? 0.4f : 0.0f; }
        if (state == 1 && !P.alive && !attract && padCur[P.pad].on && pHit(P.pad, B_TR) && P.deadT > 0.2f) respawnPlayer(i);
        if (state == 1 && P.alive && !attract && padCur[P.pad].on && pHit(P.pad, B_TR) && P.deadT <= 0.0f && !P.finished) {
            /* reintentar voluntario */
            respawnPlayer(i);
        }
    }
    w.step(dt);
    /* danos por impacto */
    for (int i = 0; i < np; i++) {
        Player& P = pl[i];
        for (size_t k = 0; k < P.nodes.size(); k++) {
            int ni = P.nodes[k]; Node& nd = w.n[ni];
            float hit = nd.hit;
            if (hit < 260) continue;
            if (P.sndCD <= 0) { sfx(S_HIT, clampf(hit / 900.0f, 0.2f, 1.0f)); P.sndCD = 0.08f; }
            if (nd.kind == NK_HEAD && hit > 300) blood(nd.p, V2(0, 0), (int)(hit / 120));
            if (P.alive && !P.finished) {
                if (nd.kind == NK_HEAD && hit > 560) { killPlayer(P, nd.p, true); sfx(S_BONE, 1); }
                else if ((nd.kind == NK_CHEST || nd.kind == NK_HIP) && hit > 880) { killPlayer(P, nd.p, true); sfx(S_BONE, 1); }
            }
            if (nd.kind == NK_LIMB && hit > 760 && frand() < 0.45f) severNode(P, ni);
            if (hit > 520 && (nd.kind == NK_VEH || nd.kind == NK_CHEST)) shake = maxf(shake, 4);
        }
        /* ruedas pinchadas: nada. Enlaces rotos */
        for (size_t b = 0; b < w.broken.size(); b++) {
            int li = w.broken[b];
            if (li >= P.l0 && li < P.l1 && w.l[li].kind == LK_ATTACH && !P.ejected && (w.l[li].a == P.hip || w.l[li].a == P.chest)) {
                P.ejected = true;
                for (int q = P.l0; q < P.l1; q++) if (w.l[q].kind == LK_ATTACH && (w.l[q].a == P.hip || w.l[q].a == P.chest)) w.l[q].alive = false;
                sfx(S_EJECT, 1);
            }
        }
        if (P.alive && (w.n[P.head].p.y > lv.killY || w.n[P.seat].p.y > lv.killY)) { killPlayer(P, w.n[P.seat].p, false); }
        if (!P.alive) P.deadT += dt;
        if (!P.alive && P.deadT > 2.6f && (np > 1 || attract) && state == 1) respawnPlayer(i);
        if (P.alive && P.ejected && (w.n[P.head].p.y > lv.killY)) killPlayer(P, w.n[P.head].p, false);
        /* si el cuerpo cae al vacio tras morir, se queda */
        if (state >= 1) hazards(P);
        /* motor */
        float spn = 0;
        for (int k = 0; k < P.nw; k++) spn = maxf(spn, fabsf(w.n[P.w[k]].spin) / (VD[P.veh].w[0].maxSpin > 1 ? VD[P.veh].w[0].maxSpin : 24.0f));
        audioEngine(i, clampf(spn, 0, 1), (P.alive && !P.ejected && state == 1) ? (attract ? 0.25f : 1.0f) : 0.0f);
    }
    /* estado de fin */
    if (state == 1 && finishedCount > 0) {
        if (np == 1 || finishedCount >= np) { state = 2; endT = 1.4f; }
        else { endT += dt; if (endT > 10) { state = 2; endT = 0.5f; } }
    }
    if (state == 2) { endT -= dt; if (endT <= 0) state = 3; }
    /* particulas */
    for (size_t i = 0; i < parts.size();) {
        Particle& q = parts[i];
        q.life -= dt;
        bool remove = q.life <= 0;
        if (!remove) {
            if (q.kind == 0 || q.kind == 4 || q.kind == 3) q.v.y += 700.0f * dt;
            if (q.kind == 1) { q.v.y -= 60 * dt; q.v = q.v * (1.0f - 2.0f * dt); }
            if (q.kind == 2) { q.v.y -= 90 * dt; q.v = q.v * (1.0f - 1.5f * dt); }
            q.p += q.v * dt;
            if (q.kind == 0 && insideSolid(lv, q.p)) {
                if (stains.size() < 1600) stains.push_back(q.p); else { stains[stainHead] = q.p; stainHead = (stainHead + 1) % 1600; }
                remove = true;
            }
        }
        if (remove) { parts[i] = parts.back(); parts.pop_back(); } else i++;
    }
    /* crates: sonido */
    /* camara */
    V2 sum(0, 0); float cnt = 0; float minx = 1e9f, maxx = -1e9f, miny = 1e9f, maxy = -1e9f; V2 vel(0, 0);
    for (int i = 0; i < np; i++) {
        Player& P = pl[i];
        if (P.finished && np > 1) continue;
        V2 p = w.n[P.seat].p;
        sum += p; cnt += 1; vel += (w.n[P.seat].p - w.n[P.seat].o) * (1.0f / w.dt);
        minx = minf(minx, p.x); maxx = maxf(maxx, p.x); miny = minf(miny, p.y); maxy = maxf(maxy, p.y);
    }
    if (cnt < 1) { for (int i = 0; i < np; i++) { V2 p = w.n[pl[i].seat].p; sum += p; cnt += 1; minx = minf(minx, p.x); maxx = maxf(maxx, p.x); miny = minf(miny, p.y); maxy = maxf(maxy, p.y); } }
    V2 target = sum * (1.0f / cnt);
    vel = vel * (1.0f / cnt);
    float tz;
    if (np == 1) { float sp = vel.len(); tz = 1.75f - 0.6f * clampf(sp / 900.0f, 0, 1); target += V2(clampf(vel.x * 0.18f, -60, 60), clampf(vel.y * 0.08f, -30, 30) - 10); }
    else { float needW = (maxx - minx) + 300, needH = (maxy - miny) + 220; tz = clampf(minf(SW / needW, SH / needH), 0.55f, 1.6f); }
    cam.x += (target.x - cam.x) * clampf(dt * 5.0f, 0, 1);
    cam.y += (target.y - cam.y) * clampf(dt * 4.0f, 0, 1);
    zoom += (tz - zoom) * clampf(dt * 2.0f, 0, 1);
    if (state == 0) { zoom = lerpf(zoom, 1.5f, 0.1f); }
}

/* ===================== DIBUJO ===================== */
static V2 gC2; static float gZ2 = 1;
static inline float X(float x) { return (x - gC2.x) * gZ2 + SW * 0.5f; }
static inline float Y(float y) { return (y - gC2.y) * gZ2 + SH * 0.5f; }

static void drawWheel(const Node& nd, u32 tire, u32 rim, bool spokes) {
    float px = X(nd.p.x), py = Y(nd.p.y), r = nd.r * gZ2;
    gCircle(px, py, r, tire);
    gCircle(px, py, r * 0.68f, rim);
    if (spokes) for (int i = 0; i < 4; i++) { float a = nd.ang + i * 0.7854f; gLine(px + cosf(a) * r * 0.66f, py + sinf(a) * r * 0.66f, px - cosf(a) * r * 0.66f, py - sinf(a) * r * 0.66f, mixc(rim, rgb(60, 60, 60), 0.5f), 1.0f); }
    else gCircle(px, py, r * 0.4f, mixc(rim, rgb(30, 30, 30), 0.3f));
    gCircle(px, py, r * 0.16f, rgb(50, 50, 50));
}
static void L(const Node& a, const Node& b, u32 c, float th) { gLine(X(a.p.x), Y(a.p.y), X(b.p.x), Y(b.p.y), c, th * gZ2); }

static void drawVehicle(const World& w, const Player& P) {
    const Node& seat = w.n[P.seat]; const Node& back = w.n[P.back]; const Node& front = w.n[P.front]; const Node& handle = w.n[P.handle];
    u32 acc = SHIRT[P.col];
    switch (P.veh) {
    case 0:
        L(back, seat, rgb(40, 40, 46), 4.5f); L(seat, front, rgb(150, 150, 160), 3.0f); L(seat, handle, rgb(110, 110, 120), 2.5f);
        L(w.n[P.w[0]], seat, rgb(130, 130, 140), 2.0f); L(w.n[P.w[1]], front, rgb(130, 130, 140), 2.5f);
        L(back, w.n[P.back], acc, 1); gLine(X(back.p.x), Y(back.p.y), X(back.p.x - 8), Y(back.p.y - 2), rgb(70, 70, 76), 2.5f * gZ2);
        drawWheel(w.n[P.w[1]], rgb(40, 40, 44), rgb(170, 170, 180), false);
        drawWheel(w.n[P.w[0]], rgb(36, 36, 40), rgb(190, 190, 200), true);
        break;
    case 1:
        L(w.n[P.w[0]], seat, acc, 5); L(seat, handle, acc, 5); L(handle, w.n[P.w[1]], rgb(170, 170, 180), 2.5f); L(seat, front, rgb(90, 90, 96), 4);
        L(back, seat, rgb(30, 30, 34), 6);
        gCircle(X(handle.p.x + 4), Y(handle.p.y - 1), 3.2f * gZ2, rgb(255, 240, 150));
        gLine(X(handle.p.x - 3), Y(handle.p.y - 3), X(handle.p.x + 3), Y(handle.p.y - 5), rgb(40, 40, 44), 2 * gZ2);
        gLine(X(w.n[P.w[0]].p.x - 3), Y(w.n[P.w[0]].p.y + 3), X(w.n[P.w[0]].p.x - 16), Y(w.n[P.w[0]].p.y + 6), rgb(120, 120, 128), 2.5f * gZ2);
        drawWheel(w.n[P.w[1]], rgb(30, 30, 34), rgb(200, 200, 210), true);
        drawWheel(w.n[P.w[0]], rgb(30, 30, 34), rgb(200, 200, 210), true);
        break;
    case 2:
        drawWheel(w.n[P.w[0]], rgb(30, 30, 34), rgb(110, 110, 120), true);
        L(back, front, rgb(60, 60, 68), 5); L(seat, handle, rgb(180, 180, 190), 3.2f);
        gLine(X(handle.p.x - 4), Y(handle.p.y), X(handle.p.x + 5), Y(handle.p.y - 1), rgb(40, 40, 44), 3 * gZ2);
        drawWheel(w.n[P.w[1]], rgb(30, 30, 34), rgb(130, 130, 140), true);
        break;
    default:
        L(w.n[P.w[1]], seat, acc, 3.5f); L(seat, front, rgb(120, 120, 130), 3); L(front, w.n[P.w[0]], rgb(120, 120, 130), 3);
        L(w.n[P.w[0]], handle, rgb(150, 150, 160), 3); L(back, seat, rgb(60, 40, 30), 5);
        gLine(X(handle.p.x - 3), Y(handle.p.y), X(handle.p.x + 4), Y(handle.p.y - 2), rgb(40, 40, 44), 3 * gZ2);
        drawWheel(w.n[P.w[1]], rgb(30, 30, 34), rgb(190, 190, 200), true);
        drawWheel(w.n[P.w[0]], rgb(30, 30, 34), rgb(190, 190, 200), true);
        break;
    }
}

static void drawRider(const World& w, const Player& P) {
    for (int layer = 0; layer < 3; layer++) {
        for (size_t i = 0; i < P.bones.size(); i++) {
            const Bone& b = P.bones[i];
            if (b.layer != layer) continue;
            const Node& A = w.n[b.a]; const Node& B = w.n[b.b];
            if (w.l[b.li].alive) {
                gLine(X(A.p.x), Y(A.p.y), X(B.p.x), Y(B.p.y), b.col, b.th * gZ2);
            }
        }
        /* manos, pies */
        if (layer == 0) { const Node& f = w.n[P.fB]; gCircle(X(f.p.x + 1.5f), Y(f.p.y + 1), 3.6f * gZ2, rgb(30, 30, 30)); }
        if (layer == 2) { const Node& f = w.n[P.fA]; gCircle(X(f.p.x + 1.5f), Y(f.p.y + 1), 3.8f * gZ2, rgb(30, 30, 30)); }
    }
    /* cabeza */
    const Node& h = w.n[P.head]; const Node& c = w.n[P.chest];
    bool neck = w.l[P.bones[5].li].alive;
    V2 u = (h.p - c.p).norm(); if (u.len() < 0.1f) u = V2(0, -1);
    V2 rgt = u.perp();
    float hr = 6.8f * gZ2;
    u32 hair = P.col == 0 ? rgb(70, 40, 20) : (P.col == 1 ? rgb(20, 20, 20) : (P.col == 2 ? rgb(200, 150, 40) : rgb(150, 60, 30)));
    gCircle(X(h.p.x), Y(h.p.y), hr, hair);
    gCircle(X(h.p.x + rgt.x * 1.3f - u.x * 1.0f), Y(h.p.y + rgt.y * 1.3f - u.y * 1.0f), hr * 0.8f, SKIN);
    float ex = X(h.p.x + rgt.x * 3.2f + u.x * 0.8f), ey = Y(h.p.y + rgt.y * 3.2f + u.y * 0.8f);
    if (!P.alive) { gLine(ex - 1.8f, ey - 1.8f, ex + 1.8f, ey + 1.8f, rgb(20, 20, 20), 1); gLine(ex - 1.8f, ey + 1.8f, ex + 1.8f, ey - 1.8f, rgb(20, 20, 20), 1); }
    else { gCircle(ex, ey, 1.9f * gZ2, rgb(255, 255, 255)); gCircle(ex + 0.6f, ey, 1.0f * gZ2, rgb(10, 10, 10)); }
    (void)neck;
    /* hands */
    gCircle(X(w.n[P.hA].p.x), Y(w.n[P.hA].p.y), 2.6f * gZ2, SKIN);
    gCircle(X(w.n[P.hB].p.x), Y(w.n[P.hB].p.y), 2.4f * gZ2, mixc(SKIN, rgb(0, 0, 0), 0.2f));
    /* casco / gorra */
    gLine(X(h.p.x - rgt.x * 3 + u.x * 4), Y(h.p.y - rgt.y * 3 + u.y * 4), X(h.p.x + rgt.x * 3 + u.x * 4), Y(h.p.y + rgt.y * 3 + u.y * 4), SHIRT[P.col], 3.0f * gZ2);
}

static void drawHUD(Game& g) {
    char buf[96];
    int mins = (int)(g.time / 60), secs = (int)g.time % 60, ds = (int)(g.time * 10) % 10;
    gRectA(0, 0, SW, 18, rgb(0, 0, 0), 90);
    snprintf(buf, sizeof(buf), "%02d:%02d.%d", mins, secs, ds);
    gTextS(8, 5, buf, rgb(255, 255, 255), 1);
    gTextCS(SW / 2, 5, g.lv.name.c_str(), rgb(255, 230, 120), 1);
    if (g.np == 1) {
        drawStar(SW - 60, 9, 6, rgb(255, 214, 40));
        snprintf(buf, sizeof(buf), "%d/%d", g.pl[0].tokens, g.tokensTotal);
        gTextS(SW - 50, 5, buf, rgb(255, 255, 255), 1);
    } else {
        for (int i = 0; i < g.np; i++) {
            int x = 8 + i * 70;
            gRect(x, 22, 62, 12, rgb(0, 0, 0));
            gRect(x + 1, 23, 60, 10, SHIRT[i]);
            snprintf(buf, sizeof(buf), "J%d %s", i + 1, g.pl[i].finished ? (g.pl[i].place == 1 ? "1o" : (g.pl[i].place == 2 ? "2o" : (g.pl[i].place == 3 ? "3o" : "4o"))) : "");
            gTextS(x + 3, 25, buf, rgb(255, 255, 255), 1);
        }
    }
    /* progreso */
    float finX = 1, spawnX = 0;
    for (size_t i = 0; i < g.hz.size(); i++) { if (g.hz[i].o.t == O_FINISH) finX = g.hz[i].o.x; if (g.hz[i].o.t == O_SPAWN) spawnX = g.hz[i].o.x; }
    gRect(120, SH - 10, SW - 240, 4, rgb(0, 0, 0)); gRect(121, SH - 9, SW - 242, 2, rgb(80, 80, 90));
    for (int i = 0; i < g.np; i++) {
        float p = clampf((g.w.n[g.pl[i].seat].p.x - spawnX) / (finX - spawnX + 1), 0, 1);
        gCircle(121 + p * (SW - 242), SH - 8, 3, SHIRT[i]);
    }
    if (g.state == 0) {
        int n = (int)ceilf(g.countdown);
        if (n > 3) n = 3;
        snprintf(buf, sizeof(buf), "%d", n);
        gTextCS(SW / 2, 120, buf, rgb(255, 255, 255), 8);
    } else if (g.state == 1 && g.time < 1.0f) gTextCS(SW / 2, 120, "YA!", rgb(255, 230, 60), 8);
    if (g.np == 1 && !g.attract) {
        Player& P = g.pl[0];
        if (!P.alive && P.deadT > 0.4f) {
            gTextCS(SW / 2, 100, "AUCH!", rgb(255, 80, 60), 6);
            gTextCS(SW / 2, 160, "TRIANGULO: REINTENTAR", rgb(255, 255, 255), 2);
        }
        if (P.finished) gTextCS(SW / 2, 100, "META!", rgb(255, 230, 60), 6);
    } else if (!g.attract) {
        for (int i = 0; i < g.np; i++) if (g.pl[i].finished && g.pl[i].place == 1 && g.state == 1) gTextCS(SW / 2, 90, g.pl[i].place == 1 ? "TENEMOS GANADOR!" : "", rgb(255, 230, 60), 3);
    }
}

void Game::draw() {
    float sx = shake > 0 ? frange(-shake, shake) * 0.4f : 0, sy = shake > 0 ? frange(-shake, shake) * 0.4f : 0;
    V2 cm(cam.x + sx, cam.y + sy);
    gC2 = cm; gZ2 = zoom;
    drawBackground(lv.theme, cm, zoom, attractT);
    drawTerrain(lv, cm, zoom);
    gC2 = cm; gZ2 = zoom;
    for (size_t i = 0; i < stains.size(); i++) {
        float px = X(stains[i].x), py = Y(stains[i].y);
        if (px < -2 || px > SW + 2 || py < -2 || py > SH + 2) continue;
        int s = zoom > 1.2f ? 3 : 2;
        gRect((int)px, (int)py, s, s, rgb(120, 6, 8));
    }
    for (size_t i = 0; i < hz.size(); i++) {
        HZ& h = hz[i];
        if (h.o.t == O_CRATE || h.o.t == O_BOULDER) continue;
        if (!h.active) continue;
        if (h.o.t == O_SPAWN && time > 0.01f && !attract) { /* mantener marca de salida */ }
        drawObjStatic(h.o, cm, zoom, attractT + time, false);
    }
    for (size_t i = 0; i < hz.size(); i++) {
        HZ& h = hz[i];
        if (h.o.t == O_CRATE) {
            Obj o = h.o;
            const Node& a = w.n[h.n0]; const Node& c = w.n[h.n0 + 2]; const Node& b = w.n[h.n0 + 1];
            o.x = (a.p.x + c.p.x) * 0.5f; o.y = (a.p.y + c.p.y) * 0.5f; o.a = atan2f(b.p.y - a.p.y, b.p.x - a.p.x);
            drawObjStatic(o, cm, zoom, time, true);
        } else if (h.o.t == O_BOULDER) {
            Obj o = h.o; const Node& a = w.n[h.n0]; o.x = a.p.x; o.y = a.p.y; o.a = a.ang;
            drawObjStatic(o, cm, zoom, time, true);
        }
    }
    for (int i = 0; i < np; i++) {
        const Player& P = pl[i];
        drawRider(w, P);
        drawVehicle(w, P);
        /* para dejar al jinete por encima: redibujar torso y cabeza */
        if (!P.ejected) drawRider(w, P);
        if (np > 1) { const Node& hd = w.n[P.head]; gTextCS((int)X(hd.p.x), (int)Y(hd.p.y) - 22, i == 0 ? "J1" : (i == 1 ? "J2" : (i == 2 ? "J3" : "J4")), SHIRT[i], 1); }
    }
    for (size_t i = 0; i < parts.size(); i++) {
        const Particle& q = parts[i];
        float px = X(q.p.x), py = Y(q.p.y);
        float a = q.life / q.max;
        if (q.kind == 0) gRect((int)px, (int)py, 2, 2, q.col);
        else if (q.kind == 1) gCircleA(px, py, q.sz * gZ2 * a, q.col, (int)(a * 255));
        else if (q.kind == 2) gCircleA(px, py, q.sz * gZ2 * (1.4f - a * 0.4f), q.col, (int)(a * 130));
        else if (q.kind == 3) { gRect((int)px, (int)py, 3, 3, q.col); }
        else gRect((int)px, (int)py, 2, 2, q.col);
    }
    if (!attract && !hideHud) drawHUD(*this);
}
