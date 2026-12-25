#include "audio.h"
#include <windows.h>
#include <mmsystem.h>
#include <cmath>
#include <cstdio>
#include <vector>
namespace audio {
bool preview = false;
static constexpr int RATE = 44100, FRAMES = 1024, BUFS = 4;
struct Voice { Wave w; bool noise; double f0, f1, phase = 0; float vol, cut = 0, lp = 0; int wait, pos = 0, len; unsigned seed = 1; };
struct Note { int n, d; };
struct Song { const wchar_t* name; float tempo; int bar; bool bells; const char* notes; std::vector<int> bass; std::vector<Note> steps; };
#define DECK "79:3 77:1 76:2 74:2 72:2 74:2 76:2 72:2 74:1 76:1 77:1 74:1 76:3 74:1 72:2 71:2 72:4 "
#define NIGHT2 "81:4 81:2 84:3 83:1 81:2 79:3 81:1 79:2 76:6 "
#define BELL4 "82:2 81:1 82:1 79:2 82:2 81:1 82:1 79:2 82:2 81:1 82:1 79:2 82:2 81:1 82:1 79:2 "
// Вся музыка в общественном достоянии. «нота:длина»: MIDI и длина в восьмых; bar — восьмых в такте, bass — по ноте на такт
static Song songs[SONG_COUNT] = {
  {L"Jingle Bells", .135f, 8, true,
   "76:2 76:2 76:4 76:2 76:2 76:4 76:2 79:2 72:3 74:1 76:8 77:2 77:2 77:3 77:1 77:2 76:2 76:2 76:1 76:1 76:2 74:2 74:2 76:2 74:4 79:4 "
   "76:2 76:2 76:4 76:2 76:2 76:4 76:2 79:2 72:3 74:1 76:8 77:2 77:2 77:3 77:1 77:2 76:2 76:2 76:1 76:1 79:2 79:2 77:2 74:2 72:8",
   {48, 48, 48, 48, 53, 48, 50, 55, 48, 48, 48, 48, 53, 48, 55, 48}, {}},
  {L"В лесу родилась ёлочка", .15f, 8, true,
   "76:2 76:2 74:2 76:2 72:2 67:2 67:2 67:2 76:2 76:2 77:2 74:2 79:6 67:2 69:2 69:2 77:2 77:2 76:2 74:2 72:2 67:2 76:2 76:2 74:2 76:2 72:6 67:2",
   {48, 48, 50, 55, 53, 48, 55, 48}, {}},
  {L"We Wish You a Merry Christmas", .17f, 6, true,
   "72:2 72:1 74:1 72:1 71:1 69:2 69:2 69:2 74:2 74:1 76:1 74:1 72:1 71:2 67:2 67:2 76:2 76:1 77:1 76:1 74:1 72:2 69:2 67:1 67:1 69:2 74:2 71:2 72:4 67:2 "
   "72:2 72:2 72:2 71:4 71:2 72:2 71:2 69:2 67:4 74:2 76:2 74:2 72:2 79:2 67:2 67:1 67:1 69:2 74:2 71:2 72:4 67:2",
   {48, 53, 50, 55, 52, 53, 55, 48, 48, 55, 50, 55, 48, 48, 55, 48}, {}},
  {L"Deck the Halls", .14f, 8, true,
   DECK DECK "74:3 76:1 77:2 74:2 76:3 77:1 79:2 74:2 76:1 78:1 79:2 81:1 83:1 84:2 83:2 81:2 79:4 "
   "79:3 77:1 76:2 74:2 72:2 74:2 76:2 72:2 81:1 81:1 81:1 81:1 79:3 77:1 76:2 74:2 72:4",
   {48, 48, 55, 48, 48, 48, 55, 48, 55, 48, 48, 55, 48, 48, 53, 48}, {}},
  {L"Тихая ночь", .19f, 6, false,
   "79:3 81:1 79:2 76:6 79:3 81:1 79:2 76:6 86:4 86:2 83:6 84:4 84:2 79:6 " NIGHT2 NIGHT2
   "86:4 86:2 89:3 86:1 83:2 84:6 88:6 84:2 79:2 76:2 79:3 77:1 74:2 72:12",
   {48, 48, 48, 48, 55, 55, 48, 48, 53, 53, 48, 48, 53, 53, 48, 48, 55, 55, 48, 48, 48, 55, 48, 48}, {}},
  {L"Щедрик", .15f, 6, false, BELL4 BELL4 BELL4 BELL4, {55, 53, 51, 50, 55, 53, 51, 50, 43, 41, 39, 38, 43, 41, 39, 38}, {}}};

static CRITICAL_SECTION lock; static bool ready = false; static volatile bool quit = false;
static HWAVEOUT dev = nullptr; static HANDLE wake = nullptr, thread = nullptr; static WAVEHDR hdr[BUFS]; static short pcm[BUFS][FRAMES];
static std::vector<Voice> voices; static int now = 0, step = 0; static double untilStep = 0; static bool isMuted = false, musicOn = false;
static bool own = false, ownPlaying = false; static std::wstring ownTitle;

static volatile float lastLevel = 0;
float level() { return lastLevel; }
static void parse() {
  for (auto& s : songs) {
    if (!s.steps.empty()) continue;
    for (const char* p = s.notes; *p;) {
      int n = 0, d = 0, used = 0; if (sscanf(p, "%d:%d%n", &n, &d, &used) != 2) break;
      s.steps.push_back({n, d}); for (int i = 1; i < d; i++) s.steps.push_back({0, 0});
      p += used; while (*p == ' ') p++;
    }
  }
}
int songSteps(int i, int& expected) { parse(); expected = songs[i].bar * (int)songs[i].bass.size(); return (int)songs[i].steps.size(); }

static void add(Wave w, bool nz, double f, double slide, float d, float v, float cut, int wait) {
  if (voices.size() > 90) return;
  Voice o{}; o.w = w; o.noise = nz; o.f0 = f; o.f1 = std::max(30.0, f + slide); o.vol = v; o.cut = cut; o.wait = wait; o.len = (int)(d * RATE); o.seed = GetTickCount() | 1; voices.push_back(o);
}
static void musicStep(int wait) {
  const Song& m = songs[now]; int i = step % (int)m.steps.size(), k = i % m.bar, b = m.bass[i / m.bar]; auto hz = [](int n) { return 440 * std::pow(2.0, (n - 69) / 12.0); };
  if (m.steps[i].n) { float d = std::max(.5f, m.steps[i].d * m.tempo * 1.3f); add(Sine, false, hz(m.steps[i].n), 0, d, .075f, 0, wait); add(Sine, false, hz(m.steps[i].n + 12), 0, d / 2, .022f, 0, wait); }
  if (m.bar == 8 ? k % 4 == 0 : k % 2 == 0) add(Triangle, false, hz(k ? b + 7 : b), 0, .3f, .07f, 0, wait);
  if (m.bells && i % 2 == 0) add(Square, false, 5200, 0, .04f, .006f, 0, wait);
  step++;
}
static void fill(short* out) {
  float mixed[FRAMES] = {};
  EnterCriticalSection(&lock);
  if (musicOn && now < SONG_COUNT) { while (untilStep < FRAMES) { musicStep((int)untilStep); untilStep += songs[now].tempo * RATE; } untilStep -= FRAMES; } else untilStep = 0;
  for (auto& v : voices) {
    for (int i = 0; i < FRAMES && v.pos < v.len; i++) {
      if (v.wait > 0) { v.wait--; continue; }
      float t = (float)v.pos / RATE, k = (float)v.pos / v.len, s;
      if (v.noise) { v.seed = v.seed * 1664525u + 1013904223u; float x = ((v.seed >> 16) / 32768.f - 1) * (1 - k); v.lp += (x - v.lp) * std::min(1.f, 6.2832f * v.cut / RATE); s = v.lp * v.vol; }
      else {
        v.phase += (v.f0 == v.f1 ? v.f0 : v.f0 * std::pow(v.f1 / v.f0, (double)k)) / RATE; v.phase -= std::floor(v.phase); float p = (float)v.phase;
        s = v.w == Sine ? std::sin(p * 6.2831853f) : v.w == Triangle ? 4 * std::abs(p - .5f) - 1 : v.w == Saw ? 2 * p - 1 : p < .5f ? 1.f : -1.f;
        s *= t < .006f ? v.vol * t / .006f : v.vol * std::pow(.0008f / v.vol, k);
      }
      mixed[i] += s; v.pos++;
    }
  }
  std::erase_if(voices, [](const Voice& v) { return v.pos >= v.len; });
  float gain = isMuted ? 0 : .55f;
  LeaveCriticalSection(&lock);
  float top = 0; for (float v : mixed) top = std::max(top, std::abs(v * gain));
  lastLevel = top;
  for (int i = 0; i < FRAMES; i++) out[i] = (short)(std::tanh(mixed[i] * gain) * 32000);
}
static DWORD WINAPI run(void*) {
  while (!quit) {
    for (int i = 0; i < BUFS; i++) if (hdr[i].dwFlags & WHDR_DONE || !(hdr[i].dwFlags & WHDR_INQUEUE)) { fill(pcm[i]); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
    WaitForSingleObject(wake, 100);
  }
  return 0;
}
void init() {
  parse(); InitializeCriticalSection(&lock); wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  WAVEFORMATEX f{WAVE_FORMAT_PCM, 1, RATE, RATE * 2, 2, 16, 0};
  ready = true;
  if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)wake, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { dev = nullptr; return; }  // нет звуковой карты: играем молча
  for (int i = 0; i < BUFS; i++) { hdr[i] = {}; hdr[i].lpData = (LPSTR)pcm[i]; hdr[i].dwBufferLength = sizeof pcm[i]; waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); }
  thread = CreateThread(nullptr, 0, run, nullptr, 0, nullptr);
}
void shutdown() {
  dropOwn(); if (!dev) return;
  quit = true; SetEvent(wake); WaitForSingleObject(thread, 1000); waveOutReset(dev);
  for (auto& h : hdr) waveOutUnprepareHeader(dev, &h, sizeof(WAVEHDR));
  waveOutClose(dev); dev = nullptr;
}
struct Hold { Hold() { EnterCriticalSection(&lock); } ~Hold() { LeaveCriticalSection(&lock); } };
void tone(float f, float d, Wave w, float v, float slide, float delay) { if (!dev) return; Hold h; add(w, false, f, slide, d, v, 0, (int)(delay * RATE)); }
void noise(float d, float v, float cut) { if (!dev) return; Hold h; add(Sine, true, 100, 0, d, v, cut, 0); }

