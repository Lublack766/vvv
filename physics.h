#pragma once
#include "common.h"
#include "level.h"
enum { NK_VEH, NK_HEAD, NK_CHEST, NK_HIP, NK_LIMB, NK_OBJ };
enum { LK_RIGID, LK_BONE, LK_NECK, LK_SPINE, LK_ATTACH };
struct Node {
    V2 p, o;
    float r, im;
    int body, kind;
    bool wheel;
    float ang, spin, grip, mu, drv, accel, maxSpin, brake, hit, reac;
    bool ground, asleep;
    float savedIm;
    Node() : r(1), im(1), body(0), kind(0), wheel(false), ang(0), spin(0), grip(0.3f), mu(0.3f), drv(0), accel(0), maxSpin(0), brake(0), hit(0), reac(0.16f), ground(false), asleep(false), savedIm(0) {}
};
struct Link { int a, b; float minL, maxL, k, brk; bool alive; int kind; };
struct World {
    std::vector<Node> n;
    std::vector<Link> l;
    const Level* lv;
    float g, dt;
    std::vector<int> broken;
    World() : lv(0), g(950.0f), dt(1.0f / 120.0f) {}
    int add(V2 p, float r, float mass, int body, int kind);
    int link(int a, int b, float k = 1, float brk = 0, int kind = LK_RIGID);
    int limit(int a, int b, float minL, float maxL, int kind = LK_BONE);
    void kick(int i, V2 v) { n[i].o -= v * dt; }
    void sleepBody(int body, bool s);
    void step(float frameDt);
private:
    void integrate();
    void solveLinks(bool check);
    void collideTerrain(Node& nd);
    void collidePairs();
};
