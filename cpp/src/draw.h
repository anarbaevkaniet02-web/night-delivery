#pragma once
#include "game.h"
void drawScene();                       // город, сани, враги, надписи
void drawSled(const Skin& c, float vy);  // для витрины магазина рисуем отдельно
void drawDeer(float x, float y, float phase, bool nose, const Skin& c);
