#include "game.h"
#include "audio.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
using std::wstring; using std::to_wstring;

const Skin SLEDS[4] = {
  {L"Красные", L"Классика, без бонуса.", 0, false, 0xe2483d, 0xffc45e, 0, 0},
  {L"Ледяные", L"Каждая ночь начинается со щитом.", 250, false, 0x58b4e6, 0xeaf7ff, 0, 0},
  {L"Золотые", L"Плюс 2 монеты за каждый подарок.", 600, false, 0xefb23c, 0xa8322b, 0, 0},
  {L"VIP-сани", L"Скорость +10%, сердце в начале, монеты ×2. С VIP-оленями ×3.", 1500, true, 0x8b3fd6, 0xffd75e, 0, 0}};
const Skin DEERS[4] = {
  {L"Лесные", L"Обычные олени, без бонуса.", 0, false, 0xa26c47, 0x8d5c3d, 0x6d4630, 0xe0c79c},
  {L"Полярные", L"Сани послушнее на 15%.", 200, false, 0xe4e9f3, 0xc3cbdd, 0x98a2bd, 0xb99b76},
  {L"Звёздные", L"Плюс одно сердце в начале игры.", 500, false, 0x7a68c8, 0x6553ad, 0x4a3c86, 0xffe08a},
  {L"VIP-олени", L"Скорость +10%, сердце в начале, монеты ×2. С VIP-санями ×3.", 1200, true, 0xf2c14b, 0xd9a233, 0xa87820, 0xfff6dc}};
const ItemDef ITEMS[ITEM_COUNT] = {
  {L"💊", L"Аптечка", L"Возвращает одно потерянное сердце.", 60},
  {L"🛡️", L"Щит", L"Поглощает следующий удар.", 50},
  {L"🎆", L"Залп подарков", L"Подарки сразу во все трубы со стрелкой.", 90}};
const PerkDef PERKS[PERK_COUNT] = {
  {L"❤️", L"Запасное сердце", L"Плюс одно сердце, и все остальные восстановлены.", 4},
  {L"🧲", L"Магнитная лента", L"Подарки сами подруливают к ближайшей трубе.", 3},
  {L"🎁", L"Двойной бросок", L"Следом летит второй подарок. Его промах не портит серию.", 1},
  {L"🔭", L"Подзорная труба", L"Пунктир показывает весь путь подарка до самой крыши.", 1},
  {L"🔮", L"Снежный шар", L"Каждую ночь поглощает первый удар.", 2},
  {L"🔔", L"Бубенец", L"Промах уменьшает серию вдвое, а не обнуляет её.", 1},
  {L"🦌", L"Бодрые олени", L"Сани резче набирают высоту и резче снижаются.", 2},
  {L"⭐", L"Звёздная карта", L"", 4}};

Save save; Run S; bool hasRun = false, up = false; Mode mode = Mode::Menu;
float W = 1067, H = 600, clockT = 0, guardT = 0, drift = 0;
std::vector<int> choices; int picksLeft = 0, lastBonus = 0, perkScreen = 0; bool overDawn = false, newRecord = false;
static wstring savePath; static int playlist = -1;

static std::mt19937 rng{std::random_device{}()};
float rnd(float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); }
static int rndi(int n) { return std::uniform_int_distribution<int>(0, n - 1)(rng); }
static bool chance(float p) { return rnd(0, 1) < p; }
template <class T> static T pick(std::initializer_list<T> l) { return l.begin()[rndi((int)l.size())]; }
wstring lowerFirst(wstring s) { if (!s.empty() && s[0] >= 0x410 && s[0] <= 0x42F) s[0] += 0x20; return s; }

