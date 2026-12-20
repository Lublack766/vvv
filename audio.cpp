#include "audio.h"

#define SR 48000.0f
static float gMusicVol = 0.6f, gSfxVol = 0.8f;

struct Voice { bool on; int wave; float ph, f0, f1, t, dur, vol, noise, lp, delay; };
static Voice vs[28];
static unsigned rng = 12345u;
static float nz() { rng = rng * 1664525u + 1013904223u; return ((rng >> 8) & 0xFFFF) / 32768.0f - 1.0f; }

static void addv(int wave, float f0, float f1, float dur, float vol, float noise, float delay) {
    int slot = -1;
    for (int i = 0; i < 28; i++) if (!vs[i].on) { slot = i; break; }
    if (slot < 0) { float best = 1e9f; for (int i = 0; i < 28; i++) if (vs[i].dur - vs[i].t < best) { best = vs[i].dur - vs[i].t; slot = i; } }
    Voice& v = vs[slot];
    v.wave = wave; v.f0 = f0; v.f1 = f1; v.dur = dur; v.vol = vol * gSfxVol; v.noise = noise; v.ph = 0; v.t = 0; v.lp = 0; v.delay = delay; v.on = true;
}
/* waves: 0 square, 1 saw, 2 sine, 3 noise only */
void sfx(int id, float vol) {
    switch (id) {
    case S_CLICK: addv(0, 900, 1100, 0.05f, 0.25f * vol, 0, 0); break;
    case S_SELECT: addv(0, 520, 880, 0.10f, 0.3f * vol, 0, 0); addv(0, 880, 1320, 0.12f, 0.25f * vol, 0, 0.07f); break;
    case S_BACK: addv(0, 700, 400, 0.12f, 0.3f * vol, 0, 0); break;
    case S_HIT: addv(3, 200, 100, 0.07f + 0.05f * vol, 0.35f * vol, 1, 0); addv(2, 130, 60, 0.10f, 0.35f * vol, 0, 0); break;
    case S_BONE: addv(3, 900, 300, 0.10f, 0.6f * vol, 1, 0); addv(0, 180, 60, 0.08f, 0.25f * vol, 0, 0); break;
    case S_SPLAT: addv(3, 500, 150, 0.22f, 0.55f * vol, 1, 0); addv(2, 150, 40, 0.20f, 0.5f * vol, 0, 0); break;
    case S_BOOST: addv(1, 180, 900, 0.40f, 0.30f * vol, 0.1f, 0); break;
    case S_COIN: addv(0, 988, 988, 0.07f, 0.28f * vol, 0, 0); addv(0, 1319, 1319, 0.16f, 0.28f * vol, 0, 0.07f); break;
    case S_EXPLODE: addv(3, 900, 60, 0.9f, 0.9f * vol, 1, 0); addv(2, 90, 25, 0.8f, 0.9f * vol, 0, 0); addv(3, 300, 40, 0.5f, 0.5f * vol, 1, 0.08f); break;
    case S_SAW: addv(1, 420, 520, 0.12f, 0.35f * vol, 0.5f, 0); addv(3, 800, 800, 0.15f, 0.4f * vol, 1, 0); break;
    case S_SPRING: addv(2, 180, 1000, 0.22f, 0.5f * vol, 0, 0); addv(0, 300, 1200, 0.12f, 0.15f * vol, 0, 0); break;
    case S_CHECK: addv(0, 659, 659, 0.09f, 0.28f * vol, 0, 0); addv(0, 880, 880, 0.09f, 0.28f * vol, 0, 0.09f); addv(0, 1175, 1175, 0.2f, 0.28f * vol, 0, 0.18f); break;
    case S_WIN: {
        float n[6] = { 523, 659, 784, 1047, 784, 1047 };
        for (int i = 0; i < 6; i++) addv(0, n[i], n[i], i == 5 ? 0.5f : 0.12f, 0.3f * vol, 0, i * 0.11f);
        break; }
    case S_DIE: addv(2, 440, 50, 0.7f, 0.5f * vol, 0, 0); addv(3, 600, 100, 0.3f, 0.4f * vol, 1, 0); break;
    case S_HOP: addv(2, 250, 600, 0.14f, 0.4f * vol, 0, 0); break;
    case S_EJECT: addv(1, 150, 700, 0.18f, 0.35f * vol, 0.2f, 0); addv(3, 500, 200, 0.12f, 0.3f * vol, 1, 0); break;
    case S_COUNT3: addv(0, 440, 440, 0.15f, 0.3f * vol, 0, 0); break;
    case S_GO: addv(0, 880, 880, 0.4f, 0.32f * vol, 0, 0); addv(0, 1320, 1320, 0.4f, 0.2f * vol, 0, 0); break;
    case S_PLACE: addv(0, 600, 750, 0.06f, 0.25f * vol, 0, 0); break;
    case S_CRATE: addv(3, 400, 200, 0.08f, 0.4f * vol, 1, 0); addv(2, 110, 70, 0.08f, 0.3f * vol, 0, 0); break;
    case S_SPIKE: addv(3, 700, 200, 0.12f, 0.5f * vol, 1, 0); addv(1, 260, 90, 0.15f, 0.3f * vol, 0, 0); break;
    }
}

