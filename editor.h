#pragma once
#include "common.h"
#include "level.h"
void editorOpen(const Level* L, int slot);
void editorUpdate(float dt);
void editorDraw();
int editorStatus(Level& outLevel);   /* 0 seguir, 1 salir, 2 probar (outLevel lleno) */
void editorReturnFromTest();
int editorSlot();
const char* mapPath(int slot, char* buf, int n);