/* ---------- Сохранение: обычный текстовый файл рядом с программой ---------- */
static std::string utf8(const wstring& w) {
  std::string o;
  for (size_t i = 0; i < w.size(); i++) {
    uint32_t c = w[i];
    if (c >= 0xD800 && c < 0xDC00 && i + 1 < w.size()) c = 0x10000 + ((c - 0xD800) << 10) + (w[++i] - 0xDC00);
    if (c < 0x80) o += (char)c;
    else if (c < 0x800) { o += (char)(0xC0 | c >> 6); o += (char)(0x80 | (c & 63)); }
    else if (c < 0x10000) { o += (char)(0xE0 | c >> 12); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); }
    else { o += (char)(0xF0 | c >> 18); o += (char)(0x80 | (c >> 12 & 63)); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); }
  }
  return o;
}
static wstring wide(const std::string& s) {
  wstring o;
  for (size_t i = 0; i < s.size();) {
    unsigned char b = s[i++]; int n = b < 0x80 ? 0 : b < 0xE0 ? 1 : b < 0xF0 ? 2 : 3;
    uint32_t c = n == 0 ? b : b & (0x3F >> n);
    while (n-- && i < s.size()) c = c << 6 | (s[i++] & 63);
    if (c >= 0x10000) { c -= 0x10000; o += (wchar_t)(0xD800 + (c >> 10)); o += (wchar_t)(0xDC00 + (c & 1023)); } else o += (wchar_t)c;
  }
  return o;
}
void loadSave(const wstring& path) {
  savePath = path; save = Save{};
  FILE* f = _wfopen(path.c_str(), L"rb"); if (!f) return;
  char buf[2048];
  while (fgets(buf, sizeof buf, f)) {
    std::string l = buf; while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) l.pop_back();
    size_t e = l.find('='); if (e == std::string::npos) continue;
    std::string k = l.substr(0, e), v = l.substr(e + 1); int n = std::max(0, atoi(v.c_str()));
    if (k == "coins") save.coins = std::min(n, 999999999); else if (k == "best") save.best = n;
    else if (k == "sled") save.sled = n & 3; else if (k == "deer") save.deer = n & 3;
    else if (k == "sleds") for (int i = 1; i < 4; i++) save.sleds[i] = n >> i & 1;
    else if (k == "deers") for (int i = 1; i < 4; i++) save.deers[i] = n >> i & 1;
    else if (k == "heal") save.items[Heal] = std::min(n, MAX_ITEMS); else if (k == "guard") save.items[Guard] = std::min(n, MAX_ITEMS);
    else if (k == "volley") save.items[Volley] = std::min(n, MAX_ITEMS); else if (k == "song") save.song = wide(v);
  }
  fclose(f);
  if (!save.sleds[save.sled]) save.sled = 0;
  if (!save.deers[save.deer]) save.deer = 0;
}
void persist() {
  if (savePath.empty()) return;
  // пишем во временный файл и подменяем: сбой посреди записи не испортит сохранение
  wstring tmp = savePath + L".tmp"; FILE* f = _wfopen(tmp.c_str(), L"wb"); if (!f) return;
  int a = 0, b = 0; for (int i = 0; i < 4; i++) { a |= save.sleds[i] << i; b |= save.deers[i] << i; }
  bool ok = fprintf(f, "coins=%d\nbest=%d\nsled=%d\ndeer=%d\nsleds=%d\ndeers=%d\nheal=%d\nguard=%d\nvolley=%d\nsong=%s\n", save.coins, save.best, save.sled, save.deer, a, b,
          save.items[0], save.items[1], save.items[2], utf8(save.song).c_str()) > 0;
  ok = fclose(f) == 0 && ok;
  if (ok) { _wremove(savePath.c_str()); _wrename(tmp.c_str(), savePath.c_str()); }
}