struct Eng { float f, v, ph, tf, tv, ph2; };
static Eng eng[4];
void audioEngine(int p, float rpm, float vol) {
    if (p < 0 || p > 3) return;
    eng[p].tf = 55.0f + rpm * 150.0f;
    eng[p].tv = vol * 0.11f;
}

/* ---------------- music ---------------- */
struct Track { int bpm; int root[4]; unsigned seed; int minor; int bassStyle; };
static const Track TR[7] = {
    { 112, { 57, 53, 48, 55 }, 11, 1, 0 },   /* menu */
    { 124, { 60, 67, 57, 65 }, 23, 0, 1 },   /* grass */
    { 132, { 57, 55, 53, 52 }, 37, 1, 2 },   /* desert */
    { 118, { 52, 48, 50, 47 }, 41, 1, 0 },   /* cave */
    { 128, { 62, 59, 55, 57 }, 53, 0, 1 },   /* snow */
    { 140, { 45, 45, 48, 43 }, 67, 1, 2 },   /* factory */
    { 150, { 50, 46, 48, 45 }, 79, 1, 2 }    /* hell */
};
static int curTrack = -1;
static double sampleCount = 0;
static int lastStep = -1;
static float kickE, kickP, snE, hatE, bassF, bassE, bassP, leadF, leadE, leadP, arpF, arpE, arpP, lastN;
static float noteHz(int m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
static unsigned hash3(unsigned a, unsigned b, unsigned c) { unsigned h = a * 374761393u + b * 668265263u + c * 2147483647u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }

void audioPlayMusic(int t) {
    if (t == curTrack) return;
    curTrack = t; sampleCount = 0; lastStep = -1;
    kickE = snE = hatE = bassE = leadE = arpE = 0;
}
void audioSetVolumes(float m, float s) { gMusicVol = m; gSfxVol = s; }
void audioInitSynth() { memset(vs, 0, sizeof(vs)); memset(eng, 0, sizeof(eng)); }

static void musicStep(int step) {
    const Track& T = TR[curTrack];
    int bar = (step / 16) % 8, s = step % 16;
    int chord = (bar / 2) % 4; if (bar >= 4) chord = (bar + 1) % 4;
    int root = T.root[chord];
    /* drums */
    if (s % 4 == 0) { kickE = 1; kickP = 0; }
    if (s == 4 || s == 12) snE = 1;
    if (s % 2 == 0 || T.bassStyle == 2) hatE = 0.6f;
    if (T.bassStyle == 2 && s % 4 == 2) { kickE = 0.7f; kickP = 0; }
    /* bass */
    bool bassOn = (T.bassStyle == 0) ? (s % 4 == 0 || s == 10) : (s % 2 == 0);
    if (bassOn) { int m = root - 12 + ((s == 6 || s == 14) ? 7 : 0); if (T.bassStyle == 2 && s % 4 == 2) m += 12; bassF = noteHz(m); bassE = 1; }
    /* lead */
    unsigned h = hash3(T.seed, bar, s);
    static const int penta[2][8] = { { 0, 3, 5, 7, 10, 12, 15, 19 }, { 0, 2, 4, 7, 9, 12, 14, 16 } };
    bool play = (s % 4 == 0) ? (h % 100 < 80) : (s % 2 == 0 ? (h % 100 < 55) : (h % 100 < 25));
    if (play) { int idx = (h >> 8) % 8; leadF = noteHz(root + 12 + penta[T.minor ? 0 : 1][idx]); leadE = 1; }
    /* arp */
    static const int tri[2][4] = { { 0, 3, 7, 12 }, { 0, 4, 7, 12 } };
    if (s % 2 == 1 || T.bassStyle == 1) { arpF = noteHz(root + 12 + tri[T.minor ? 0 : 1][(s / 2) % 4]); arpE = 0.8f; }
}

static float musicSample() {
    if (curTrack < 0) return 0;
    const Track& T = TR[curTrack];
    double spStep = SR * 60.0 / T.bpm / 4.0;
    int step = (int)(sampleCount / spStep);
    if (step != lastStep) { lastStep = step; musicStep(step); }
    sampleCount += 1.0;
    float o = 0;
    /* kick */
    if (kickE > 0.001f) { kickP += (45.0f + 110.0f * kickE * kickE) / SR; if (kickP > 1) kickP -= 1; o += sinf(kickP * 6.2831853f) * kickE * 0.8f; kickE *= 0.99935f; kickE -= 0.00012f; if (kickE < 0) kickE = 0; }
    float n = nz();
    if (snE > 0.001f) { o += n * snE * 0.38f + sinf(sampleCount * 0.03f) * snE * 0.15f; snE *= 0.9991f; snE -= 0.0001f; if (snE < 0) snE = 0; }
    if (hatE > 0.001f) { float hp = n - lastN; o += hp * hatE * 0.16f; hatE *= 0.9965f; }
    lastN = n;
    if (bassE > 0.001f) { bassP += bassF / SR; if (bassP > 1) bassP -= 1; float sq = bassP < 0.5f ? 1.0f : -1.0f; o += (sq * 0.5f + sinf(bassP * 6.2831853f) * 0.5f) * bassE * 0.32f; bassE *= 0.99988f; bassE -= 0.00003f; if (bassE < 0) bassE = 0; }
    if (leadE > 0.001f) { leadP += leadF / SR; if (leadP > 1) leadP -= 1; float pl = leadP < 0.25f ? 1.0f : -1.0f; o += pl * leadE * 0.14f; leadE *= 0.99982f; leadE -= 0.00004f; if (leadE < 0) leadE = 0; }
    if (arpE > 0.001f) { arpP += arpF / SR; if (arpP > 1) arpP -= 1; float tw = arpP < 0.5f ? (arpP * 4 - 1) : (3 - arpP * 4); o += tw * arpE * 0.10f; arpE *= 0.9992f; arpE -= 0.00005f; if (arpE < 0) arpE = 0; }
    return o * gMusicVol;
}

void audioMix(float* out, int frames) {
    for (int i = 0; i < frames; i++) {
        float m = musicSample();
        float s = 0;
        for (int k = 0; k < 28; k++) {
            Voice& v = vs[k];
            if (!v.on) continue;
            if (v.delay > 0) { v.delay -= 1.0f / SR; continue; }
            float u = v.t / v.dur;
            if (u >= 1.0f) { v.on = false; continue; }
            float f = v.f0 + (v.f1 - v.f0) * u;
            v.ph += f / SR; if (v.ph > 1) v.ph -= 1;
            float w;
            switch (v.wave) {
            case 0: w = v.ph < 0.5f ? 1.0f : -1.0f; break;
            case 1: w = v.ph * 2 - 1; break;
            case 2: w = sinf(v.ph * 6.2831853f); break;
            default: w = 0; break;
            }
            float nn = nz();
            v.lp += (nn - v.lp) * clampf(f / 6000.0f, 0.02f, 1.0f);
            float sig = w * (1 - v.noise) + v.lp * v.noise * 1.6f;
            float env = (1 - u); env *= env; if (u < 0.02f) env *= u / 0.02f;
            s += sig * env * v.vol;
            v.t += 1.0f / SR;
        }
        for (int p = 0; p < 4; p++) {
            Eng& e = eng[p];
            e.f += (e.tf - e.f) * 0.0008f; e.v += (e.tv - e.v) * 0.002f;
            if (e.v > 0.0005f) {
                e.ph += e.f / SR; if (e.ph > 1) e.ph -= 1;
                e.ph2 += e.f * 1.5f / SR; if (e.ph2 > 1) e.ph2 -= 1;
                s += ((e.ph * 2 - 1) * 0.6f + (e.ph2 < 0.5f ? 0.4f : -0.4f)) * e.v * gSfxVol;
            }
        }
        float x = m + s;
        x = x / (1.0f + fabsf(x));         /* soft clip */
        out[i * 2] = x; out[i * 2 + 1] = x;
    }
}
