#pragma once
#include "game.h"
#include <string>
enum ButtonId { B_NONE, B_START, B_SHOP, B_SONG, B_MENU, B_QUIT, B_AGAIN, B_CONTINUE, B_NEXTSONG, B_PICKFILE, B_LISTEN, B_DROPSONG, B_FLYON, B_MUTE, B_PAUSE, B_ITEM = 20, B_PERK = 30, B_BUYITEM = 40, B_SLED = 50, B_DEER = 60 };
extern float mouseX, mouseY; extern std::wstring songNote;
void drawUi();
int hitButton(float x, float y);  // какая кнопка под курсором
void moveFocus(int dir);
int focusedButton();
