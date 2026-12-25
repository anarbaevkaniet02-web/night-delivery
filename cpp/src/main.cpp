// Окно, ввод и главный цикл.
#include "audio.h"
#include "draw.h"
#include "gfx.h"
#include "ui.h"
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <d2d1.h>
#include <d2d1helper.h>
#include <algorithm>
static HWND wnd; static ID2D1HwndRenderTarget* rt; static float K = 1; static bool mouseUp = false; static WINDOWPLACEMENT before;
static void layout() { RECT r; GetClientRect(wnd, &r); if (r.right < 1 || r.bottom < 1) return; float a = (float)r.right / r.bottom, h = std::max(600.f, 960 / a); K = r.bottom / h; setView(h * a, h); }
static bool makeTarget() {
  if (rt) return true;
  RECT r; GetClientRect(wnd, &r);
  auto p = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(), 96, 96);
  if (FAILED(gfx::factory()->CreateHwndRenderTarget(p, D2D1::HwndRenderTargetProperties(wnd, D2D1::SizeU(std::max(1L, r.right), std::max(1L, r.bottom))), &rt))) { rt = nullptr; return false; }
  gfx::target(rt); return true;
}
static void fullscreen() {
  DWORD st = GetWindowLongW(wnd, GWL_STYLE);
  if (st & WS_OVERLAPPEDWINDOW) {
    MONITORINFO m{}; m.cbSize = sizeof m; before.length = sizeof before; GetWindowPlacement(wnd, &before); GetMonitorInfoW(MonitorFromWindow(wnd, MONITOR_DEFAULTTONEAREST), &m); SetWindowLongW(wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW);
    SetWindowPos(wnd, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
  } else { SetWindowLongW(wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(wnd, &before); SetWindowPos(wnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
}
static void chooseSong() {
  wchar_t f[MAX_PATH] = L""; OPENFILENAMEW o{}; o.lStructSize = sizeof o; o.hwndOwner = wnd; o.lpstrFile = f; o.nMaxFile = MAX_PATH; o.lpstrFilter = L"Музыка\0*.mp3;*.wav;*.wma;*.m4a;*.aac\0Все файлы\0*.*\0"; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
  if (!GetOpenFileNameW(&o)) return;
  if (audio::openOwn(f)) { save.song = f; songNote = L"Готово, песня выбрана."; audio::play(audio::OWN); audio::preview = true; }
  else { save.song.clear(); songNote = L"Этот файл не воспроизводится. Попробуйте MP3 или WAV."; }
  persist();
}
static void press(int id) {
  if (id == B_NONE || (guardT > 0 && mode != Mode::Play)) return;
  if (id >= B_DEER) buySkin(false, id - B_DEER); else if (id >= B_SLED) buySkin(true, id - B_SLED); else if (id >= B_BUYITEM) buyItem(id - B_BUYITEM); else if (id >= B_PERK) pickPerk(id - B_PERK); else if (id >= B_ITEM) useItem(id - B_ITEM);
  else switch (id) {
    case B_START: case B_AGAIN: newRun(); break;
    case B_SHOP: hasRun = false; mode = Mode::Shop; break;
    case B_SONG: songNote.clear(); mode = Mode::Song; break;
    case B_MENU: toMenu(); break; case B_QUIT: DestroyWindow(wnd); break; case B_CONTINUE: case B_PAUSE: togglePause(); break; case B_MUTE: audio::toggleMute(); break; case B_FLYON: flyOn(); break;
    case B_NEXTSONG: audio::skip(); audio::preview = true; break; case B_PICKFILE: chooseSong(); break;
    case B_LISTEN: audio::preview = !audio::preview; if (audio::preview) audio::play(audio::OWN); break;
    case B_DROPSONG: audio::preview = false; audio::dropOwn(); save.song.clear(); persist(); songNote = L"Снова играют обычные мелодии."; break;
  }
}
static void key(WPARAM k, bool repeat) {
  if (k == VK_F11) { if (!repeat) fullscreen(); return; }
  if (mode == Mode::Play) {
    if (k == VK_SPACE || k == VK_UP || k == 'W') { up = true; return; }
    if (repeat) return;
    if (k == VK_DOWN || k == VK_RETURN || k == 'S') return drop();
    if (k >= '1' && k <= '3') return useItem((int)k - '1');
    if (k >= VK_NUMPAD1 && k <= VK_NUMPAD3) return useItem((int)k - VK_NUMPAD1);
  } else {
    if (k == VK_TAB) return moveFocus(GetKeyState(VK_SHIFT) < 0 ? -1 : 1);
    if (k == VK_DOWN || k == VK_RIGHT) return moveFocus(1);
    if (k == VK_UP || k == VK_LEFT) return moveFocus(-1);
    if (repeat) return;
    if (k == VK_RETURN || k == VK_SPACE) return press(focusedButton());
    if (k == VK_ESCAPE && (mode == Mode::Shop || mode == Mode::Song)) return toMenu();
  }
  if (repeat) return;
  if (k == VK_ESCAPE || k == 'P') togglePause();
  if (k == 'M') audio::toggleMute();
  if (k == 'N' && (mode == Mode::Play || mode == Mode::Pause)) { audio::skip(); if (mode == Mode::Pause) audio::preview = true; else say(W / 2, H * .82f, L"♪ " + audio::name(), 0xf3f0e6, 18, 2); }
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SIZE: if (w != SIZE_MINIMIZED) { if (rt) rt->Resize(D2D1::SizeU(LOWORD(l), HIWORD(l))); if (wnd) layout(); } return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize = {760, 520}; return 0;
    case WM_ACTIVATE: if (LOWORD(w) == WA_INACTIVE && mode == Mode::Play) togglePause(); return 0;
    case WM_KEYDOWN: key(w, l & (1 << 30)); return 0;
    case WM_SYSKEYDOWN: if (w == VK_RETURN) { if (!(l & (1 << 30))) fullscreen(); return 0; } break;
    case WM_SYSCHAR: if (w == VK_RETURN) return 0; break;
    case WM_KEYUP: if (w == VK_SPACE || w == VK_UP || w == 'W') up = false; return 0;
    case WM_MOUSEMOVE: mouseX = GET_X_LPARAM(l) / K; mouseY = GET_Y_LPARAM(l) / K; return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: {
      mouseX = GET_X_LPARAM(l) / K; mouseY = GET_Y_LPARAM(l) / K; int b = hitButton(mouseX, mouseY);
      if (b) press(b); else if (mode == Mode::Play) { if (mouseX < W / 2) { up = mouseUp = true; SetCapture(h); } else drop(); }
      return 0; }
    case WM_LBUTTONUP: if (mouseUp) { up = mouseUp = false; ReleaseCapture(); } return 0;
  }
  return DefWindowProcW(h, m, w, l);
}
int WINAPI wWinMain(HINSTANCE in, HINSTANCE, PWSTR, int) {
  SetProcessDPIAware(); CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH); std::wstring dir = exe; dir.resize(dir.find_last_of(L'\\') + 1); loadSave(dir + L"save.txt");
  audio::init(); if (!save.song.empty()) audio::openOwn(save.song);
  WNDCLASSEXW c{}; c.cbSize = sizeof c; c.lpfnWndProc = proc; c.hInstance = in; c.lpszClassName = L"NightDelivery"; c.hCursor = LoadCursorW(nullptr, (LPCWSTR)IDC_ARROW); c.hIcon = LoadIconW(nullptr, (LPCWSTR)IDI_APPLICATION); RegisterClassExW(&c);
  wnd = CreateWindowExW(0, c.lpszClassName, L"Ночная доставка", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1280, 760, nullptr, nullptr, in, nullptr);
  if (!wnd) return 1;
  layout(); ShowWindow(wnd, SW_SHOWMAXIMIZED);
  LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a);
  for (MSG m;;) {
    while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) { persist(); audio::shutdown(); return 0; } TranslateMessage(&m); DispatchMessageW(&m); }
    QueryPerformanceCounter(&b); float dt = std::min(.033f, (float)(b.QuadPart - a.QuadPart) / f.QuadPart); a = b; clockT += dt; guardT -= dt;
    if (mode == Mode::Play) update(dt); else if (hasRun && mode != Mode::Pause) tickFx(dt);
    if (mode == Mode::Win && rnd(0, 1) < dt * 2.5f) { const Col cs[] = {0xff7d6b, 0xffd36b, 0x8fd6ff, 0x8fe0a8, 0xd9a5ff}; burst(S.cam + rnd(.1f, .9f) * W, rnd(.1f, .5f) * H, cs[(int)rnd(0, 4.99f)], 34, 260); }
    audio::sync(mode == Mode::Play, mode == Mode::Pause, mode == Mode::Song);
    if (IsIconic(wnd) || !makeTarget()) { Sleep(20); continue; }
    gfx::begin(K); drawScene(); drawUi(); if (!gfx::end()) { gfx::target(nullptr); rt->Release(); rt = nullptr; }
    if (rt && (rt->CheckWindowState() & D2D1_WINDOW_STATE_OCCLUDED)) Sleep(20);
  }
}
