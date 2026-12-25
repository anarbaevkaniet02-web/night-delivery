#include "ui.h"
#include "audio.h"
#include "draw.h"
#include "gfx.h"
#include <algorithm>
using namespace gfx;
using std::wstring; using std::to_wstring;
float mouseX = -1, mouseY = -1; wstring songNote;
struct Btn { float x, y, w, h; int id; bool on, belt; };
static std::vector<Btn> btns, prev; static int focus = 0; static Mode shown = Mode::Menu; static int shownScreen = -1;
constexpr Col SNOW = 0xf3f0e6, DIM = 0xaab0d0, AMBER = 0xffc45e, PANEL = 0x1d2342, EDGE = 0x3b4470, SOFT = 0xd5d8ea;

static bool hot(float x, float y, float w, float h) { return mouseX >= x && mouseX < x + w && mouseY >= y && mouseY < y + h; }
static int menuCount() { return (int)std::count_if(btns.begin(), btns.end(), [](const Btn& b) { return b.on && !b.belt; }); }
static void add(float x, float y, float w, float h, int id, bool on = true, bool belt = false) {
  if (on && !belt && mode != Mode::Play && menuCount() == focus) frame(x - 4, y - 4, w + 8, h + 8, 15, SNOW, 2.5f);
  btns.push_back({x, y, w, h, id, on, belt});
}
static float button(const wstring& s, float x, float y, int id, bool main = false, float w = 0, float h = 48, float size = 19) {
  if (w <= 0) w = width(s, size) + 40;
  bool o = hot(x, y, w, h); round(x, y, w, h, 12, main ? (o ? 0xffd384 : AMBER) : o ? 0x262d54 : PANEL); if (!main) frame(x, y, w, h, 12, o ? AMBER : EDGE, 1);
  text(s, x + w / 2, y + h / 2 + size * .35f, size, main ? 0x2a1a05 : SNOW, Center); add(x, y, w, h, id); return w;
}
static float coin(float x, float base, const wstring& s, float size, Col c = SNOW) { float r = size * .38f; ell(x + r, base - r, r, r, 0xc98a24); ell(x + r, base - r, r * .7f, r * .7f, c == 0x2a1a05 ? 0xfff3cf : AMBER); text(s, x + r * 2 + 6, base, size, c); return r * 2 + 6 + width(s, size); }
static void heart(float x, float y, float s, Col c) { Path p; p.to(x, y + s).quad(x - s * 1.5f, y - s * .1f, x - s * .95f, y - s * .7f).quad(x - s * .35f, y - s * 1.2f, x, y - s * .4f).quad(x + s * .35f, y - s * 1.2f, x + s * .95f, y - s * .7f).quad(x + s * 1.5f, y - s * .1f, x, y + s); fill(p.p, c); }
static void stats(float x, float y) {
  const std::pair<int, const wchar_t*> v[] = {{S.score, L"очков"}, {S.total, L"доставлено"}, {S.topCombo, L"лучшая серия"}};
  for (auto& [n, l] : v) { text(to_wstring(n), x, y, 30, SNOW); text(l, x, y + 20, 15, DIM, Left, false); x += std::max(width(to_wstring(n), 30), width(l, 15, false)) + 34; }
}
static wstring earned() { return L"Заработано монет: " + to_wstring(save.coins - S.coins0) + L". Всего: " + to_wstring(save.coins) + L"."; }

