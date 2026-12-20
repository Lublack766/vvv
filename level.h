#pragma once
#include "common.h"
enum { O_SPAWN, O_FINISH, O_SPIKE, O_SAW, O_MINE, O_BOOST, O_SPRING, O_CRATE, O_BOULDER, O_CHECK, O_TOKEN, O_COUNT };
extern const char* objName[O_COUNT];
struct Obj { int t; float x, y, a, s; };
struct Poly {
    std::vector<V2> p;
    float minx, miny, maxx, maxy;
    void calc();
};
struct Level {
    std::string name;
    int theme;
    std::vector<Poly> polys;
    std::vector<Obj> objs;
    float killY;
    Level() : theme(0), killY(3000) {}
    void finalize();
};
bool pointInPoly(const Poly& P, V2 p);
bool insideSolid(const Level& L, V2 p);
bool saveLevel(const Level& L, const char* path);
bool loadLevel(Level& L, const char* path);
Level makeTemplate();
extern std::vector<Level> builtin;
void buildLevels();
int themeMusic(int theme);
