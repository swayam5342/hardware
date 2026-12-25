#pragma once
#include "cube.h"
extern char cubeText[64];
int effectCount();
const char *effectName(int i);
void runEffect(int i, float t, bool first);   // draws one frame into cube.v
