#include "gfx.h"
#include <windows.h>
#include <d2d1.h>
#include <d2d1helper.h>
#include <dwrite.h>
#include <cmath>
#include <map>
#include <tuple>
Path& Path::quad(float cx, float cy, float x, float y) {
  Pt a = p.back();
  for (int i = 1; i <= 10; i++) { float t = i / 10.f, u = 1 - t; p.push_back({u * u * a.x + 2 * u * t * cx + t * t * x, u * u * a.y + 2 * u * t * cy + t * t * y}); }
  return *this;
}
namespace gfx {
using M = D2D1::Matrix3x2F;
float alpha = 1;
static ID2D1Factory* fac; static IDWriteFactory* dw; static ID2D1StrokeStyle *roundCap, *dashed;
static ID2D1RenderTarget* rt; static ID2D1SolidColorBrush* solid;
static std::map<Col, ID2D1RadialGradientBrush*> glows; static std::map<Col, ID2D1LinearGradientBrush*> fades;
struct TextBox { IDWriteTextLayout* l; float w, h, base; };
static std::map<std::tuple<std::wstring, float, bool, float>, TextBox> boxes;
static M cur; static std::vector<M> stack; static std::wstring font;
template <class T> static void drop(T*& p) { if (p) p->Release(); p = nullptr; }
static D2D1_COLOR_F col(Col c, float a = 1) { return {(c >> 16 & 255) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f, a}; }

ID2D1Factory* factory() {
  if (fac) return fac;
  D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory), nullptr, (void**)&fac);
  DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown**)&dw);
  D2D1_STROKE_STYLE_PROPERTIES s{D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND, 10, D2D1_DASH_STYLE_SOLID, 0};
  fac->CreateStrokeStyle(&s, nullptr, 0, &roundCap);
  s.startCap = s.endCap = s.dashCap = D2D1_CAP_STYLE_FLAT; s.dashStyle = D2D1_DASH_STYLE_DASH; fac->CreateStrokeStyle(&s, nullptr, 0, &dashed);
  IDWriteFontCollection* fc = nullptr; UINT32 i; BOOL has = FALSE; dw->GetSystemFontCollection(&fc, FALSE);
  if (fc) { fc->FindFamilyName(L"Bahnschrift", &i, &has); fc->Release(); }
  font = has ? L"Bahnschrift" : L"Segoe UI"; return fac;
}
void target(ID2D1RenderTarget* t) {
  drop(solid); for (auto& g : glows) drop(g.second); for (auto& g : fades) drop(g.second); glows.clear(); fades.clear();
  rt = t; if (rt) rt->CreateSolidColorBrush(col(0), D2D1::BrushProperties(), &solid);
}
static void apply() { rt->SetTransform(cur); }
void begin(float k) { rt->BeginDraw(); stack.clear(); cur = M::Scale(D2D1::SizeF(k, k)); apply(); alpha = 1; rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE); }
bool end() { return rt->EndDraw() != (HRESULT)D2DERR_RECREATE_TARGET; }
void push() { stack.push_back(cur); }
void pop() { cur = stack.back(); stack.pop_back(); apply(); }
void translate(float x, float y) { cur = M::Translation(x, y) * cur; apply(); }
void rotate(float r) { cur = M::Rotation(r * 57.29578f) * cur; apply(); }
void scale(float s) { cur = M::Scale(D2D1::SizeF(s, s)) * cur; apply(); }
static ID2D1Brush* ink(Col c, float a = 1) { solid->SetColor(col(c, clampf(a * alpha, 0, 1))); return solid; }
void rect(float x, float y, float w, float h, Col c, float a) { rt->FillRectangle(D2D1::RectF(x, y, x + w, y + h), ink(c, a)); }
void round(float x, float y, float w, float h, float r, Col c, float a) { rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r), ink(c, a)); }
void frame(float x, float y, float w, float h, float r, Col c, float wd, float a) { rt->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r), ink(c, a), wd); }
void ell(float x, float y, float rx, float ry, Col c, float rot) {
  if (rot != 0) { push(); translate(x, y); rotate(rot); rt->FillEllipse(D2D1::Ellipse({0, 0}, rx, ry), ink(c)); pop(); }
  else rt->FillEllipse(D2D1::Ellipse({x, y}, rx, ry), ink(c));
}
void ring(float x, float y, float rx, float ry, Col c, float w) { rt->DrawEllipse(D2D1::Ellipse({x, y}, rx, ry), ink(c), w); }
static ID2D1PathGeometry* shape(const Pt* p, size_t n, bool closed) {
  ID2D1PathGeometry* g = nullptr; ID2D1GeometrySink* s = nullptr;
  if (n < 2 || FAILED(fac->CreatePathGeometry(&g))) return nullptr;
  g->Open(&s); s->SetFillMode(D2D1_FILL_MODE_WINDING);
  s->BeginFigure({p[0].x, p[0].y}, closed ? D2D1_FIGURE_BEGIN_FILLED : D2D1_FIGURE_BEGIN_HOLLOW);
  for (size_t i = 1; i < n; i++) s->AddLine({p[i].x, p[i].y});
  s->EndFigure(closed ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN); s->Close(); s->Release(); return g;
}
static void stroke(Col c, float w, const Pt* p, size_t n, bool dash) {
  auto st = dash ? dashed : roundCap;
  if (n == 2) rt->DrawLine({p[0].x, p[0].y}, {p[1].x, p[1].y}, ink(c), w, st);
  else if (auto g = shape(p, n, false)) { rt->DrawGeometry(g, ink(c), w, st); g->Release(); }
}
void line(Col c, float w, std::initializer_list<Pt> p, bool dash) { stroke(c, w, p.begin(), p.size(), dash); }
void arc(float x, float y, float r, float a0, float a1, Col c, float w) { Pt p[17]; for (int i = 0; i < 17; i++) { float a = a0 + (a1 - a0) * i / 16; p[i] = {x + std::cos(a) * r, y + std::sin(a) * r}; } stroke(c, w, p, 17, false); }
void fill(const std::vector<Pt>& p, Col c) { if (auto g = shape(p.data(), p.size(), true)) { rt->FillGeometry(g, ink(c)); g->Release(); } }
void star(float x, float y, float r, Col c, float rot) { std::vector<Pt> p; for (int i = 0; i < 10; i++) { float q = rot - TAU / 4 + i * TAU / 10, s = i % 2 ? r * .46f : r; p.push_back({x + std::cos(q) * s, y + std::sin(q) * s}); } fill(p, c); }
static ID2D1GradientStopCollection* stops(Col a, float aa, Col b, float ba) { D2D1_GRADIENT_STOP s[2] = {{0, col(a, aa)}, {1, col(b, ba)}}; ID2D1GradientStopCollection* c = nullptr; rt->CreateGradientStopCollection(s, 2, D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, &c); return c; }
void glow(float x, float y, float r, Col c, float a) {
  auto& b = glows[c];
  if (!b) { auto s = stops(c, 1, c, 0); rt->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties({0, 0}, {0, 0}, 1, 1), s, &b); if (s) s->Release(); if (!b) return; }
  b->SetCenter({x, y}); b->SetRadiusX(r); b->SetRadiusY(r); b->SetOpacity(clampf(a * alpha, 0, 1)); rt->FillEllipse(D2D1::Ellipse({x, y}, r, r), b);
}
void vertical(float x, float y, float w, float h, Col t, Col bt) {
  ID2D1LinearGradientBrush* b = nullptr; auto s = stops(t, 1, bt, 1); rt->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({0, y}, {0, y + h}), s, &b);
  if (b) { rt->FillRectangle(D2D1::RectF(x, y, x + w, y + h), b); b->Release(); } if (s) s->Release();
}
void fade(float x, float y, float w, float h, float x0, float x1, Col c) {
  auto& b = fades[c];
  if (!b) { auto s = stops(c, 0, c, .94f); rt->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({0, 0}, {1, 0}), s, &b); if (s) s->Release(); if (!b) return; }
  b->SetStartPoint({x0, 0}); b->SetEndPoint({x1, 0}); b->SetOpacity(clampf(alpha, 0, 1)); rt->FillRectangle(D2D1::RectF(x, y, x + w, y + h), b);
}
static TextBox& box(const std::wstring& s, float size, bool bold, float w) {
  factory(); if (boxes.size() > 500) { for (auto& b : boxes) drop(b.second.l); boxes.clear(); }
  auto [it, fresh] = boxes.try_emplace({s, size, bold, w}); TextBox& b = it->second; if (!fresh) return b;
  IDWriteTextFormat* f = nullptr;
  dw->CreateTextFormat(font.c_str(), nullptr, bold ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size, L"ru-ru", &f);
  if (w <= 0) f->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
  dw->CreateTextLayout(s.c_str(), (UINT32)s.size(), f, w > 0 ? w : 4000, 2000, &b.l); f->Release();
  DWRITE_TEXT_METRICS m{}; b.l->GetMetrics(&m); b.w = m.widthIncludingTrailingWhitespace; b.h = m.height;
  DWRITE_LINE_METRICS lm[32]{}; UINT32 n = 0; b.l->GetLineMetrics(lm, 32, &n); b.base = lm[0].baseline; return b;
}
static void put(IDWriteTextLayout* l, float x, float y, Col c, float a = 1) { rt->DrawTextLayout({x, y}, l, ink(c, a), (D2D1_DRAW_TEXT_OPTIONS)4 /* цветные значки */); }
void text(const std::wstring& s, float x, float base, float size, Col c, Align al, bool bold, bool outline) {
  if (s.empty()) return;
  TextBox& b = box(s, size, bold, 0); x -= al == Center ? b.w / 2 : al == Right ? b.w : 0; float y = base - b.base;
  if (outline) for (int i = 0; i < 8; i++) put(b.l, x + std::cos(i * TAU / 8) * 2.2f, y + std::sin(i * TAU / 8) * 2.2f, 0x14182f, .75f);
  put(b.l, x, y, c);
}
float width(const std::wstring& s, float size, bool bold) { return s.empty() ? 0 : box(s, size, bold, 0).w; }
float para(const std::wstring& s, float x, float top, float w, float size, Col c, bool draw) { if (s.empty()) return 0; TextBox& b = box(s, size, false, w); if (draw) put(b.l, x, top, c); return b.h; }
}