static bool mci(const std::wstring& c) { return mciSendStringW(c.c_str(), nullptr, 0, nullptr) == 0; }
void play(int i) {
  if (!ready) { now = i; return; }
  Hold h; now = i; step = 0; untilStep = 0; if (i == OWN && own) { mci(L"seek own to start"); ownPlaying = false; }
}
void skip() { play((now + 1) % (SONG_COUNT + (own ? 1 : 0))); }
std::wstring name() { return now == OWN ? ownTitle : songs[now].name; }
bool muted() { return isMuted; }
void toggleMute() { isMuted = !isMuted; }
bool hasOwn() { return own; }
std::wstring ownName() { return ownTitle; }
bool openOwn(const std::wstring& path) {
  dropOwn();
  if (path.empty() || path.find(L'"') != std::wstring::npos || GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return false;
  if (!mci(L"open \"" + path + L"\" type mpegvideo alias own")) return false;
  mci(L"setaudio own volume to 500"); own = true; ownPlaying = false;
  size_t s = path.find_last_of(L"\\/"); ownTitle = s == std::wstring::npos ? path : path.substr(s + 1);
  size_t d = ownTitle.find_last_of(L'.'); if (d != std::wstring::npos && d) ownTitle.resize(d);
  if (ownTitle.size() > 34) ownTitle.resize(34);
  return true;
}
void dropOwn() { if (own) mci(L"close own"); own = ownPlaying = false; if (now == OWN) play(0); }
void sync(bool playing, bool paused, bool songScreen) {
  if (!ready) return;
  { Hold h; musicOn = playing || (paused && preview); }
  bool on = own && now == OWN && !isMuted && (playing || (preview && (paused || songScreen)));
  if (on == ownPlaying) return;
  if (on) mci(L"play own repeat"); else if (own) mci(L"pause own");
  ownPlaying = on;
}
}
