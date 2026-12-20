#pragma once
#include "common.h"
extern u32 fb[SW * SH];
u32 rgb(int r, int g, int b);
u32 mixc(u32 a, u32 b, float t);
void gClear(u32 c);
void gGradient(int y0, int y1, u32 top, u32 bot);
void gRect(int x, int y, int w, int h, u32 c);
void gRectA(int x, int y, int w, int h, u32 c, int a);
void gFrame(int x, int y, int w, int h, u32 c);
void gPixelA(int x, int y, u32 c, int a);
void gLine(float x0, float y0, float x1, float y1, u32 c, float th);
void gCircle(float cx, float cy, float r, u32 c);
void gCircleA(float cx, float cy, float r, u32 c, int a);
void gRing(float cx, float cy, float r, u32 c, float th);
void gPoly(const V2* p, int n, u32 c);
void gText(int x, int y, const char* s, u32 c, int sc = 1);
int gTextW(const char* s, int sc = 1);
void gTextC(int cx, int y, const char* s, u32 c, int sc = 1);
void gTextS(int x, int y, const char* s, u32 c, int sc = 1);
void gTextCS(int cx, int y, const char* s, u32 c, int sc = 1);