/* ---------- Мелочи ---------- */
static int vips() { return SLEDS[save.sled].vip + DEERS[save.deer].vip; }
static wstring coinWord(int n) {
  if (n % 100 > 10 && n % 100 < 15) return L"монет";
  return n % 10 == 1 ? L"монета" : n % 10 > 1 && n % 10 < 5 ? L"монеты" : L"монет";
}
void setView(float w, float h) {
  float d = h - H; W = w; H = h;
  if (!hasRun || d == 0) return;
  // дома стоят на нижней кромке, поэтому всё летающее сдвигаем вместе с ней
  S.y = clampf(S.y + d, 50, H - 60); S.boss.y += d; S.boss.ay += d;
  for (auto& o : S.gifts) o.y += d;
  for (auto& o : S.foes) { o.y += d; o.y0 += d; o.ty += d; }
  for (auto& o : S.items) o.y += d;
  for (auto& o : S.parts) o.y += d;
}
void say(float x, float y, const wstring& s, Col c, float size, float life, bool world) {
  if (!world) std::erase_if(S.labels, [&](const Label& t) { return !t.world && std::abs(t.y - y) <= 24 && std::abs(t.x - x) <= 60; });
  if (!s.empty()) S.labels.push_back({x, y, s, c, size, life, 0, world, false});
}
void burst(float x, float y, Col c, int n, float v) {
  while (n--) { float a = rnd(0, TAU), s = rnd(.2f, 1) * v; S.parts.push_back({x, y, std::cos(a) * s, std::sin(a) * s - 40, 0, rnd(.35f, .8f), rnd(1.5f, 3.6f), c}); }
}
static void earn(float x, float y, int n) {
  if (save.sled == 2) n += 2;
  n *= 1 + vips(); save.coins += n; persist();
  say(x, y, L"+" + to_wstring(n) + L" " + coinWord(n), 0xffc45e, 17, 1.1f, true);
}
int quotaFor(int n) { return std::min(30, 9 + n * 4); }
static Weather wxFor(int n, Weather prev) {
  if (n == 1 || isBoss(n)) return Clear;
  Weather w; do w = pick({Wind, Fog, Storm}); while (w == prev);
  return w;
}
bool won() { return S.boss.on ? S.boss.hp <= 0 : S.given >= S.quota; }
float force() {
  if (!hasRun) return 0;
  float f = S.wx == Wind ? S.windDir * (150 + 130 * std::sin(S.t * .5f)) : 0;
  if (S.boss.on && S.boss.act == BossAct::Blow) f += 380;
  return f;
}
void stepGift(Gift& q, float dt) {
  q.pushV += force() * dt; q.push += q.pushV * dt;  // снос ветром, для подсказки
  q.vy += 760 * dt; q.vx = q.vx * (1 - .25f * dt) + force() * dt;
}
float roofH(const House& o, float x) {
  if (x < o.x || x > o.x + o.w) return 0;
  return o.h + (o.gable ? o.rise * (1 - std::abs(x - o.x - o.w / 2) / (o.w / 2)) : 0);
}
wstring weatherText(Weather w) { return w == Wind ? L"ветер, подарки сносит" : w == Fog ? L"туман, дальних крыш не видно" : w == Storm ? L"метель, сани качает" : L"ясно"; }
wstring weatherHud() {
  float f = force();
  if (std::abs(f) > 40) return wstring(L"Ветер ") + (f > 0 ? L"→" : L"←") + (std::abs(f) > 220 ? L" сильный" : L"");
  return S.wx == Wind ? L"Ветер стих" : S.wx == Fog ? L"Туман" : S.wx == Storm ? L"Метель" : L"";
}
static wstring orderText(Order o) { return o == GoldOrder ? L"три золотые трубы" : o == RowOrder ? L"10 подарков без промаха" : L"не потерять ни одного сердца"; }
wstring orderHud() {
  if (S.order == GoldOrder) return L"золотые трубы " + to_wstring(std::min(3, S.golds)) + L" / 3";
  if (S.order == RowOrder) return L"без промаха " + to_wstring(S.orderDone ? 10 : S.row) + L" / 10";
  return S.lost ? L"сердце потеряно" : L"сохранить все сердца";
}
wstring perkText(int id) {
  if (id == PointsPerk) return L"Все улучшения уже собраны.";
  if (id == StarPerk) return L"Каждые " + to_wstring(starNeed(S.perks[StarPerk] + 1)) + L" звёзд сами доставляют подарок или бьют Вьюгу. Очков за звезду: " + to_wstring(2 * (2 + S.perks[StarPerk])) + L".";
  return PERKS[id].text;
}
static void checkOrder() {
  if (S.orderDone || !((S.order == GoldOrder && S.golds >= 3) || (S.order == RowOrder && S.row >= 10))) return;
  S.orderDone = true; say(W / 2, H * .24f, L"Заказ выполнен!", 0xffc45e, 28, 1.6f); audio::tone(784, .5f, audio::Sine, .15f, 400);
}

/* ---------- Город ---------- */
static House makeHouse(float x) {
  const float k = H / 600; House o;
  o.x = x; o.w = rnd(120, 215); o.h = rnd(80, 205 + std::min(40, S.night * 8)) * k; o.gable = chance(.55f); o.rise = o.gable ? rnd(34, 60) : 0;
  o.wall = pick<Col>({0x3a3560, 0x2f3f63, 0x4a3558, 0x2c4a5a, 0x51405a, 0x373a6b});
  int cols = (int)((o.w - 24) / 34), rows = std::min(9, (int)((o.h - 22) / 40)); float pad = (o.w - cols * 34) / 2;
  for (int r = 0; r < rows; r++) for (int c = 0; c < cols; c++) o.panes.push_back({pad + c * 34 + 9, 20.f + r * 40, chance(.42f), chance(.8f) ? 0xffc870u : 0xffe6b0u});
  o.ch.x = x + o.w * pick({.26f, .5f, .74f}); o.ch.top = roofH(o, o.ch.x) + 30;
  o.ch.want = chance(.68f); o.ch.gold = o.ch.want && chance(S.order == GoldOrder ? .28f : .13f);
  return o;
}
static void spawnHouses() { while (S.nextX < S.cam + W + 260) { S.houses.push_back(makeHouse(S.nextX)); S.nextX += S.houses.back().w + rnd(16, 70); } }
static void spawnFoe() {
  int kind = rndi(std::min(3, S.night)); float x = S.cam + W + 70; Foe e{};
  if (kind == 0) { float y = rnd(80, H * .55f); e = {FoeKind::Owl, x, y, 17}; e.y0 = y; e.p = rnd(0, TAU); }
  else if (kind == 1) {
    const House* o = &S.houses.back();
    for (auto& h : S.houses) if (h.x > S.cam + W * .8f) { o = &h; break; }
    float rx = o->x + 14; e = {FoeKind::Rocket, rx, H - roofH(*o, rx) - 8, 9}; e.ty = rnd(90, H * .45f);
  } else { e = {FoeKind::Cloud, x + 40, rnd(70, H * .4f), 34}; e.p = rnd(0, TAU); }
  S.foes.push_back(e);
}

