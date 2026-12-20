#include "physics.h"
#define SUB 2
#define ITER 4

int World::add(V2 p, float r, float mass, int body, int kind) {
    Node nd; nd.p = nd.o = p; nd.r = r; nd.im = mass > 0 ? 1.0f / mass : 0; nd.body = body; nd.kind = kind;
    nd.mu = kind == NK_OBJ ? 0.5f : 0.3f;
    n.push_back(nd);
    return (int)n.size() - 1;
}
int World::link(int a, int b, float k, float brk, int kind) {
    float d = (n[a].p - n[b].p).len();
    Link L; L.a = a; L.b = b; L.minL = L.maxL = d; L.k = k; L.brk = brk; L.alive = true; L.kind = kind;
    l.push_back(L); return (int)l.size() - 1;
}
int World::limit(int a, int b, float minL, float maxL, int kind) {
    Link L; L.a = a; L.b = b; L.minL = minL; L.maxL = maxL; L.k = 1; L.brk = 0; L.alive = true; L.kind = kind;
    l.push_back(L); return (int)l.size() - 1;
}
void World::sleepBody(int body, bool s) {
    for (size_t i = 0; i < n.size(); i++) {
        Node& nd = n[i];
        if (nd.body != body) continue;
        if (s && !nd.asleep) { nd.savedIm = nd.im; nd.im = 0; nd.asleep = true; }
        else if (!s && nd.asleep) { nd.im = nd.savedIm; nd.asleep = false; nd.o = nd.p; }
    }
}

void World::integrate() {
    float d2 = dt * dt;
    float maxv = 1500.0f * dt;
    float drag = 1.0f - 0.12f * dt;
    for (size_t i = 0; i < n.size(); i++) {
        Node& nd = n[i];
        nd.ground = false;
        if (nd.wheel) {
            nd.spin += nd.drv * nd.accel * dt;
            if (nd.brake > 0) nd.spin -= nd.spin * clampf(nd.brake * 10.0f * dt, 0, 1);
            nd.spin = clampf(nd.spin, -nd.maxSpin, nd.maxSpin);
            nd.ang += nd.spin * dt;
        }
        if (nd.im <= 0) continue;
        V2 v = (nd.p - nd.o) * drag;
        float sp = v.len();
        if (sp > maxv) v = v * (maxv / sp);
        nd.o = nd.p;
        nd.p += v + V2(0, g * d2);
    }
}

void World::solveLinks(bool check) {
    for (size_t i = 0; i < l.size(); i++) {
        Link& L = l[i];
        if (!L.alive) continue;
        Node& A = n[L.a]; Node& B = n[L.b];
        V2 d = B.p - A.p;
        float len = d.len();
        if (len < 1e-5f) continue;
        if (check && L.brk > 0 && len > L.maxL + L.brk) { L.alive = false; broken.push_back((int)i); continue; }
        float tgt = clampf(len, L.minL, L.maxL);
        float diff = len - tgt;
        if (diff == 0) continue;
        float w = A.im + B.im;
        if (w <= 0) continue;
        V2 c = d * (diff / len * L.k / w);
        A.p += c * A.im; B.p -= c * B.im;
    }
}

