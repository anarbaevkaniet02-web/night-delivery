// Проверки без окна: test rules | bot <меткость> <VIP> | final | shot <сцена> <файл.bmp>
#include "../src/audio.h"
#include "../src/draw.h"
#include "../src/gfx.h"
#include "../src/ui.h"
#include <windows.h>
#include <mmsystem.h>
#include <d2d1.h>
#include <d2d1helper.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <algorithm>
static int bad = 0;
static void check(bool ok, const char* what) { printf("%s %s\n", ok ? "ok  " : "FAIL", what); bad += !ok; }
static void bot(float skill) {
  float px = S.cam + sledX(); Gift q{px - 24, S.y + 16, S.speed * .8f, 70 + std::max(0.f, S.vy) * .3f, 0, 0, false}; House* hit = nullptr; bool stop = false;
  for (int i = 0; i < 120 && !stop; i++) { float y0 = q.y; stepGift(q, 1 / 60.f); q.x += q.vx / 60; q.y += q.vy / 60; for (auto& o : S.houses) { float t = H - o.ch.top; if (std::abs(q.x - o.ch.x) < o.ch.w / 2 - 4 && y0 <= t && q.y >= t - 4) { hit = &o; stop = true; break; } float r = roofH(o, q.x); if (r > 0 && q.y > H - r) { stop = true; break; } } if (q.y > H) stop = true; }
  if (hit && hit->ch.want && !(hit->ch.done > 0) && S.cool <= 0 && rnd(0, 1) < skill) drop();
  float top = H; for (auto& o : S.houses) if (o.x < px + 260 && o.x + o.w > px - 50) top = std::min({top, H - o.ch.top, H - o.h - o.rise});
  float ty = top - 75; for (auto& e : S.foes) { float dx = e.x - px; if (dx > -200 && dx < 260 && !(e.kind == FoeKind::Rocket && e.st == RocketState::Wait)) { float ey = e.kind == FoeKind::Rocket ? e.ty : e.y; if (std::abs(ey - ty) < 85) ty = ey < 150 ? ey + 90 : ey - 90; } }
  up = S.y + S.vy * .18f > std::min(ty, top - 45);
}
static void rules() {
  bool notes = true; for (int i = 0; i < audio::SONG_COUNT; i++) { int e, n = audio::songSteps(i, e); if (n != e) notes = false; } check(notes, "melodies fit their bars");
  wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp); std::wstring p = std::wstring(tmp) + L"nd-test-save.txt"; _wremove(p.c_str());
  loadSave(p); check(save.coins == 0 && save.sleds[0] && !save.sleds[1], "empty save");
  save.coins = 2000; check(!buySkin(false, 9) && buySkin(true, 3) && save.coins == 500 && !buySkin(false, 3), "buy VIP sled, not enough for deer"); check(buyItem(Heal) && save.coins == 440, "buy medkit");
  save.song = L"C:\\Музыка\\песня 🎵.mp3"; persist(); Save old = save; loadSave(p);
  check(save.coins == 440 && save.sled == 3 && save.sleds[3] && !save.deers[3] && save.items[Heal] == 1 && save.song == old.song, "save round trip with Cyrillic and emoji path");
  FILE* f = _wfopen(p.c_str(), L"wb"); fputs("coins=-5\nsled=3\ndeer=2\nheal=99\njunk\n=\n", f); fclose(f); loadSave(p); check(save.coins == 0 && save.sled == 0 && save.deer == 0 && save.items[Heal] == MAX_ITEMS, "damaged save is repaired"); _wremove(p.c_str());
  loadSave(L""); save = Save{}; newRun(); check(S.hp == 3 && S.night == 1 && S.quota == 13 && mode == Mode::Play, "new game");
  save.items[Heal] = 1; S.inv = 0; hurt(L"Задел сову"); int a = S.hp; useItem(Heal); check(a == 2 && S.hp == 3 && save.items[Heal] == 0, "medkit returns a heart");
  save.items[Guard] = 1; useItem(Guard); S.inv = 0; hurt(L"Задел сову"); check(S.hp == 3 && S.shield == 0, "shield absorbs a hit");
  int want = 0; for (auto& o : S.houses) want += o.ch.want && o.ch.x > S.cam && o.ch.x < S.cam + W; save.items[Volley] = 1; useItem(Volley); check(S.given == want, "volley reaches every wanted chimney"); check(want == 0 || (save.coins >= 5 * want && save.coins <= 10 * want), "5-10 coins per gift");
  save.sled = save.deer = 3; newRun(); update(1 / 60.f); check(S.hp == 5 && std::abs(S.speed - 219.f * 1.2f) < 1, "VIP: 5 hearts, +20% speed"); mode = Mode::Play; S.inv = 0; S.hp = 1; hurt(L"Задел крышу"); check(mode == Mode::Over, "game over at zero hearts");
}
static void finale() {
  save = Save{}; newRun(); int c0 = save.coins, frames = 0;
  while (mode != Mode::Win && mode != Mode::Over && frames++ < 60000) { S.hp = S.maxHp; S.inv = 1; up = S.y > H * .42f; if (!S.boss.on && S.t > 50) S.given = std::max(S.given, S.quota); if (S.boss.on && S.t > 15 && S.boss.hp > 0) hitBoss(99); update(1 / 60.f); while (mode == Mode::Perk) pickPerk(0); }
  check(mode == Mode::Win && S.night == 9 && save.coins >= c0 + PRIZE, "finish after night 9, prize paid"); flyOn(); while (mode == Mode::Perk) pickPerk(0); check(mode == Mode::Play && S.night == 10 && S.endless, "endless nights after the finish");
  for (int i = 0; i < PERK_COUNT; i++) S.perks[i] = PERKS[i].max;
  mode = Mode::Win; flyOn(); check(choices.size() == 1 && choices[0] == PointsPerk, "points when every perk is taken");
  newRun(); S.hp = S.maxHp = 99; while (mode == Mode::Play) { S.inv = 1; up = S.y > H * .3f; update(1 / 60.f); } check(mode == Mode::Over && overDawn, "missed quota ends the run");
}
static int shot(const char* scene, const char* file) {
  const int w = 1280, h = 720; H = 600; W = 600.f * w / h; setView(W, H); clockT = 3.3f; save = Save{}; save.coins = 700; save.items[Heal] = 2; save.items[Guard] = 1; save.best = 336;
  auto fly = [](float t) { while (S.t < t && mode == Mode::Play) { S.inv = 1; up = S.y > H * .4f; if ((int)(S.t * 60) % 40 == 0) drop(); update(1 / 60.f); } S.inv = 0; };
  auto night = [](int n, Weather x) { newRun(); S.night = n - 1; S.nextWx = x; startNight(); };
  std::string s = scene;
  if (s == "shop") { save.sleds[3] = true; save.sled = 3; save.coins = 1000000; mode = Mode::Shop; } else if (s == "song") mode = Mode::Song;
  else if (s == "play") { save.sled = save.deer = 3; night(2, Wind); fly(6); S.hp--; }
  else if (s == "gate") { night(1, Clear); S.maxHp = S.hp = 9; fly(59); }
  else if (s == "boss") { night(3, Clear); fly(3.5f); S.boss.dist = .8f; S.boss.act = BossAct::Blow; S.boss.t = .5f; }
  else if (s == "fog") { night(4, Fog); fly(7); } else if (s == "storm") { night(5, Storm); fly(7); }
  else if (s == "pause") { night(2, Wind); fly(4); togglePause(); }
  else if (s == "perk") { night(2, Wind); S.maxHp = S.hp = 99; fly(5); S.given = 30; S.orderDone = true; S.t = 58; fly(70); }
  else if (s == "win") { night(9, Clear); fly(3); S.golds = 3; S.orderDone = false; hitBoss(99); fly(20); }
  else if (s == "over") { night(1, Clear); fly(3); S.hp = 1; hurt(L"Задел сову"); }
  ID2D1DCRenderTarget* rt = nullptr; auto p = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE), 96, 96); if (FAILED(gfx::factory()->CreateDCRenderTarget(&p, &rt))) return 2;
  BITMAPINFO b{}; b.bmiHeader.biSize = sizeof b.bmiHeader; b.bmiHeader.biWidth = w; b.bmiHeader.biHeight = -h; b.bmiHeader.biPlanes = 1; b.bmiHeader.biBitCount = 32; void* bits; HDC dc = CreateCompatibleDC(nullptr); HBITMAP bm = CreateDIBSection(dc, &b, 0, &bits, nullptr, 0); SelectObject(dc, bm); RECT r{0, 0, w, h}; rt->BindDC(dc, &r); gfx::target(rt);
  LARGE_INTEGER q, t0, t1; QueryPerformanceFrequency(&q); const int N = 60; for (int i = 0; i < N; i++) { if (i == 5) QueryPerformanceCounter(&t0); gfx::begin(h / 600.f); drawScene(); drawUi(); if (!gfx::end()) return 3; } QueryPerformanceCounter(&t1); GdiFlush();
  printf("%s: %.1f ms per frame\n", scene, 1000.0 * (t1.QuadPart - t0.QuadPart) / q.QuadPart / (N - 5));
  BITMAPFILEHEADER fh{}; fh.bfType = 0x4D42; fh.bfOffBits = sizeof fh + sizeof b.bmiHeader; fh.bfSize = fh.bfOffBits + w * h * 4; FILE* f = fopen(file, "wb"); if (!f) return 4; fwrite(&fh, sizeof fh, 1, f); fwrite(&b.bmiHeader, sizeof b.bmiHeader, 1, f); fwrite(bits, 4, w * h, f); fclose(f); return 0;
}
static void sound() {
  audio::init(); audio::play(0); audio::sync(true, false, false); float top = 0; for (int i = 0; i < 12; i++) { Sleep(50); top = std::max(top, audio::level()); } printf("music level %.2f\n", top); check(top > .02f && top < 1.2f, "music is audible and not overloaded");
  audio::toggleMute(); Sleep(200); check(audio::level() == 0, "mute is silent"); audio::toggleMute();
  auto state = [] { wchar_t b[64] = L""; mciSendStringW(L"status own mode", b, 64, nullptr); return std::wstring(b); };
  check(!audio::openOwn(L"C:\\no such file.mp3"), "missing song is refused"); check(audio::openOwn(L"C:\\Windows\\Media\\Alarm01.wav") && audio::ownName() == L"Alarm01", "own song opens");
  audio::play(audio::OWN); audio::sync(true, false, false); Sleep(500); std::wstring on = state(); audio::sync(false, true, false); Sleep(200); std::wstring off = state(); wprintf(L"own: %ls / %ls\n", on.c_str(), off.c_str()); check(on != off, "own song plays in flight and stops on pause"); audio::shutdown();
}
int main(int n, char** v) {
  std::string m = n > 1 ? v[1] : "rules";
  if (m == "rules") rules(); else if (m == "sound") sound(); else if (m == "final") finale(); else if (m == "shot" && n > 3) return shot(v[2], v[3]);
  else if (m == "bot") {
    float skill = n > 2 ? (float)atof(v[2]) : .2f; bool vip = n > 3 && atoi(v[3]); float nights = 0, first = 0; const int N = 40; int best = 0;
    for (int i = 0; i < N; i++) { save = Save{}; if (vip) save.sled = save.deer = 3; newRun(); int g1 = 0; for (int k = 0; k < 60000 && mode != Mode::Over && S.night < 15; k++) { bot(skill); update(1 / 60.f); if (S.night == 1) g1 = S.given; if (mode == Mode::Win) flyOn(); while (mode == Mode::Perk) pickPerk(0); if (!std::isfinite(S.y) || S.hp > S.maxHp) { check(false, "state is sane"); return 1; } } nights += S.night; first += g1; best = std::max(best, S.night); }
    printf("skill %.2f vip %d: avg night %.1f, best %d, gifts on night 1 %.1f\n", skill, vip, nights / N, best, first / N);
  }
  return bad != 0;
}
