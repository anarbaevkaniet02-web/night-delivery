#include "draw.h"
#include "gfx.h"
#include <algorithm>
#include <cmath>
using namespace gfx;
using std::sin; using std::cos;
struct Flake { float x, y, z, p; };
static std::vector<Flake> snow, stars;
static void seed() { for (int i = 0; i < 110; i++) snow.push_back({rnd(0, 1), rnd(0, 1), rnd(.3f, 1), rnd(0, TAU)}); for (int i = 0; i < 90; i++) stars.push_back({rnd(0, 1), rnd(0, .65f), rnd(.5f, 1.7f), rnd(0, TAU)}); }
static float frac(float v) { return v - std::floor(v); }
static float wrap(float v, float m) { v = std::fmod(v, m); return v < 0 ? v + m : v; }
static Col blend(Col a, Col b, float t) { Col o = 0; for (int s = 0; s < 24; s += 8) o |= (Col)mix((float)(a >> s & 255), (float)(b >> s & 255), t) << s; return o; }

static void backdrop(float t, float cam) {
  static const struct { float t; Col a, b; } SKY[] = {{0, 0x1e1b42, 0x8e5270}, {.22f, 0x0f122e, 0x363a6e}, {.72f, 0x111838, 0x3a4c7e}, {1, 0x425492, 0xf6a680}};
  int i = 0; while (i < 2 && t > SKY[i + 1].t) i++;
  float k = clampf((t - SKY[i].t) / (SKY[i + 1].t - SKY[i].t), 0, 1);
  vertical(-20, -20, W + 40, H + 40, blend(SKY[i].a, SKY[i + 1].a, k), blend(SKY[i].b, SKY[i + 1].b, k));
  float dark = clampf(std::min(t * 5 + .3f, (1 - t) * 4), 0, 1);
  for (auto& s : stars) { alpha = dark * (.55f + .45f * sin(clockT * 1.6f + s.p)); ell(s.x * W, s.y * H, s.z, s.z, 0xffffff); }
  for (int q = 0; q < 2; q++) {  // северное сияние
    alpha = dark * .13f; std::vector<Pt> p;
    for (float x = -30; x <= W + 30; x += 30) p.push_back({x, H * (.2f + q * .08f) + sin(x * .006f + clockT * .25f + q * 2) * 34});
    for (float x = W + 30; x >= -30; x -= 30) p.push_back({x, H * (.36f + q * .06f) + sin(x * .008f + clockT * .2f + q) * 24});
    fill(p, q ? 0x7ad8c4 : 0xa98af0);
  }
  alpha = 1; float mx = W * (.9f - t * .3f), my = H * (.24f + std::abs(t - .5f) * .3f);
  glow(mx, my, 120, 0xfff3cf, .27f); ell(mx, my, 34, 34, 0xfbf1d3); ell(mx - 9, my - 6, 7, 6, 0xe8dcb8); ell(mx + 11, my + 9, 5, 4, 0xe8dcb8);
  std::vector<Pt> hill{{0, H}}; for (float x = 0; x <= W + 24; x += 24) { float u = x + cam * .07f; hill.push_back({x, H * .69f - sin(u * .006f) * 38 - sin(u * .017f) * 14}); } hill.push_back({W + 24, H});
  alpha = .67f; fill(hill, 0x252a55); alpha = 1;
  const float step = 62, off = cam * .28f; const int i0 = (int)std::floor(off / step);
  for (int n = i0; n < i0 + W / step + 2; n++) {
    float r = frac((float)std::abs(sin(n * 127.1) * 43758.5)), h = H * (.16f + r * .18f), x = n * step - off; rect(x, H - h, step - 5, h, 0x1d2247);
    if (r > .45f) fill({{x - 3, H - h}, {x + step / 2 - 2, H - h - 24}, {x + step - 2, H - h}}, 0x1d2247);
    for (int q = 0; q < 4; q++) if (frac(r * 97 * (q + 1)) > .5f) rect(x + 10 + (q % 2) * 24, H - h + 14 + (q >> 1) * 26, 7, 10, 0xffc870, .33f);
  }
}
static void drawHouse(const House& o) {
  const float x = o.x - S.cam, y = H - o.h, cx = o.ch.x - S.cam, cy = H - o.ch.top; const Chimney& c = o.ch; const Col white = 0xf3f0e6;
  if (x > W + 20 || x + o.w < -20) return;
  rect(cx - c.w / 2 + 3, cy, c.w - 6, c.top - o.h + 4, 0x7a4650); for (int i = 0; i < 3; i++) rect(cx - c.w / 2 + 3 + (i % 2) * 14, cy + 12 + i * 9, 13, 2, 0x5f3541);
  rect(cx - c.w / 2, cy, c.w, 8, 0x8d5560); round(cx - c.w / 2 - 2, cy - 5, c.w + 4, 7, 3.5f, white); rect(x, y, o.w, o.h, o.wall);
  if (o.gable) { fill({{x, y + 1}, {x + o.w / 2, y - o.rise}, {x + o.w, y + 1}}, o.wall); line(white, 11, {{x - 4, y + 2}, {x + o.w / 2, y - o.rise}, {x + o.w + 4, y + 2}}); }
  else { round(x - 5, y - 6, o.w + 10, 13, 6, white); for (int i = 14; i < o.w - 10; i += 31) ell(x + i, y + 6, 8, 5.f + i * 7 % 6, white); }
  for (auto& w : o.panes) {
    bool on = w.on || c.done > 0; float a = x + w.x, b = y + w.y; rect(a, b, 17, 23, on ? w.hue : 0x1c2145);
    rect(a + 7.5f, b, 2, 23, o.wall); rect(a, b + 10, 17, 2, o.wall); rect(a - 2, b + 23, 21, 3, white);
  }
  if (c.want && !(c.done > 0)) {
    Col q = c.gold ? 0xffc45e : 0x8ff0b4; float b = sin(clockT * 6) * 4; glow(cx, cy - 4, 46, q, .4f);
    fill({{cx - 11, cy - 34 + b}, {cx + 11, cy - 34 + b}, {cx, cy - 18 + b}}, q); if (c.gold) star(cx, cy - 46 + b, 9, q);
  } else if (!c.want) for (int i = 0; i < 3; i++) {  // занятая труба дымит
    float k = frac(clockT * .4f + i / 3.f + o.w); alpha = .28f * (1 - k); ell(cx + sin(k * 5 + i) * 7 - k * 12, cy - 8 - k * 46, 6 + k * 11, 6 + k * 9, 0xc9cde6); alpha = 1;
  }
}
static void drawGift(float x, float y, float a, Col c, float s = 9) {
  push(); translate(x, y); rotate(a); rect(-s, -s, s * 2, s * 2, c); rect(-2, -s, 4, s * 2, 0xffe9a8); rect(-s, -2, s * 2, 4, 0xffe9a8);
  ell(-4, -s - 2, 4, 3, 0xffe9a8, .5f); ell(4, -s - 2, 4, 3, 0xffe9a8, -.5f); pop();
}
static void crown(float x, float y, float k) {
  std::vector<Pt> p; for (Pt q : {Pt{-7, 4}, {-8, -5}, {-3.5f, -1}, {0, -8}, {3.5f, -1}, {8, -5}, {7, 4}}) p.push_back({x + q.x * k, y + q.y * k});
  fill(p, 0xffd75e); ell(x, y + 1.5f * k, 1.5f * k, 1.5f * k, 0xe2483d);
}
void drawDeer(float x, float y, float ph, bool nose, const Skin& c) {
  push(); translate(x, y); float s = sin(ph) * 8, k = cos(ph) * 7;
  line(c.c, 3.4f, {{-9, 4}, {-12 - s, 17}}); line(c.c, 3.4f, {{8, 4}, {12 + k, 16}}); line(c.b, 3.6f, {{-11, 3}, {-12 + s, 18}}); line(c.b, 3.6f, {{10, 3}, {13 - k, 17}});
  ell(0, 0, 16, 8.5f, c.a); ell(-16, -3, 4, 3, 0xf0e3cd, -.5f); line(c.a, 8, {{11, -3}, {18, -14}}); ell(22, -17, 8, 5.4f, c.a, .25f); ell(14, -20, 4.5f, 2.2f, c.b, -.5f);
  line(c.d, 2.2f, {{18, -21}, {14, -32}, {8, -36}}); line(c.d, 2.2f, {{15, -29}, {20, -36}}); line(c.d, 2, {{20, -21}, {21, -30}, {26, -35}});
  ell(23, -18.5f, 1.3f, 1.5f, 0x1b1420); line(0xe2483d, 3, {{10, -8}, {17, -4}}); if (c.vip) crown(19, -25, .8f);
  if (nose) { glow(30, -15, 20, 0xff5a4a, .69f); ell(29.5f, -15, 3, 3, 0xff5a4a); } else ell(29.5f, -15, 2, 2, 0x3a2420);
  pop();
}
void drawSled(const Skin& c, float vy) {
  const float hx = -15 - vy * .008f, hy = -42 - vy * .02f; const Col white = 0xf3f0e6, red = 0xc93a33;
  ell(-24, -14, 15, 16, 0x8a5a3c); ell(-24, -29, 5, 4, 0x734830); drawGift(-15, -30, .3f, 0x4fb286, 5); drawGift(-33, -27, -.4f, 0x5a9be0, 5);
  ell(2, -12, 11, 13, red); line(red, 6, {{5, -14}, {17, -9}}); ell(18, -9, 3.6f, 3.6f, white);
  ell(4, -27, 8, 8, 0xf2c6a4); ell(6, -21, 8.5f, 7.5f, white); ell(12, -27, 2, 1.7f, 0xe08d78); ell(7.5f, -29, 1.2f, 1.5f, 0x1b1420);
  Path hat; hat.to(-5, -32).quad(2, -48, hx, hy).quad(6, -52, 12, -33); fill(hat.p, red); line(white, 5, {{-4, -32}, {11, -33}}); ell(hx, hy, 4, 4, white);
  Path b; b.to(-42, -17).quad(-37, 7, -22, 8).to(14, 8).quad(27, 5, 25, -9).quad(14, -1, 2, -4).quad(-24, -5, -42, -17); fill(b.p, c.a);
  line(c.b, 2.4f, {{-42, -17}, {-24, -6}, {2, -4}, {15, -3}, {25, -9}}); line(c.b, 3, {{-36, 17}, {22, 17}, {31, 13}, {32, 7}}); line(c.b, 2.4f, {{-20, 8}, {-22, 17}}); line(c.b, 2.4f, {{10, 8}, {12, 17}});
  if (c.vip) crown(-6, 2, .75f);
}
static void drawSleigh() {
  if (S.inv > 0 && mode == Mode::Play && sin(S.inv * 26) > .45f) return;
  const Skin& d = DEERS[save.deer]; float ph = clockT * 11;
  push(); translate(sledX(), S.y); rotate(clampf(S.vy / 1500, -.2f, .2f)); line(0xd9a75e, 1.6f, {{18, -2}, {48, -4}, {74, -6}});
  drawDeer(42, 0, ph + 1.4f, false, d); drawDeer(72, -3, ph, true, d); drawSled(SLEDS[save.sled], S.vy);
  if (S.shield > 0) { alpha = .1f; ell(18, -12, 86, 46, 0xa9d8ff); alpha = .55f; ring(18, -12, 86, 46, 0xa9d8ff, 2.5f); alpha = 1; }
  pop();
}
static void drawFoe(const Foe& e) {
  const float x = e.x - S.cam, y = e.y;
  if (e.kind == FoeKind::Owl) {
    float w = sin(clockT * 12 + e.p) * 13; for (float s : {-1.f, 1.f}) { Path p; p.to(x + s * 7, y - 6).quad(x + s * 22, y - 14 - w, x + s * 35, y - w).quad(x + s * 20, y + 5, x + s * 7, y + 7); fill(p.p, 0x8f8198); }
    ell(x, y, 13, 16, 0xb5a7b8); ell(x, y + 5, 8, 9, 0xe6dce2); fill({{x - 12, y - 8}, {x - 10, y - 21}, {x, y - 13}, {x + 10, y - 21}, {x + 12, y - 8}}, 0xb5a7b8);
    for (float s : {-5.f, 5.f}) { ell(x + s, y - 6, 5, 5, 0xffd45e); ell(x + s - 1, y - 6, 2.3f, 2.6f, 0x1b1420); } fill({{x - 3, y - 2}, {x + 3, y - 2}, {x, y + 4}}, 0xe8893c);
  } else if (e.kind == FoeKind::Ball) { glow(x, y, 32, 0xbfe4ff, .53f); ell(x, y, 13, 13, 0xf3f8ff); ell(x + cos(e.p) * 5, y + sin(e.p) * 5, 4, 3, 0xb9d3ee); }
  else if (e.kind == FoeKind::Cloud) {
    bool z = sin(e.p * 3) > .55f; if (z) { glow(x, y + 20, 80, 0xcfc4ff, .4f); line(0xffe98a, 4, {{x + 4, y + 18}, {x - 7, y + 36}, {x + 5, y + 36}, {x - 5, y + 56}}); }
    static const float puffs[][3] = {{-34, 6, 20}, {-12, -8, 27}, {16, -5, 25}, {37, 7, 18}, {2, 10, 24}}; for (auto& p : puffs) ell(x + p[0], y + p[1], p[2], p[2] * .8f, z ? 0x8d86b8 : 0x5d5a86);
  } else if (e.st != RocketState::Boom) {
    rect(x - 5, y - 12, 10, 20, 0xe2483d); rect(x - 5, y - 4, 10, 4, 0xffc45e); fill({{x - 7, y - 12}, {x, y - 23}, {x + 7, y - 12}}, 0xffc45e);
    if (e.st == RocketState::Fuse) { glow(x, y + 9, 20, 0xffd36b, .8f); alpha = .3f + .25f * sin(e.t * 26); line(0xff9d7a, 2, {{x, y - 26}, {x, e.ty}}, true); ring(x, e.ty, 48, 48, 0xff9d7a, 2); alpha = 1; }
  } else glow(x, y, 80, 0xfff0c0, .8f * std::max(0.f, 1 - e.t / .3f));
}
static void drawBoss() {
  const Boss& b = S.boss; if (!b.on) return;
  const bool dead = b.act == BossAct::Dead; const float x = bossX(), y = b.y + sin(clockT * 2) * 8, a = dead ? clampf(1 - b.t, 0, 1) : 1; const Col ink = 0x1d2850; if (a <= 0) return;
  if (b.act == BossAct::Aim) { alpha = .4f + .3f * sin(b.t * 24); line(0xbfe4ff, 3, {{x + 50, b.ay}, {W, b.ay}}, true); }
  if (b.act == BossAct::Blow) for (int i = 0; i < 16; i++) { float k = frac(clockT * 1.5f + i * .37f), ly = y - 70 + i * 17; alpha = .5f * (1 - k); line(0xe4f3ff, 2.5f, {{x + 50 + k * W, ly}, {x + 110 + k * W, ly + 5}}); }
  alpha = a; glow(x, y, 130, 0xa9d8ff, .4f); push(); translate(x, y); scale(b.act == BossAct::Inhale ? 1 + b.t * .22f : dead ? 1 + b.t : 1);
  for (int i = 0; i < 9; i++) { float q = i / 9.f * TAU + clockT * 1.3f; ell(cos(q) * 42, sin(q) * 40, 23, 19, i % 2 ? 0x9dbfe2 : 0xb1cfec); }
  ell(0, 0, 47, 45, b.flash > 0 ? 0xffffff : 0xc4dcf4); for (float q : {30.f, 38.f}) arc(0, 0, q, clockT * 2 + q, clockT * 2 + q + 1.5f, 0x8fb3da, 3);
  for (float e : {4.f, 28.f}) { ell(e, -8, 7, 9, ink); ell(e + 2, -10, 2.4f, 3, 0xffffff); } line(ink, 4.5f, {{-6, -25}, {9, -19}}); line(ink, 4.5f, {{38, -25}, {23, -19}});
  if (b.act == BossAct::Blow || b.act == BossAct::Inhale) ell(22, 16, 8, 10, ink); else arc(17, 22, 11, TAU * .55f, TAU * .95f, ink, 4);
  pop(); alpha = 1;
  if (b.hp > 0) { float w = 320, l = (W - w) / 2, t = 100; round(l - 3, t - 3, w + 6, 14, 7, 0x14182f, .8f); round(l, t, std::max(8.f, w * b.hp / b.max), 8, 4, 0xa9d8ff); }
}
static void drawWeather() {
  if (S.wx == Fog) for (int i = 0; i <= 24; i++) {  // верхний край набираем полосами, чтобы он таял, а не обрывался
    float y = H * (.1f + i * .012f), h = i < 24 ? H * .012f : H; alpha = i / 24.f; fade(W * .42f, y, W, h, W * .42f, W * .8f, 0x8d97bd); rect(-20, y, W + 40, h, 0x8d97bd, .33f);
  }
  if (S.wx == Storm) {
    alpha = .16f + .12f * sin(S.t * .9f); rect(-20, -20, W + 40, H + 40, 0xdfe8fa);
    for (int i = 0; i < 70; i++) { auto& f = snow[i]; float x = W - wrap(f.x * W + clockT * (520 + f.z * 420), W + 60), y = wrap(f.y * H + clockT * 170 * f.z, H); alpha = .25f + f.z * .4f; line(0xffffff, f.z * 2.6f, {{x, y}, {x + 24 * f.z, y - 8 * f.z}}); }
  }
  alpha = 1;
}
static void drawGate() {
  if (S.gate <= 0) return;
  const float x = S.gate - S.cam, w = 210, top = H * .2f, l = x - w / 2; if (l > W + 20 || l + w < -20) return;
  for (float p : {l, l + w - 9}) { rect(p, top, 9, H - top, 0xf3f0e6); for (float y = top + 10; y < H; y += 44) rect(p, y, 9, 22, 0xe2483d); ell(p + 4.5f, top - 5, 9, 9, 0xffc45e); }
  rect(l, top + 6, w, 52, 0xe2483d); for (int i = 0; i < 21; i++) for (int k = 0; k < 2; k++) rect(l + i * 10, top + 6 + k * 44, 10, 8, (i + k) % 2 ? 0x14182f : 0xf3f0e6);
  text(L"ФИНИШ", x, top + 41, 23, 0xffffff, Center);
}
static void drawAim() {
  const bool full = S.night == 1 || S.perks[Scope]; Gift q{S.cam + sledX() - 24, S.y + 16, S.speed * .8f, 70 + std::max(0.f, S.vy) * .3f, 0, 0, false};
  for (int i = 1; i < (full ? 90 : 20); i++) {
    stepGift(q, 1 / 60.f); q.x += q.vx / 60; q.y += q.vy / 60;
    if (std::any_of(S.houses.begin(), S.houses.end(), [&](const House& o) { return q.y > H - roofH(o, q.x) || (std::abs(q.x - o.ch.x) < o.ch.w / 2 && q.y > H - o.ch.top); })) break;
    if (i % 4 == 0) { alpha = full ? .5f : .5f * (1 - i / 20.f); ell(q.x - S.cam, q.y, 2, 2, 0xffffff); }
  }
  alpha = 1;
}
void drawScene() {
  if (snow.empty()) seed();
  const float cam = hasRun ? S.cam : clockT * 60; push();
  if (hasRun && S.shake > 0 && mode == Mode::Play) translate(rnd(-1, 1) * S.shake * 16, rnd(-1, 1) * S.shake * 16);
  backdrop(hasRun ? clampf(S.t / NIGHT_LEN, 0, 1) : .3f, cam);
  if (hasRun) {
    drawGate(); for (auto& o : S.houses) drawHouse(o); rect(-20, H - 9, W + 40, 30, 0xe4e6f2); drawWeather();
    for (auto& i : S.items) {
      float x = i.x - S.cam, y = i.y + sin(i.p) * 4;
      if (i.star) { glow(x, y, 20, 0xffe08a, .33f); star(x, y, 10, 0xffe08a, sin(i.p * .5f) * .3f); }
      else { glow(x, y, 36, 0xffc45e, .47f); ring(x + 12, y, 6, 6, 0xf3f0e6, 3.5f); round(x - 13, y - 11, 25, 23, 5, 0xf3f0e6); ell(x - .5f, y - 10, 11, 3.6f, 0x6b3f2a); rect(x - 13, y - 1, 25, 5, 0xe2483d); }
    }
    for (auto& e : S.foes) drawFoe(e);
    drawBoss(); if (mode == Mode::Play) drawAim();
    for (auto& q : S.gifts) drawGift(q.x - S.cam, q.y, q.a, q.c);
    drawSleigh(); for (auto& p : S.parts) { alpha = 1 - p.l / p.m; ell(p.x - S.cam, p.y, p.r, p.r, p.c); } alpha = 1;
  }
  for (auto& f : snow) { alpha = .3f + f.z * .5f; ell(wrap(f.x * W + drift * f.z - cam * f.z * .5f + sin(clockT + f.p) * 14, W), wrap(f.y * H + clockT * (24 + 46 * f.z), H), f.z * 2.3f, f.z * 2.3f, 0xffffff); }
  if (hasRun && mode != Mode::Over) for (auto& t : S.labels) {
    float half = width(t.s, t.size) / 2 + 12; alpha = clampf((t.m - t.l) * 3, 0, 1); text(t.s, clampf(t.world ? t.x - S.cam : t.x, half, std::max(half, W - half)), t.y, t.size, t.c, Center, true, true);
  }
  alpha = 1; pop();
}