static void hud() {
  text(to_wstring(S.score), 18, 44, 34, SNOW, Left, true, true); coin(18, 70, to_wstring(save.coins), 18); float y = 93;
  if (S.combo > 1) { text(L"серия " + to_wstring(S.combo) + L" · ×" + to_wstring(multOf(S.combo)), 18, y, 17, AMBER); y += 21; }
  if (wstring w = weatherHud(); !w.empty()) { text(w, 18, y, 15, 0xa9d8ff); y += 20; }
  if (int p = S.perks[StarPerk]) text(L"★ " + to_wstring(S.starN) + L" / " + to_wstring(starNeed(p)), 18, y, 15, AMBER);
  int m = 22 * 60 + (int)(std::min(1.f, S.t / NIGHT_LEN) * 48) * 10; wchar_t c[8]; swprintf(c, 8, L"%02d:%02d", m / 60 % 24, m % 60); text(c, W / 2, 36, 24, SNOW, Center);
  const bool ok = won(); wstring q = S.boss.on ? (S.boss.hp > 0 ? L"Вьюга: " + to_wstring(S.boss.hp) + L" / " + to_wstring(S.boss.max) : L"Вьюга побеждена") : L"Подарки " + to_wstring(S.given) + L" / " + to_wstring(S.quota);
  text(q, W / 2, 60, 16, ok ? 0x8fe0a8 : SOFT, Center); text(L"Заказ: " + orderHud(), W / 2, 81, 14, S.orderDone ? 0x8fe0a8 : AMBER, Center);
  for (int i = 0; i < S.maxHp; i++) heart(W - 29 - (S.maxHp - 1 - i) * 25, 27, 9, i < S.hp ? 0xe2483d : 0x59618c);
  if (mode != Mode::Play) return;
  for (int i = 0; i < 2; i++) {
    float x = W - 106 + i * 46, t = 46; round(x, t, 40, 40, 10, PANEL, .8f); frame(x, t, 40, 40, 10, hot(x, t, 40, 40) ? AMBER : EDGE, 1);
    if (i) { rect(x + 13, t + 12, 5, 16, SNOW); rect(x + 22, t + 12, 5, 16, SNOW); } else text(audio::muted() ? L"×" : L"♪", x + 20, t + 27, 19, SNOW, Center);
    add(x, t, 40, 40, i ? B_PAUSE : B_MUTE, true, true);
  }
  if (std::none_of(save.items, save.items + ITEM_COUNT, [](int n) { return n > 0; })) return;
  for (int i = 0; i < ITEM_COUNT; i++) {
    float x = W / 2 - 98 + i * 68, t = H - 70; bool hint = i == Heal && save.items[i] && S.hp < S.maxHp; alpha = save.items[i] ? 1 : .4f;
    round(x, t, 60, 56, 12, PANEL, .9f); frame(x, t, 60, 56, 12, hint ? AMBER : EDGE, hint ? 3 : 1); text(ITEMS[i].icon, x + 30, t + 37, 24, SNOW, Center, false);
    text(to_wstring(i + 1), x + 7, t + 16, 13, DIM); text(to_wstring(save.items[i]), x + 53, t + 50, 13, AMBER, Right); alpha = 1; add(x, t, 60, 56, B_ITEM + i, save.items[i] > 0, true);
  }
}
static void menu() {
  float x = (W - 620) / 2, y = H / 2 - 190; text(L"Ночная доставка", x, y, 74, SNOW); para(L"Долетите до финиша за 9 ночей: бросайте подарки в трубы со светящейся стрелкой и не задевайте крыши.", x, y + 24, 520, 18, SOFT);
  button(L"Начать игру", x, y + 90, B_START, true, 380, 76, 28); float b = y + 182, l = x;
  l += button(L"Магазин", l, b, B_SHOP) + 10; l += button(L"Своя песня", l, b, B_SONG) + 10; l += button(L"Выход", l, b, B_QUIT) + 18; l += coin(l, b + 30, to_wstring(save.coins), 18, SOFT) + 18;
  if (save.best) text(L"Рекорд: " + to_wstring(save.best), l, b + 30, 17, DIM);
  const wchar_t* keys[][2] = {{L"Пробел или ↑", L"держать, чтобы набирать высоту"}, {L"↓ или Enter", L"бросить подарок"}, {L"Мышь", L"левая половина экрана поднимает сани, правая бросает"}, {L"1, 2, 3", L"способности из магазина"}, {L"N, M, Esc", L"другая песня, выключить звук, пауза"}, {L"F11", L"на весь экран"}};
  float t = b + 82; for (auto& k : keys) { text(k[0], x, t, 16, SNOW); text(k[1], x + 140, t, 16, SOFT, Left, false); t += 25; }
}
static void price(float x, float y, float w, int id, const wstring& label, int cost, bool enabled) {
  bool o = enabled && hot(x, y, w, 36); round(x, y, w, 36, 10, enabled ? (o ? 0xffd384 : AMBER) : 0x2c3460); Col c = enabled ? 0x2a1a05 : DIM;
  if (cost >= 0) { float tw = 18 + width(to_wstring(cost), 16); coin(x + (w - tw) / 2, y + 24, to_wstring(cost), 16, c); } else text(label, x + w / 2, y + 24, 16, c, Center);
  add(x, y, w, 36, id, enabled);
}
static void shop() {
  const float gap = 14, cw = (W - 60 - gap * 2) / 3, x0 = 30; float y = (H - 580) / 2; text(L"Магазин", x0, y + 46, 42, SNOW); coin(x0 + 210, y + 44, to_wstring(save.coins), 24); button(L"В меню", W - 150, y + 10, B_MENU, false, 120, 44);
  const wchar_t* heads[] = {L"Способности про запас, до 5 штук", L"Сани", L"Олени"}; for (int i = 0; i < 3; i++) text(heads[i], x0 + i * (cw + gap), y + 86, 17, DIM);
  y += 98; const float ch = 112;
  auto card = [&](float x, float t, const wstring& name, const wstring& desc, bool on) { round(x, t, cw, ch, 12, PANEL); frame(x, t, cw, ch, 12, on ? AMBER : EDGE, on ? 2 : 1); text(name, x + 92, t + 27, 17, SNOW); para(desc, x + 92, t + 33, cw - 102, 13.5f, DIM); };
  for (int i = 0; i < ITEM_COUNT; i++) {
    float t = y + i * (ch + 8); card(x0, t, wstring(ITEMS[i].name) + L" · " + to_wstring(save.items[i]), wstring(ITEMS[i].text) + L" Клавиша " + to_wstring(i + 1) + L".", false); text(ITEMS[i].icon, x0 + 46, t + 62, 36, SNOW, Center, false);
    bool full = save.items[i] >= MAX_ITEMS; price(x0 + cw - 112, t + ch - 44, 102, B_BUYITEM + i, L"Полно", full ? -1 : ITEMS[i].price, !full && save.coins >= ITEMS[i].price);
  }
  for (int k = 1; k < 3; k++) for (int i = 0; i < 4; i++) {
    const bool sled = k == 1, own = (sled ? save.sleds : save.deers)[i], on = (sled ? save.sled : save.deer) == i; const Skin& s = (sled ? SLEDS : DEERS)[i];
    float x = x0 + k * (cw + gap), t = y + i * (ch + 8); card(x, t, s.name, s.text, on); push();
    if (sled) { translate(x + 50, t + 66); drawSled(s, 0); } else { translate(x + 40, t + 66); scale(1.25f); drawDeer(0, 0, .8f, true, s); }
    pop(); price(x + cw - 112, t + ch - 44, 102, (sled ? B_SLED : B_DEER) + i, on ? L"Выбрано" : L"Выбрать", own ? -1 : s.price, !on && (own || save.coins >= s.price));
  }
}
static void song() {
  float x = (W - 620) / 2, y = H / 2 - 110; text(L"Своя песня", x, y, 46, SNOW); const bool own = audio::hasOwn();
  float h = para(own ? L"Она будет играть во время полёта вместо обычных мелодий: " + audio::ownName() : L"Выберите аудиофайл на компьютере, например MP3. Он будет играть во время полёта вместо обычных мелодий. Файл остаётся на своём месте, игра запомнит путь к нему.", x, y + 22, 600, 18, SOFT);
  if (!songNote.empty()) h += 10 + para(songNote, x, y + 32 + h, 600, 17, AMBER);
  float l = x, b = y + 54 + h; l += button(own ? L"Другой файл" : L"Выбрать файл", l, b, B_PICKFILE, true) + 10;
  if (own) { l += button(audio::preview ? L"Остановить" : L"Послушать", l, b, B_LISTEN) + 10; l += button(L"Убрать", l, b, B_DROPSONG) + 10; } button(L"В меню", l, b, B_MENU);
}
static void perks() {
  float x = (W - 640) / 2, y = H / 2 - 190; const int n = S.night + 1;
  wstring next = isBoss(n) ? L"Дальше ждёт Снежная вьюга." : L"Следующий план: " + to_wstring(quotaFor(n)) + L", погода: " + weatherText(S.nextWx) + L".";
  text(perkScreen == 1 ? L"И ещё одно" : perkScreen == 2 ? L"Летим дальше" : S.boss.on ? L"Вьюга отступила" : L"Ночь " + to_wstring(S.night) + L" позади", x, y, 44, SNOW);
  wstring s = perkScreen == 1 ? L"Награда за особый заказ." : perkScreen == 2 ? next : L"Премия: " + to_wstring(lastBonus) + L". " + next; s += picksLeft > 1 ? L" Заказ выполнен, поэтому улучшений будет два." : L" Выберите, что взять с собой.";
  y += 34 + para(s, x, y + 16, 640, 18, SOFT);
  for (int i = 0; i < (int)choices.size(); i++) {
    int id = choices[i]; float t = y + i * 92; bool o = hot(x, t, 640, 82); round(x, t, 640, 82, 12, o ? 0x262d54 : PANEL); frame(x, t, 640, 82, 12, o ? AMBER : EDGE, 1);
    if (id == StarPerk) star(x + 42, t + 41, 17, 0xffc83d); else text(id == PointsPerk ? L"🏆" : PERKS[id].icon, x + 42, t + 52, 32, SNOW, Center, false); text(id == PointsPerk ? L"200 очков" : PERKS[id].name, x + 86, t + 30, 19, SNOW); para(perkText(id), x + 86, t + 36, 540, 15, DIM); add(x, t, 640, 82, B_PERK + i);
  }
}
static void over() {
  float x = (W - 620) / 2, y = H / 2 - 150; text(overDawn ? L"Рассвело слишком рано" : L"Сани сломались", x, y, 44, SNOW);
  wstring s = overDawn ? (S.boss.on ? L"Вьюга выстояла. Не хватило попаданий: " + to_wstring(S.boss.hp) : L"До плана не хватило: " + to_wstring(S.quota - S.given)) + L"." : L"Последний удар: " + lowerFirst(S.why) + L". Вы продержались до ночи " + to_wstring(S.night) + L".";
  s += newRecord ? L" Зато это новый рекорд!" : L" Рекорд: " + to_wstring(save.best) + L"."; float h = para(s, x, y + 18, 620, 18, SOFT); y += 70 + h; stats(x, y); text(earned(), x, y + 58, 17, SOFT, Left, false);
  float l = x, b = y + 82; l += button(L"Ещё раз", l, b, B_AGAIN, true) + 10; l += button(L"Магазин", l, b, B_SHOP) + 10; button(L"В меню", l, b, B_MENU);
}
static void win() {
  float x = (W - 620) / 2, y = H / 2 - 150; text(L"Финиш!", x, y, 74, SNOW);
  float h = para(wstring(L"Все 9 ночей позади, Вьюга побеждена, и город проснулся с подарками. ") + (newRecord ? L"Это новый рекорд! " : L"") + L"Награда: " + to_wstring(PRIZE) + L" монет.", x, y + 22, 600, 18, SOFT); y += 74 + h; stats(x, y); text(earned(), x, y + 58, 17, SOFT, Left, false);
  float l = x, b = y + 82; l += button(L"Лететь дальше", l, b, B_FLYON, true) + 10; button(L"В меню", l, b, B_MENU); text(L"Дальше начнутся бесконечные ночи, все улучшения останутся с вами.", x, b + 80, 16, DIM, Left, false);
}
void drawUi() {
  if (shown != mode || (mode == Mode::Perk && shownScreen != perkScreen)) { focus = 0; shown = mode; shownScreen = perkScreen; }
  btns.clear(); if (hasRun && mode != Mode::Shop && mode != Mode::Song) hud();
  if (mode != Mode::Play) rect(0, 0, W, H, 0x0d1024, .65f);
  switch (mode) {
    case Mode::Menu: menu(); break; case Mode::Shop: shop(); break; case Mode::Song: song(); break; case Mode::Perk: perks(); break; case Mode::Over: over(); break; case Mode::Win: win(); break;
    case Mode::Pause: { float x = (W - 460) / 2, y = H / 2 - 120; text(L"Пауза", x, y, 46, SNOW); stats(x, y + 60); float w = button(L"Продолжить", x, y + 104, B_CONTINUE, true); button(L"В меню", x + w + 10, y + 104, B_MENU); text(L"Песня: " + audio::name(), x, y + 190, 17, SOFT); button(L"Другая песня", x, y + 206, B_NEXTSONG); break; }
    case Mode::Play: break;
  }
  if (int n = menuCount(); n && focus >= n) focus = n - 1;
}
int hitButton(float x, float y) { for (auto& b : btns) if (b.on && x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) return b.id; return B_NONE; }
void moveFocus(int d) { if (int n = menuCount()) focus = (focus + d + n) % n; }
int focusedButton() { int i = 0; for (auto& b : btns) if (b.on && !b.belt && i++ == focus) return b.id; return B_NONE; }