/* ---------- Начало игры и ночи ---------- */
void newRun() {
  S = Run{}; hasRun = true; S.maxHp = S.hp = 3 + (save.deer == 2) + vips(); S.coins0 = save.coins; S.order = (Order)rndi(3); startNight();
}
void startNight() {
  S.night++; S.t = 0; S.given = 0; S.y = H * .3f; S.vy = 0; S.cool = S.twinT = S.shake = S.speed = S.cam = S.gate = 0; S.inv = 1.5f;
  S.shield = S.perks[Shield] + (save.sled == 1); S.foeT = 5; S.itemT = 3; S.nextX = W * .6f;
  S.houses.clear(); S.gifts.clear(); S.foes.clear(); S.items.clear(); S.parts.clear(); S.labels.clear();
  S.quota = quotaFor(S.night); S.wx = S.night == 1 ? Clear : S.nextWx; S.windDir = pick({-1.f, 1.f});
  S.golds = S.row = 0; S.lost = S.orderDone = false; S.boss = Boss{};
  if (isBoss(S.night)) { S.boss.on = true; S.boss.hp = S.boss.max = std::min(36, 14 + S.night * 2); S.boss.y = S.y; S.boss.dist = .1f; S.boss.wait = 3; }
  Order prev = S.order; do S.order = S.boss.on ? pick({RowOrder, WholeOrder}) : pick({GoldOrder, RowOrder, WholeOrder}); while (S.order == prev);
  mode = Mode::Play; up = false; spawnHouses();
  audio::play(audio::hasOwn() ? audio::OWN : S.boss.on ? audio::BOSS_SONG : (playlist = (playlist + 1) % audio::BOSS_SONG));
  say(W / 2, H * .82f, L"♪ " + audio::name(), 0xf3f0e6, 18, 3);
  wstring n = S.boss.on ? (S.night == FINAL_NIGHT && !S.endless ? L"Последняя вьюга" : L"Снежная вьюга")
                        : L"Ночь " + to_wstring(S.night) + (S.endless ? L"" : L" из " + to_wstring(FINAL_NIGHT));
  say(W / 2, H * .36f, n, 0xf3f0e6, 40, 2.6f);
  say(W / 2, H * .36f + 32, S.boss.on ? L"Каждое попадание в трубу ранит её" : S.wx != Clear ? L"Погода: " + weatherText(S.wx) : L"", 0xa9d8ff, 19, 2.6f);
  say(W / 2, H * .36f + 60, L"Заказ: " + orderText(S.order), 0xffc45e, 19, 2.6f);
}
void toMenu() { mode = Mode::Menu; hasRun = false; audio::preview = false; }
void togglePause() {
  if (mode == Mode::Play) { mode = Mode::Pause; up = false; audio::preview = false; }
  else if (mode == Mode::Pause) mode = Mode::Play;
}

