#pragma once
#include "common.h"
#include "level.h"
#include "physics.h"

extern bool gBlood;
#define NVEH 4
extern const char* vehName[NVEH];
extern const char* vehDesc[NVEH];

struct Bone { int a, b, li; u32 col; float th; int layer; };
struct Player {
    int pad, veh, col, idx;
    int w[2], nw;
    int seat, back, front, handle;
    int head, chest, hip, eA, hA, eB, hB, kA, fA, kB, fB;
    std::vector<int> nodes;
    std::vector<V2> local;
    std::vector<Link> backup;
    int l0, l1;
    std::vector<Bone> bones;
    bool alive, ejected, finished, hadAnySever;
    float deadT, finishT, hopCD, springCD, boostCD, sndCD;
    int tokens, place, cp;
    V2 respawn;
    float hopHold;
};
struct HZ { Obj o; bool active; int body; int n0; float anim; float cd; };
struct Particle { V2 p, v; float life, max, sz; u32 col; int kind; };

struct Game {
    Level lv;
    World w;
    Player pl[4];
    int np;
    std::vector<HZ> hz;
    std::vector<Particle> parts;
    std::vector<V2> stains;
    int stainHead;
    float time, countdown, endT, shake, zoom;
    V2 cam;
    int state;        /* 0 cuenta atras, 1 jugando, 2 espera fin, 3 terminado */
    bool test, attract, hideHud;
    int tokensTotal, winner, finishedCount;
    float attractT;

    void init(const Level& L, int np, const int* veh, const int* pads, bool attract = false);
    void update(float dt);
    void draw();
    void respawnPlayer(int i);
    void restartLevel();
private:
    int vehSel[4], padSel[4];
    void spawnPlayer(int pi, int veh, int pad, V2 ground);
    void placePlayer(Player& P, V2 org);
    void killPlayer(Player& P, V2 where, bool blood);
    void severNode(Player& P, int node);
    void explode(V2 pos);
    void blood(V2 p, V2 v, int count);
    void addPart(int kind, V2 p, V2 v, float life, float sz, u32 col);
    void control(Player& P, const Pad& pd, const Pad& prev);
    void hazards(Player& P);
};

/* render helpers shared with the editor */
void drawBackground(int theme, V2 cam, float zoom, float t);
void drawTerrain(const Level& L, V2 cam, float zoom);
void drawObjStatic(const Obj& o, V2 cam, float zoom, float t, bool dynamicToo);
void drawStar(float x, float y, float r, u32 c);