void World::collideTerrain(Node& nd) {
    if (!lv) return;
    float R = nd.r;
    for (size_t pi = 0; pi < lv->polys.size(); pi++) {
        const Poly& P = lv->polys[pi];
        if (nd.p.x < P.minx - R - 2 || nd.p.x > P.maxx + R + 2 || nd.p.y < P.miny - R - 2 || nd.p.y > P.maxy + R + 2) continue;
        int cnt = (int)P.p.size();
        float best = 1e18f; V2 bq; bool inside = false;
        const V2 pp = nd.p;
        for (int i = 0, j = cnt - 1; i < cnt; j = i++) {
            const V2& a = P.p[j]; const V2& b = P.p[i];
            if ((a.y > pp.y) != (b.y > pp.y)) {
                float xi = a.x + (pp.y - a.y) * (b.x - a.x) / (b.y - a.y);
                if (pp.x < xi) inside = !inside;
            }
            float mnx = a.x < b.x ? a.x : b.x, mxx = a.x < b.x ? b.x : a.x;
            float mny = a.y < b.y ? a.y : b.y, mxy = a.y < b.y ? b.y : a.y;
            float dx = pp.x < mnx ? mnx - pp.x : (pp.x > mxx ? pp.x - mxx : 0);
            float dy = pp.y < mny ? mny - pp.y : (pp.y > mxy ? pp.y - mxy : 0);
            if (dx * dx + dy * dy >= best) continue;
            V2 ab = b - a;
            float t = clampf((pp - a).dot(ab) / (ab.dot(ab) + 1e-9f), 0, 1);
            V2 q = a + ab * t;
            V2 e = pp - q;
            float d2 = e.dot(e);
            if (d2 < best) { best = d2; bq = q; }
        }
        float d = sqrtf(best);
        V2 nrm, np;
        if (inside) {
            V2 dir = bq - pp;
            nrm = d > 1e-4f ? dir * (1.0f / d) : V2(0, -1);
            np = bq + nrm * R;
        } else if (d < R) {
            nrm = d > 1e-4f ? (pp - bq) * (1.0f / d) : V2(0, -1);
            np = bq + nrm * R;
        } else continue;
        V2 v = nd.p - nd.o;
        float vn = v.dot(nrm);
        V2 vt = v - nrm * vn;
        if (vn < 0) { float sp = -vn / dt; if (sp > nd.hit) nd.hit = sp; }
        float vn2 = vn < 0 ? -vn * 0.12f : vn;
        float vts = vt.len();
        if (nd.wheel) {
            V2 t(-nrm.y, nrm.x);
            float vtt = vt.dot(t);
            float slip = vtt - nd.spin * R * dt;
            float delta = -slip * nd.grip;
            vtt += delta;
            nd.spin += -delta / (R * dt) * nd.reac;
            if (nd.accel > 0) {
                /* la traccion empuja a todo el vehiculo y al jinete */
                V2 tdir = t * (delta * 0.85f);
                for (size_t q = 0; q < n.size(); q++) if (n[q].body == nd.body && &n[q] != &nd && n[q].im > 0) n[q].o -= tdir;
            }
            vt = t * vtt;
        } else {
            vt = vt * (1.0f - nd.mu);
            (void)vts;
        }
        nd.p = np;
        nd.o = np - (vt + nrm * vn2);
        nd.ground = true;
        nd.hit = nd.hit;
    }
}

void World::collidePairs() {
    size_t N = n.size();
    for (size_t i = 0; i < N; i++) {
        Node& a = n[i];
        for (size_t j = i + 1; j < N; j++) {
            Node& b = n[j];
            if (a.body == b.body) continue;
            float rr = a.r + b.r;
            float dx = b.p.x - a.p.x;
            if (dx > rr || dx < -rr) continue;
            float dy = b.p.y - a.p.y;
            float d2 = dx * dx + dy * dy;
            if (d2 >= rr * rr || d2 < 1e-8f) continue;
            float w = a.im + b.im;
            if (w <= 0) continue;
            float dist = sqrtf(d2);
            float pen = rr - dist;
            V2 nrm(dx / dist, dy / dist);
            a.p -= nrm * (pen * a.im / w);
            b.p += nrm * (pen * b.im / w);
            float rv = ((b.p - b.o) - (a.p - a.o)).dot(nrm);
            float sp = -rv / dt;
            if (sp > a.hit && a.kind != NK_OBJ) a.hit = sp * 0.5f;
            if (sp > b.hit && b.kind != NK_OBJ) b.hit = sp * 0.5f;
        }
    }
}

void World::step(float frameDt) {
    dt = frameDt / SUB;
    for (size_t i = 0; i < n.size(); i++) n[i].hit = 0;
    broken.clear();
    for (int s = 0; s < SUB; s++) {
        integrate();
        for (int it = 0; it < ITER; it++) {
            solveLinks(it == 0);
            for (size_t i = 0; i < n.size(); i++) if (n[i].im > 0) collideTerrain(n[i]);
            collidePairs();
        }
    }
}