/* ---------- Подарки ---------- */
static void throwGift(bool extra) {
  S.gifts.push_back({S.cam + sledX() - 24, S.y + 16, S.speed * .8f, 70 + std::max(0.f, S.vy) * .3f, 0, pick<Col>({0xe2483d, 0x4fb286, 0x5a9be0, 0xd97bc0}), extra});
  audio::tone(520, .12f, audio::Triangle, .1f, -260);
}
void drop() {
  if (mode != Mode::Play || S.cool > 0) return;
  throwGift(false); S.cool = .32f; if (S.perks[Twin]) S.twinT = .13f;
}
static void checkQuota() {
  if (!S.boss.on && S.given == S.quota) { say(W / 2, H * .3f, L"План выполнен!", 0x8fe0a8, 32, 1.6f); audio::tone(1046, .5f, audio::Sine, .15f); }
}
static void hitChimney(Chimney& c) {
  c.done = .001f; S.given++; S.total++; S.combo++; S.row++; S.topCombo = std::max(S.topCombo, S.combo); if (c.gold) S.golds++;
  int pts = (c.gold ? 30 : 10) * multOf(S.combo); S.score += pts; float y = H - c.top;
  say(c.x, y - 22, L"+" + to_wstring(pts), c.gold ? 0xffc45e : 0xf3f0e6, c.gold ? 28 : 22, .9f, true);
  earn(c.x, y - 48, c.gold ? 10 : 5 + rndi(6));
  burst(c.x, y, c.gold ? 0xffc45e : 0xffe9bd, c.gold ? 26 : 14, 150);
  static const int scale[] = {0, 2, 4, 7, 9, 12}; float f = 523 * std::pow(2.f, scale[S.combo % 6] / 12.f);
  audio::tone(f, .2f, audio::Sine, .2f); audio::tone(f * 1.5f, .3f, audio::Sine, .12f);
  checkOrder(); hitBoss(c.gold ? 2 : 1); checkQuota();
}
static void countStar(float x, float y) {
  if (!S.perks[StarPerk] || ++S.starN < starNeed(S.perks[StarPerk])) return;
  S.starN = 0; S.given++; S.total++; S.score += 10; earn(x, y + 14, 5);
  say(x, y - 24, S.boss.on ? L"Звёзды ранят Вьюгу!" : L"Звёздный подарок: +1", 0xffe08a, 22, 1.4f, true);
  burst(x, y, 0xffe08a, 28, 230); audio::tone(1046, .25f, audio::Sine, .15f, 500); hitBoss(1); checkQuota();
}
// почему подарок не попал: c — труба, в которую он всё-таки угодил (лишнюю)
static wstring missReason(const Gift& q, const Chimney* c) {
  if (c) return c->done > 0 ? L"Сюда уже доставили" : L"Здесь подарок не ждут";
  const Chimney* t = nullptr; float d = 190;
  for (auto& o : S.houses) if (o.ch.want && !(o.ch.done > 0) && std::abs(o.ch.x - q.x) < d) { t = &o.ch; d = std::abs(t->x - q.x); }
  if (!t) return L"Рядом нет трубы со стрелкой";
  float err = q.x - t->x; wstring side = err < 0 ? L"Недолёт" : L"Перелёт";
  if (std::abs(q.push) > 14 && std::abs(err - q.push) < std::abs(err) - 10) return side + L": снесло ветром " + (q.push > 0 ? L"→" : L"←");
  return side + (err < 0 ? L": бросайте позже" : L": бросайте раньше");
}
static void miss(const Gift& q, float y, const Chimney* c) {
  burst(q.x, y, 0xdfe6ff, 8, 90); audio::noise(.09f, .14f, 700);
  if (q.extra) return;
  S.row = 0; std::erase_if(S.labels, [](const Label& t) { return t.miss; });
  say(q.x, y - 18, missReason(q, c), 0xffd9a0, 18, 1.5f, true); S.labels.back().miss = true;
  if (S.combo >= 4) { say(q.x, y - 42, L"Серия прервана", 0xaab0d0, 16, 1.5f, true); S.labels.back().miss = true; }
  S.combo = S.perks[Bell] ? S.combo / 2 : 0;
}

/* ---------- Урон и способности ---------- */
static void finish(bool dawn);
void hurt(const wstring& why) {
  if (S.inv > 0) return;
  S.inv = 1.7f; S.shake = .35f; float x = S.cam + sledX();
  if (S.shield > 0) {
    S.shield--; burst(x, S.y, 0xa9d8ff, 26, 220); audio::tone(900, .3f, audio::Sine, .2f, -500);
    say(sledX() + 20, S.y - 62, L"Шар спас: " + lowerFirst(why), 0xa9d8ff, 20, 1.6f); return;
  }
  S.why = why; say(sledX() + 20, S.y - 62, why, 0xff9d92, 22, 1.6f);
  S.hp--; S.combo = 0; S.lost = true; burst(x, S.y, 0xe2483d, 22, 200); audio::noise(.3f, .4f, 500); audio::tone(180, .3f, audio::Saw, .15f, -110);
  if (S.hp <= 0) finish(false);
  else if (save.items[Heal]) say(W / 2, H * .8f, L"Аптечка: клавиша 1", 0xffc45e, 20, 2);
}
void useItem(int id) {
  if (mode != Mode::Play || id < 0 || id >= ITEM_COUNT || !save.items[id]) return;
  float x = S.cam + sledX(); auto note = [](const wchar_t* t, Col c) { say(sledX() + 20, S.y - 62, t, c, 22, 1.4f); };
  if (id == Heal) {
    if (S.hp >= S.maxHp) return note(L"Все сердца целы", 0xaab0d0);
    S.hp++; note(L"+1 сердце", 0xff9d92); burst(x, S.y, 0xff7d8a, 22, 170); audio::tone(520, .35f, audio::Sine, .2f, 400);
  } else if (id == Guard) { S.shield++; note(L"Щит готов", 0xa9d8ff); burst(x, S.y, 0xa9d8ff, 22, 170); audio::tone(700, .3f, audio::Sine, .2f, 200); }
  else {
    int n = 0; for (auto& o : S.houses) if (o.ch.want && !(o.ch.done > 0) && o.ch.x > S.cam && o.ch.x < S.cam + W) { hitChimney(o.ch); n++; }
    if (!n) return note(L"На экране нет труб со стрелкой", 0xaab0d0);
    note(L"Залп!", 0xffc45e); audio::noise(.3f, .2f, 1500);
  }
  save.items[id]--; persist();
}

