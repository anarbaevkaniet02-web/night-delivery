// Состояние и правила игры. Здесь нет ни графики, ни Windows, поэтому логику можно проверять отдельно.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

using Col = uint32_t;  // 0xRRGGBB
constexpr float TAU = 6.2831853f;

enum class Mode { Menu, Play, Pause, Perk, Over, Win, Shop, Song };
enum Weather { Clear, Wind, Fog, Storm };
enum Order { GoldOrder, RowOrder, WholeOrder };
enum PerkId { Heart, Magnet, Twin, Scope, Shield, Bell, DeerPerk, StarPerk, PERK_COUNT, PointsPerk = PERK_COUNT };
enum ItemId { Heal, Guard, Volley, ITEM_COUNT };
enum class FoeKind { Owl, Rocket, Cloud, Ball };
enum class RocketState { Wait, Fuse, Fly, Boom };
enum class BossAct { Idle, Inhale, Blow, Aim, Dead };

struct Chimney { float x = 0, w = 38, top = 0, done = 0; bool want = false, gold = false; };
struct Pane { float x, y; bool on; Col hue; };
struct House { float x, w, h, rise; bool gable; Col wall; std::vector<Pane> panes; Chimney ch; };
struct Gift { float x, y, vx, vy, a; Col c; bool extra; float pushV = 0, push = 0; bool dead = false; };
struct Foe {
  FoeKind kind; float x, y, r; float y0 = 0, ty = 0, p = 0, t = 0;
  RocketState st = RocketState::Wait; bool dead = false;
};
struct Pickup { bool star; float x, y, p; bool dead = false; };
struct Part { float x, y, vx, vy, l, m, r; Col c; };
struct Label { float x, y; std::wstring s; Col c; float size, m, l; bool world, miss; };
struct Boss {
  bool on = false, turn = false; int hp = 0, max = 0;
  float y = 0, ay = 0, dist = 0, t = 0, wait = 0, flash = 0; BossAct act = BossAct::Idle;
};

struct Run {
  int night = 0, score = 0, combo = 0, topCombo = 0, total = 0, given = 0, quota = 0;
  int perks[PERK_COUNT] = {}, starN = 0, maxHp = 3, hp = 3, coins0 = 0, shield = 0;
  int golds = 0, row = 0; bool lost = false, orderDone = false, endless = false;
  Order order = WholeOrder; Weather wx = Clear, nextWx = Clear; float windDir = 1;
  float cam = 0, y = 200, vy = 0, t = 0, speed = 0, cool = 0, twinT = 0, inv = 0, shake = 0, foeT = 0, itemT = 0, nextX = 0, gate = 0;
  Boss boss; std::wstring why;
  std::vector<House> houses; std::vector<Gift> gifts; std::vector<Foe> foes;
  std::vector<Pickup> items; std::vector<Part> parts; std::vector<Label> labels;
};

struct Skin { const wchar_t *name, *text; int price; bool vip; Col a, b, c, d; };  // сани: корпус, отделка; олени: шерсть, ноги, дальние ноги, рога
struct ItemDef { const wchar_t *icon, *name, *text; int price; };
struct PerkDef { const wchar_t *icon, *name, *text; int max; };
extern const Skin SLEDS[4], DEERS[4];
extern const ItemDef ITEMS[ITEM_COUNT];
extern const PerkDef PERKS[PERK_COUNT];
constexpr int MAX_ITEMS = 5, FINAL_NIGHT = 9, PRIZE = 500;
constexpr float NIGHT_LEN = 60;

struct Save { int coins = 0, best = 0, sled = 0, deer = 0; bool sleds[4] = {true}, deers[4] = {true}; int items[ITEM_COUNT] = {}; std::wstring song; };

extern Save save;
extern Run S;
extern bool hasRun, up;
extern Mode mode;
extern float W, H, clockT, guardT, drift;
// данные для экранов выбора и итогов
extern std::vector<int> choices;
extern int picksLeft, lastBonus, perkScreen;  // perkScreen: 0 — после ночи, 1 — второе улучшение, 2 — после финала
extern bool overDawn, newRecord;

float rnd(float a, float b);
inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline float sledX() { return W * .24f; }
inline bool isBoss(int n) { return n % 3 == 0; }
inline int multOf(int c) { return 1 + c / 4 > 6 ? 6 : 1 + c / 4; }
inline int starNeed(int lvl) { return 12 - lvl * 2; }

void loadSave(const std::wstring& path);
void persist();
void setView(float w, float h);
void newRun();
void startNight();
void update(float dt);
void tickFx(float dt);
void drop();
void useItem(int id);
void togglePause();
void toMenu();
void pickPerk(int i);
void flyOn();
bool buySkin(bool sled, int i);
bool buyItem(int i);
bool won();
float force();
float roofH(const House& o, float x);
void stepGift(Gift& q, float dt);
void burst(float x, float y, Col c, int n, float v);
void say(float x, float y, const std::wstring& s, Col c, float size, float life, bool world = false);
void hitBoss(int n);
void hurt(const std::wstring& why);
float bossX();
int quotaFor(int n);
std::wstring perkText(int id);
std::wstring orderHud();
std::wstring weatherHud();
std::wstring weatherText(Weather w);
std::wstring lowerFirst(std::wstring s);
