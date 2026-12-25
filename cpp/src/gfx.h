// Тонкая обёртка над Direct2D: рисование в логических координатах игры.
#pragma once
#include <initializer_list>
#include <string>
#include <vector>
#include "game.h"
struct ID2D1RenderTarget; struct ID2D1Factory;
struct Pt { float x, y; };
enum Align { Left, Center, Right };
// Контур из прямых и кривых; кривые сразу разбиваются на отрезки
struct Path {
  std::vector<Pt> p;
  Path& to(float x, float y) { p.push_back({x, y}); return *this; }
  Path& quad(float cx, float cy, float x, float y);
};
namespace gfx {
ID2D1Factory* factory();
void target(ID2D1RenderTarget* t);  // сменить поверхность (nullptr — освободить кисти)
void begin(float scale);
bool end();                          // false — видеокарта потеряна, поверхность нужно создать заново
void push(); void pop();
void translate(float x, float y); void rotate(float rad); void scale(float s);
extern float alpha;
void rect(float x, float y, float w, float h, Col c, float a = 1);
void round(float x, float y, float w, float h, float r, Col c, float a = 1);
void frame(float x, float y, float w, float h, float r, Col c, float width, float a = 1);
void ell(float x, float y, float rx, float ry, Col c, float rot = 0);
void ring(float x, float y, float rx, float ry, Col c, float width);
void line(Col c, float width, std::initializer_list<Pt> p, bool dash = false);
void arc(float x, float y, float r, float a0, float a1, Col c, float width);
void fill(const std::vector<Pt>& p, Col c);
void star(float x, float y, float r, Col c, float rot = 0);
void glow(float x, float y, float r, Col c, float a);
void vertical(float x, float y, float w, float h, Col top, Col bottom);
void fade(float x, float y, float w, float h, float x0, float x1, Col c);  // прозрачно в x0, плотно в x1
void text(const std::wstring& s, float x, float base, float size, Col c, Align al = Left, bool bold = true, bool outline = false);
float width(const std::wstring& s, float size, bool bold = true);
float para(const std::wstring& s, float x, float top, float w, float size, Col c, bool draw = true);  // с переносами, возвращает высоту
}