/* ---------- Вьюга ---------- */
float bossX() { return mix(-10, sledX() - 72, S.boss.dist); }
void hitBoss(int n) {
  Boss& b = S.boss; if (!b.on || b.hp <= 0) return;
  b.hp = std::max(0, b.hp - n); b.dist = std::max(0.f, b.dist - .13f * n); b.flash = .25f; burst(S.cam + bossX(), b.y, 0xd9ecff, 12, 160);
  if (b.hp) return;
  b.act = BossAct::Dead; b.t = 0; for (auto& e : S.foes) e.dead = true; S.inv = 3;
  burst(S.cam + bossX(), b.y, 0xffffff, 60, 330); audio::noise(.8f, .35f, 1200); audio::tone(500, .9f, audio::Sine, .2f, -400);
  say(W / 2, H * .3f, L"Вьюга побеждена!", 0x8fe0a8, 34, 1.6f);
}
static void updateBoss(float dt) {
  Boss& b = S.boss; b.t += dt; b.flash -= dt; auto set = [&](BossAct a) { b.act = a; b.t = 0; if (a == BossAct::Idle) b.wait = rnd(1.6f, 2.8f); };
  if (b.act == BossAct::Dead) { if (b.t > 1.7f) finish(true); return; }
  b.y += (S.y - b.y) * std::min(1.f, dt * 1.6f); b.dist += dt * (.04f + S.night * .002f);
  if (b.dist >= 1) { b.dist = .3f; hurt(L"Догнала Вьюга"); if (mode != Mode::Play) return; }
  if (b.act == BossAct::Idle && b.t > b.wait) { b.turn = !b.turn; set(b.turn ? BossAct::Inhale : BossAct::Aim); b.ay = S.y; audio::tone(b.turn ? 160 : 420, .6f, audio::Sine, .12f, b.turn ? 200 : -120); }
  else if (b.act == BossAct::Inhale && b.t > .8f) { set(BossAct::Blow); audio::noise(1.7f, .2f, 600); }
  else if (b.act == BossAct::Aim && b.t > .8f) { S.foes.push_back({FoeKind::Ball, S.cam + bossX() + 40, b.ay, 13}); audio::tone(240, .2f, audio::Triangle, .2f, 300); set(BossAct::Idle); }
  else if (b.act == BossAct::Blow && b.t > 1.8f) set(BossAct::Idle);
}

