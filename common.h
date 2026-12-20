#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <vector>
#include <string>

typedef uint32_t u32;
typedef uint8_t u8;

#define SW 640
#define SH 360

struct V2 {
    float x, y;
    V2() : x(0), y(0) {}
    V2(float a, float b) : x(a), y(b) {}
    V2 operator+(const V2& o) const { return V2(x + o.x, y + o.y); }
    V2 operator-(const V2& o) const { return V2(x - o.x, y - o.y); }
    V2 operator*(float s) const { return V2(x * s, y * s); }
    V2& operator+=(const V2& o) { x += o.x; y += o.y; return *this; }
    V2& operator-=(const V2& o) { x -= o.x; y -= o.y; return *this; }
    float len() const { return sqrtf(x * x + y * y); }
    float dot(const V2& o) const { return x * o.x + y * o.y; }
    V2 norm() const { float l = len(); return l > 1e-6f ? V2(x / l, y / l) : V2(0, 0); }
    V2 perp() const { return V2(-y, x); }
};

static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float frand() { return rand() / (float)RAND_MAX; }
static inline float frange(float a, float b) { return a + (b - a) * frand(); }
static inline float minf(float a, float b) { return a < b ? a : b; }
static inline float maxf(float a, float b) { return a > b ? a : b; }

enum { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_X, B_O, B_SQ, B_TR, B_L1, B_R1, B_L2, B_R2, B_START, B_SELECT, B_L3, B_R3, B_COUNT };

struct Pad {
    bool b[B_COUNT];
    float lx, ly, rx, ry;
    bool on;
};

extern Pad padCur[4], padPrev[4];
static inline bool pDown(int p, int b) { return padCur[p].b[b]; }
static inline bool pHit(int p, int b) { return padCur[p].b[b] && !padPrev[p].b[b]; }
bool anyHit(int b);

/* ---- platform layer (PS3 or host) ---- */
bool plat_init();
void plat_present(const u32* fb);
void plat_poll(Pad* pads);
bool plat_running();
double plat_time();
const char* plat_dir();
void plat_audio_start(void (*mix)(float*, int));
void plat_shutdown();
void plat_mkdir(const char* path);

#define GAME_TITLE "W.o.b.b.l.y R.a.l.l.y"
#define GAME_AUTHOR "Lublack766"
#define DISCORD_URL "https://discord.gg/tD2DCQNJf"
