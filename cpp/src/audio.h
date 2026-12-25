// Звук: собственный синтезатор (эффекты и мелодии) и песня игрока через системный проигрыватель.
#pragma once
#include <string>
namespace audio {
enum Wave { Sine, Triangle, Saw, Square };
constexpr int SONG_COUNT = 6, BOSS_SONG = 5, OWN = 6;
extern bool preview;  // играть и вне полёта, чтобы песню можно было послушать
void init();
void shutdown();
void tone(float freq, float dur, Wave w, float vol, float slide = 0, float delay = 0);
void noise(float dur, float vol, float cutoff);
void play(int song);
void skip();
std::wstring name();
bool muted();
void toggleMute();
bool openOwn(const std::wstring& path);
void dropOwn();
bool hasOwn();
std::wstring ownName();
void sync(bool playing, bool paused, bool songScreen);  // вызывать каждый кадр
float level();                                            // громкость последнего звукового блока, для проверки
int songSteps(int song, int& expected);                  // для проверки нот
}