/* ---------- Шаг игры ---------- */
void update(float dt) {
  S.t += dt; S.cool -= dt; S.inv -= dt; S.shake -= dt;
  S.speed = std::min(360.f, 205 + S.night * 14 + S.t * .55f) * (1 + vips() * .1f);
  S.cam += S.speed * dt; drift += force() * .5f * dt;
  if (S.twinT > 0 && (S.twinT -= dt) <= 0) throwGift(true);

  // сани
  const float f = 1 + S.perks[DeerPerk] * .22f + (save.deer == 1 ? .15f : 0);
  S.vy = clampf(S.vy + (up ? -980 : 720) * f * dt, -330 * f, 310 * f);
  const float sway = S.wx == Storm ? std::sin(S.t * 1.7f) * std::sin(S.t * .6f + 1) * 300 : 0;  // > 0 тянет вниз
  S.vy += sway * dt; S.y += S.vy * dt; if (S.y < 46) { S.y = 46; S.vy = std::max(0.f, S.vy); }
  const float px = S.cam + sledX(); spawnHouses();
  float floor = 26; wstring what = L"Задел землю";
  for (auto& o : S.houses) for (float d : {-36.f, 0.f, 52.f}) {
    float h = roofH(o, px + d); if (h > floor) { floor = h; what = L"Задел крышу"; }
    if (std::abs(px + d - o.ch.x) < o.ch.w / 2 && o.ch.top > floor) { floor = o.ch.top; what = L"Задел трубу"; }
  }
  if (S.y + 20 > H - floor) { S.y = H - floor - 20; S.vy = -340; hurt(what + (sway > 100 ? L": прижала метель" : L"")); if (mode != Mode::Play) return; }

  // подарки
  for (auto& q : S.gifts) {
    const float y0 = q.y; stepGift(q, dt); q.a += 4 * dt;
    if (int m = S.perks[Magnet]) {
      float d = 60 + m * 35.f; const Chimney* t = nullptr;
      for (auto& o : S.houses) if (o.ch.want && !(o.ch.done > 0) && q.y < H - o.ch.top && std::abs(o.ch.x - q.x) < d) { t = &o.ch; d = std::abs(t->x - q.x); }
      if (t) q.x += clampf(t->x - q.x, -1, 1) * 62 * m * dt;
    }
    q.x += q.vx * dt; q.y += q.vy * dt;
    for (auto& o : S.houses) {
      Chimney& c = o.ch; float top = H - c.top;
      if (std::abs(q.x - c.x) < c.w / 2 + 6 && y0 <= top && q.y >= top - 4) { q.dead = true; if (c.want && !(c.done > 0)) hitChimney(c); else miss(q, top, &c); break; }
      float r = roofH(o, q.x); if (r > 0 && q.y > H - r) { q.dead = true; miss(q, H - r, nullptr); break; }
    }
    if (!q.dead && q.y > H - 8) { q.dead = true; miss(q, H - 10, nullptr); }
  }
  if (S.boss.on) { updateBoss(dt); if (mode != Mode::Play) return; }

  // препятствия
  if (!(S.boss.on && S.boss.hp <= 0) && (S.foeT -= dt) <= 0) { spawnFoe(); S.foeT = rnd(1.5f, 3) * (S.boss.on ? 2 : 1) * std::max(.5f, 1.15f - S.night * .1f); }
  for (auto& e : S.foes) {
    if (e.dead) continue;
    float r = e.r; const wchar_t* why = L"Задел сову";
    switch (e.kind) {
      case FoeKind::Owl: e.x -= 75 * dt; e.p += dt * 2.6f; e.y = e.y0 + std::sin(e.p) * 34; break;
      case FoeKind::Cloud: e.x -= 18 * dt; e.p += dt; why = L"Влетел в тучу"; break;
      case FoeKind::Ball: e.x += (S.speed + 270) * dt; e.p += dt * 7; why = L"Попал снежок"; if (e.x > S.cam + W + 60) e.dead = true; break;
      case FoeKind::Rocket:
        e.t += dt; why = L"Задел ракету";
        if (e.st == RocketState::Wait) { r = 0; if (e.x < S.cam + W * .8f) { e.st = RocketState::Fuse; e.t = 0; } }
        else if (e.st == RocketState::Fuse) { r = 0; if (e.t > .7f) { e.st = RocketState::Fly; audio::tone(300, .5f, audio::Sine, .07f, 900); } }
        else if (e.st == RocketState::Fly) {
          e.y -= 330 * dt; S.parts.push_back({e.x, e.y + 12, rnd(-20, 20), 60, 0, .4f, 2.4f, 0xffb04a});
          if (e.y < e.ty) { e.st = RocketState::Boom; e.t = 0; for (Col c : {0xff7d6bu, 0xffd36bu, 0x8fd6ffu}) burst(e.x, e.y, c, 14, 240); audio::noise(.35f, .22f, 1400); }
        } else { r = 48; why = L"Попал под фейерверк"; if (e.t > .3f) e.dead = true; }
    }
    if (r > 0 && std::hypot((e.x - px - 8) * .72f, e.y - S.y) < r + 17) { hurt(why); if (mode != Mode::Play) return; }
  }

  // звёзды и какао
  if ((S.itemT -= dt) <= 0) {
    S.itemT = rnd(2.4f, 4.2f); float y = rnd(80, H * .5f), x = S.cam + W + 40;
    if (S.hp < S.maxHp && chance(.18f)) S.items.push_back({false, x, y, 0});
    else for (int i = 0; i < 4; i++) S.items.push_back({true, x + i * 42, y + std::sin(i * .9f) * 26, i * .6f});
  }
  for (auto& i : S.items) {
    i.p += dt * 4; if (std::hypot((i.x - px - 8) * .7f, i.y - S.y) >= 32) continue;
    i.dead = true;
    if (i.star) { S.score += 2 * (1 + S.perks[StarPerk]); burst(i.x, i.y, 0xffe08a, 5, 80); audio::tone(1320, .1f, audio::Sine, .08f); countStar(i.x, i.y); }
    else { S.hp = std::min(S.maxHp, S.hp + 1); say(i.x, i.y - 20, L"Какао: +1 сердце", 0xffc45e, 20, 1.1f, true); audio::tone(660, .3f, audio::Sine, .2f, 300); }
  }
  tickFx(dt);
  auto gone = [](const auto& o) { return o.dead || o.x <= S.cam - 260; };
  std::erase_if(S.gifts, gone); std::erase_if(S.foes, gone); std::erase_if(S.items, gone);
  std::erase_if(S.houses, [](const House& o) { return o.x <= S.cam - 260; });
  for (auto& o : S.houses) if (o.ch.done > 0) o.ch.done += dt;

  // ворота ставим так, чтобы сани долетели до них ровно к рассвету
  if (!S.boss.on && S.gate == 0 && NIGHT_LEN - S.t < 5) S.gate = S.cam + sledX() + S.speed * (NIGHT_LEN - S.t);
  if (S.gate > 0 ? S.cam + sledX() >= S.gate : S.t >= NIGHT_LEN) {
    if (S.gate > 0 && won()) for (Col c : {0xff7d6bu, 0xffd36bu, 0x8fd6ffu, 0x8fe0a8u}) burst(S.gate, S.y, c, 22, 340);
    finish(true);
  }
}
void tickFx(float dt) {
  for (auto& p : S.parts) { p.l += dt; p.x += p.vx * dt; p.y += p.vy * dt; p.vy += 190 * dt; }
  for (auto& t : S.labels) { t.l += dt; if (t.world) t.y -= 38 * dt; }
  std::erase_if(S.parts, [](const Part& p) { return p.l >= p.m; }); std::erase_if(S.labels, [](const Label& t) { return t.l >= t.m; });
}

/* ---------- Конец ночи, улучшения, магазин ---------- */
static void offerPerks(int left, int screen) {
  std::vector<int> pool; for (int i = 0; i < PERK_COUNT; i++) if (S.perks[i] < PERKS[i].max) pool.push_back(i);
  std::shuffle(pool.begin(), pool.end(), rng); if (pool.size() > 3) pool.resize(3);
  if (pool.empty()) pool.push_back(PointsPerk);  // всё уже собрано: вместо пустого списка даём очки
  choices = pool; picksLeft = left; perkScreen = screen; mode = Mode::Perk;
}
void pickPerk(int i) {
  if (mode != Mode::Perk || i < 0 || i >= (int)choices.size()) return;
  int id = choices[i]; if (id == PointsPerk) S.score += 200; else S.perks[id]++;
  if (id == Heart) { S.maxHp++; S.hp = S.maxHp; }
  if (picksLeft > 1) { guardT = .35f; offerPerks(picksLeft - 1, 1); } else startNight();
}
static bool record() { if (S.score <= save.best) return false; save.best = S.score; persist(); return true; }
static void finish(bool dawn) {
  up = false; guardT = .6f;
  if (dawn && won()) {
    if (S.order == WholeOrder && !S.lost) S.orderDone = true;
    lastBonus = std::max(0, S.given - S.quota) * 5 + S.hp * 10 + (S.boss.on ? 100 : 0); S.score += lastBonus;
    const float up4[] = {523, 659, 784, 1046}; for (int i = 0; i < 4; i++) audio::tone(up4[i], .35f, audio::Sine, .15f, 0, i * .11f);
    S.nextWx = wxFor(S.night + 1, S.wx);
    if (S.night == FINAL_NIGHT && !S.endless) {
      mode = Mode::Win; save.coins += PRIZE; persist(); newRecord = record();
      const float win[] = {523, 659, 784, 1046, 784, 1046, 1318}; for (int i = 0; i < 7; i++) audio::tone(win[i], .5f, audio::Sine, .15f, 0, .4f + i * .15f);
    } else offerPerks(S.orderDone ? 2 : 1, 0);
    return;
  }
  mode = Mode::Over; overDawn = dawn; newRecord = record();
  const float down[] = {392, 330, 262}; for (int i = 0; i < 3; i++) audio::tone(down[i], .4f, audio::Triangle, .15f, 0, i * .17f);
}
void flyOn() { if (mode != Mode::Win) return; S.endless = true; guardT = .35f; offerPerks(S.orderDone ? 2 : 1, 2); }
static void cash() { audio::tone(880, .12f, audio::Sine, .15f); audio::tone(1320, .25f, audio::Sine, .12f, 0, .09f); }
bool buySkin(bool sled, int i) {
  if (i < 0 || i > 3) return false;
  bool* own = sled ? save.sleds : save.deers; int price = (sled ? SLEDS : DEERS)[i].price;
  if (!own[i]) { if (save.coins < price) return false; save.coins -= price; own[i] = true; }
  (sled ? save.sled : save.deer) = i; persist(); cash(); return true;
}
bool buyItem(int i) {
  if (i < 0 || i >= ITEM_COUNT || save.items[i] >= MAX_ITEMS || save.coins < ITEMS[i].price) return false;
  save.coins -= ITEMS[i].price; save.items[i]++; persist(); cash(); return true;
}
