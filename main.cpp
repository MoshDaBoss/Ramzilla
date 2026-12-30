#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <mmsystem.h>
#include <shellapi.h>
#include <shlobj.h>
#include <string>
using namespace std;
enum Pose {
  Idle,
  Blink,
  Walk,
  Run,
  Sit,
  Look,
  Drowsy,
  Sleeping,
  Wake,
  Happy,
  Angry,
  Curious,
  Surprise,
  Roar,
  Charge,
  Breath,
  Eat,
  Drag,
  Fall,
  Land,
  Toast,
  Puff,
  Party
};
constexpr int offsets[] = {0,  4,  7,  13, 19, 23, 27, 31, 35, 39,  43,  47,
                           50, 53, 57, 63, 69, 75, 79, 82, 85, 102, 106, 112};
int band(int p, int old) {
  int level = p >= 90 ? 3 : p >= 75 ? 2 : p >= 50 ? 1 : 0;
  if (level < old && p >= (old == 3 ? 87 : old == 2 ? 72 : 47))
    return old;
  return level;
}
HWND win;
HINSTANCE app;
NOTIFYICONDATA tray{sizeof(tray)};
struct Settings {
  int done = 0, size = 128, wander = 1, top = 1, ram = 1, fullscreen = 1,
      sound = 0, volume = 50, atomic = 1, start = 0;
  wchar_t name[32] = L"Ramzilla";
} cfg;
wstring file;
void settings(bool save) {
  if (save)
    WritePrivateProfileStruct(L"Pet", L"v1", &cfg, sizeof(cfg), file.c_str());
  else {
    Settings tmp;
    if (GetPrivateProfileStruct(L"Pet", L"v1", &tmp, sizeof(tmp),
                                file.c_str()) &&
        (tmp.size == 64 || tmp.size == 128 || tmp.size == 192)) {
      cfg = tmp;
      cfg.name[31] = 0;
    }
  }
}
const BYTE *atlas;
const DWORD *palette;
Pose state;
int frame, px, py, n, dir = 1, velocity, pressure, hearts;
POINT down, origin;
bool held, hidden, paused, menuOpen, nearby, testing;
ULONGLONG tick, nextWalk, nextAction, nextBlink, nextRam, nextFire, lastClick,
    lastInput, until;
int randomSec(int a, int b) { return 1000 * (a + rand() % (b - a + 1)); }
void enter(Pose p, int ms = 0) {
  if (p == Idle && (nextAction == 0 || tick >= nextAction))
    nextAction = tick + randomSec(5, 20);
  if (p == Idle && (!nextWalk || state == Walk || state == Run ||
                    state == Party || state == Wake || state == Land))
    nextWalk = tick + randomSec(3, 6);
  state = p;
  frame = 0;
  until = ms ? tick + ms : 0;

  if (p == Fall)
    velocity = 0;
  if (cfg.sound && (p == Happy || p == Roar || p == Puff)) {
    static struct Wave {
      char riff[4] = {'R', 'I', 'F', 'F'};
      DWORD len = 1636;
      char fmt[8] = {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '};
      DWORD size = 16;
      WORD type = 1, ch = 1;
      DWORD rate = 8000, bytes = 8000;
      WORD align = 1, bits = 8;
      char data[4] = {'d', 'a', 't', 'a'};
      DWORD count = 1600;
      BYTE samples[1600];
    } wave;
    PlaySound(nullptr, nullptr, 0);
    for (int i = 0; i < 1600; i++)
      wave.samples[i] =
          BYTE(128 + clamp(cfg.volume, 0, 100) * (1 - i / 1600.) *
                         sin(i * (p == Roar ? .12 : .55) - .00004 * i * i));
    PlaySound((LPCWSTR)&wave, nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
  }
}
MONITORINFO monitor(POINT pt) {
  MONITORINFO m{sizeof(m)};
  GetMonitorInfo(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), &m);
  return m;
}
MONITORINFO current() { return monitor({px + n / 2, py + n / 2}); }
void fit(bool floor = true) {
  auto r = current().rcWork;
  px = clamp<int>(px, r.left, max(r.left, r.right - n));
  py = floor ? r.bottom - n : clamp<int>(py, r.top, max(r.top, r.bottom - n));
}
bool fullscreen() {
  HWND h = GetForegroundWindow();
  RECT r;
  auto m = current().rcMonitor;
  wchar_t c[80] = {};
  GetClassName(h, c, 80);
  return h && h != win && h != GetDesktopWindow() && h != GetShellWindow() &&
         wcscmp(c, L"WorkerW") && GetWindowRect(h, &r) && r.left <= m.left &&
         r.top <= m.top && r.right >= m.right && r.bottom >= m.bottom;
}
struct Canvas {
  HDC dc = CreateCompatibleDC(nullptr);
  HBITMAP bmp;
  HGDIOBJ old;
  DWORD *bits;
  int w, h;
  Canvas(int width, int height) : w(width), h(height) {
    BITMAPINFO info{};
    auto &b = info.bmiHeader;
    b.biSize = sizeof(b);
    b.biWidth = w;
    b.biHeight = -h;
    b.biPlanes = 1;
    b.biBitCount = 32;
    bmp =
        CreateDIBSection(dc, &info, DIB_RGB_COLORS, (void **)&bits, nullptr, 0);
    old = SelectObject(dc, bmp);
    if (bits)
      ZeroMemory(bits, w * h * 4);
  }
  ~Canvas() {
    SelectObject(dc, old);
    DeleteObject(bmp);
    DeleteDC(dc);
  }
  void rect(int x, int y, int a, int b, DWORD color) {
    for (int j = max(y, 0); j < min(y + b, h); j++)
      fill(bits + j * w + clamp(x, 0, w), bits + j * w + clamp(x + a, 0, w),
           color);
  }
  void text(int x, int y, int width, int height, LPCWSTR str, COLORREF col) {
    HFONT f = CreateFont(-height, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0,
                         0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    auto prev = SelectObject(dc, f);
    SetTextColor(dc, col);
    SetBkMode(dc, TRANSPARENT);
    RECT r{x, y, x + width, y + height + 5};
    DrawText(dc, str, -1, &r, DT_CENTER | DT_SINGLELINE | DT_NOPREFIX);
    GdiFlush();
    SelectObject(dc, prev);
    DeleteObject(f);
  }
};
// Each beat lasts 125 ms. Drop quickly, pause on the floor, rise in stages.
constexpr int toastBeats[] = {0,  0,  0,  1,  1,  2,  2,  3,  3,  4,
                              4,  5,  5,  6,  6,  7,  7,  8,  8,  8,
                              9,  10, 11, 11, 12, 13, 13, 13, 13, 13,
                              14, 14, 14, 15, 15, 15, 16, 16, 16, 0};
constexpr int toastPeriod = sizeof(toastBeats) / sizeof(toastBeats[0]);
const BYTE *sprite() {
  int k = offsets[state], count = offsets[state + 1] - k;
  return atlas + 4096 * (k + (state == Toast  ? toastBeats[frame % toastPeriod]
                              : state == Puff ? max(0, frame - 2)
                                              : frame) %
                                 count);
}
bool hit(POINT pt) {
  int x = pt.x - px, y = pt.y - py;
  if (x < 0 || y < 0 || x >= n || y >= n)
    return false;
  return sprite()[y * 64 / n * 64 + (dir < 0 ? 63 - x * 64 / n : x * 64 / n)] !=
         0;
}
bool draw() {
  bool toast = state == Toast;
  int z = max(1, n / cfg.size),
      w = toast             ? 352 * z
          : state == Breath ? 3 * n
                            : n,
      h = n + (toast ? 146 * z : n / 3);
  auto area = current().rcWork;
  int left = toast ? clamp<int>(px + n / 2 - w / 2, area.left,
                                max(area.left, area.right - w))
                   : px - (state == Breath && dir < 0 ? 2 * n : 0);
  int ox = px - left, oy = h - n;
  Canvas c(w, h);
  if (!c.bits)
    return false;
  if (toast) {
    int b = 122 * z;
    c.rect(0, 6 * z, w, b - 12 * z, 0xff191835);
    c.rect(6 * z, 0, w - 12 * z, b, 0xff191835);
    c.rect(4 * z, 8 * z, w - 8 * z, b - 16 * z, 0xfffff4d7);
    c.rect(8 * z, 4 * z, w - 16 * z, b - 8 * z, 0xfffff4d7);
    int phase = frame % toastPeriod;
    c.text(0, 10 * z, w, 24 * z, L"HAPPPY 21st, JOE JOE!", RGB(177, 52, 66));
    c.text(0, 42 * z, w, 17 * z,
           phase >= 11 && phase < 16 ? L"*hic*"
                                     : L"Long live the King of the Monshters!",
           RGB(29, 37, 66));
    c.text(0, 68 * z, w, 19 * z, L"From the Silliest", RGB(25, 100, 121));
    c.text(0, 94 * z, w, 14 * z, L"Click Ramzilla to continue",
           RGB(82, 69, 89));
    for (int i = 0; i < w * b; i++)
      if (c.bits[i])
        c.bits[i] |= 0xff000000;
    for (int i = 0; i < 10 * z; i++)
      c.rect(ox + n / 2 - 10 * z + i, b + i, 20 * z - 2 * i, 1, 0xfffff4d7);
    for (int d : {-1, 1}) {
      int x = ox + (d < 0 ? -32 * z : n + 4 * z);
      c.rect(x, h - 26 * z, 24 * z, 26 * z, 0xff25304b);
      c.rect(x + 3 * z, h - 23 * z, 18 * z, 20 * z, 0xff99d6ea);
      c.rect(x + 6 * z, h - 21 * z, 3 * z, 14 * z, 0xfffaffff);
      c.rect(x + 3 * z, h - 7 * z, 18 * z, 4 * z, 0xffffb342);
      c.rect(x + 22 * z, h - 20 * z, 9 * z, 13 * z, 0xff25304b);
      c.rect(x + 24 * z, h - 17 * z, 4 * z, 7 * z, 0xff99d6ea);
    }
  }
  if (toast || state == Party)
    for (int i = 0; i < 24; i++)
      c.rect((i * 73 + frame * 2) % w, oy - 10 + (i * 41 + frame * 4) % n,
             4 * z, 6 * z,
             i % 3 == 0   ? 0xffff728b
             : i % 3 == 1 ? 0xffffc056
                          : 0xff55dcff);
  auto src = sprite();
  for (int j = 0; j < n; j++)
    for (int i = 0; i < n; i++) {
      int x = i * 64 / n, y = j * 64 / n;
      if (state == Puff && frame < 2) {
        src = atlas + 4096 * (offsets[Puff] - 1);
        x = 63 - j * 64 / n;
        y = i * 64 / n;
      }
      DWORD p = palette[src[y * 64 + (dir < 0 ? 63 - x : x)]];
      if (p)
        c.bits[(j + oy) * w + i + ox] = p;
    }
  if (state == Breath)
    for (int i = 0; i < 2 * n; i++) {
      int r = 2 + i / 9 + (frame + i / 5) % 4;
      int x = dir > 0 ? n + i : 2 * n - i;
      c.rect(x, oy + n * 29 / 64 - r, 1, 2 * r, 0xff33abff);
      c.rect(x, oy + n * 29 / 64 - r / 2, 1, r, 0xffcaffff);
    }
  LPCWSTR label = state == Sleeping  ? L"z Z"
                  : state == Curious ? L"?"
                  : state == Happy || state == Party
                      ? hearts > 1 ? L"\u2665 \u2665 \u2665" : L"\u2665"
                  : state == Surprise || state == Angry ? L"!"
                  : state == Roar                       ? L"RAWR!"
                                                        : nullptr;
  if (label) {
    c.text(0, 0, w, n / 5, label, RGB(255, 100, 120));
    for (int i = 0; i < w * oy; i++)
      if (c.bits[i])
        c.bits[i] |= 0xff000000;
  }
  POINT pos{left, py - oy}, zero{};
  SIZE size{w, h};
  BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
  return UpdateLayeredWindow(win, nullptr, &pos, &size, c.dc, &zero, 0, &blend,
                             ULW_ALPHA);
}
void advance() {
  frame++;
  if (state == Toast || state == Drag)
    return;
  if (state == Fall) {
    velocity += max(4, n / 12);
    py += velocity;
    if (py + n >= current().rcWork.bottom) {
      fit();
      enter(Land);
    }
    return;
  }
  if (state == Land) {
    fit();
    if (frame == 1)
      py -= n / 10;
  }
  if (state == Walk || state == Run) {
    px += dir * max(2, n / (state == Walk ? 23 : 10));
    int x = px;
    fit();
    if (x != px)
      dir = -dir;
  }
  POINT p;
  GetCursorPos(&p);
  if (state == Sleeping) {
    if (tick - lastInput < 620)
      enter(Wake);
    return;
  }
  if (state == Idle) {
    bool close = abs(p.x - px - n / 2) < n && abs(p.y - py - n / 2) < n;
    if (close && !nearby)
      enter(Curious);
    else if (tick - lastInput > 180000)
      enter(Drowsy);
    else if (cfg.wander && tick >= nextWalk) {
      // Prefer open space for the next trip.
      auto area = current().rcWork;
      if (px - area.left < 2 * n)
        dir = 1;
      else if (area.right - px - n < 2 * n)
        dir = -1;
      else if (rand() % 4 == 0)
        dir = -dir;
      bool sprint = rand() % 6 == 0;
      enter(sprint ? Run : Walk, sprint ? randomSec(3, 5) : randomSec(6, 10));
    } else if (tick >= nextBlink) {
      nextBlink = tick + randomSec(3, 8);
      enter(Blink);
    } else if (tick >= nextAction) {
      int a = rand() % 3;
      enter(a == 0 ? Sit : a == 1 ? Look : Surprise);
    }
    nearby = close;
    return;
  }
  if (until ? tick >= until
            : frame >= offsets[state + 1] - offsets[state] +
                           (state == Puff ? 2 : 0)) {
    if (state == Drowsy)
      enter(Sleeping);
    else if (state == Charge)
      enter(Breath);
    else if (state == Puff)
      enter(Party);
    else
      enter(Idle);
  }
}
void update() {
  tick = GetTickCount64();
  if (menuOpen)
    return;
  bool stop = hidden || (!held && cfg.fullscreen && fullscreen());
  if (stop != paused) {
    paused = stop;
    ShowWindow(win, stop ? SW_HIDE : SW_SHOWNOACTIVATE);
  }
  if (paused) {
    SetTimer(win, 1, 800, nullptr);
    return;
  }
  // Background windows can lose mouse messages outside their bounds.
  if (held) {
    SendMessage(win, WM_MOUSEMOVE, 0, 0);
    if (!(GetAsyncKeyState(VK_LBUTTON) & 0x8000))
      SendMessage(win, WM_LBUTTONUP, 0, 0);
    if (held)
      return;
  }
  LASTINPUTINFO info{sizeof(info)};
  if (GetLastInputInfo(&info))
    lastInput = tick - DWORD(DWORD(tick) - info.dwTime);
  if (tick >= nextRam) {
    nextRam = tick + 5000;
    MEMORYSTATUSEX m{sizeof(m)};
    if (cfg.ram && GlobalMemoryStatusEx(&m)) {
      int level = band(m.dwMemoryLoad, pressure);
      if (state == Idle) {
        if (level == 3 && cfg.atomic && tick >= nextFire) {
          enter(Charge);
          nextFire = tick + 60000;
        } else if (level == 3)
          enter(Angry);
        else if (level == 2)
          enter(Eat);
        else if (level == 1 && level != pressure)
          enter(Look);
      }
      pressure = level;
    }
  }
  advance();
  draw();
  SetTimer(win, 1,
           state == Idle       ? 350
           : state == Sleeping ? 650
           : state >= Toast    ? 125
                               : 100,
           nullptr);
}
INT_PTR CALLBACK renamePet(HWND h, UINT msg, WPARAM w, LPARAM) {
  if (msg == WM_INITDIALOG) {
    SendDlgItemMessage(h, 100, EM_SETLIMITTEXT, 31, 0);
    SetDlgItemText(h, 100, cfg.name);
    return TRUE;
  }
  if (msg == WM_COMMAND && (LOWORD(w) == IDOK || LOWORD(w) == IDCANCEL)) {
    if (LOWORD(w) == IDOK && GetWindowTextLength(GetDlgItem(h, 100)))
      GetDlgItemText(h, 100, cfg.name, 32);
    EndDialog(h, 0);
    return TRUE;
  }
  return FALSE;
}
void icon(DWORD op) {
  tray.hWnd = win;
  tray.uID = 1;
  tray.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
  tray.uCallbackMessage = WM_APP;
  tray.hIcon = LoadIcon(app, MAKEINTRESOURCE(103));
  lstrcpyn(tray.szTip, cfg.name, 128);
  Shell_NotifyIcon(op, &tray);
}
bool startup() {
  HKEY key;
  if (RegCreateKeyEx(HKEY_CURRENT_USER,
                     L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0,
                     nullptr, 0, KEY_SET_VALUE, nullptr, &key, nullptr))
    return false;
  wchar_t path[MAX_PATH];
  GetModuleFileName(nullptr, path, MAX_PATH);
  wstring value = L"\"" + wstring(path) + L"\"";
  LONG r = cfg.start ? RegDeleteValue(key, L"Ramzilla")
                     : RegSetValueEx(key, L"Ramzilla", 0, REG_SZ,
                                     (BYTE *)value.c_str(),
                                     DWORD((value.size() + 1) * 2));
  RegCloseKey(key);
  return r == 0 || (cfg.start && r == ERROR_FILE_NOT_FOUND);
}
void menu() {
  menuOpen = true;
  HMENU m = CreatePopupMenu();
  auto item = [&](int id, LPCWSTR label, bool check = false) {
    AppendMenu(m, MF_STRING | (check ? MF_CHECKED : 0), id, label);
  };
  item(1, hidden ? L"Show" : L"Hide");
  item(2, L"Change name...");
  for (int i = 1; i <= 3; i++)
    item(2 + i, (to_wstring(i * 64) + L" px").c_str(), cfg.size == i * 64);
  int *flags[] = {&cfg.wander, &cfg.top,    &cfg.ram,  &cfg.fullscreen,
                  &cfg.sound,  &cfg.atomic, &cfg.start};
  LPCWSTR labels[] = {L"Wander",
                      L"Always on top",
                      L"RAM reactions",
                      L"Hide during fullscreen",
                      L"Sound",
                      L"Atomic breath",
                      L"Launch with Windows"};
  for (int i = 0; i < 7; i++)
    item(6 + i, labels[i], *flags[i]);
  item(13, (L"Volume  " + to_wstring(cfg.volume) + L"%  (cycle)").c_str());
  AppendMenu(m, MF_SEPARATOR, 0, nullptr);
  if (state < Toast) {
    item(14, L"Feed RAM");
    item(15, L"Sleep");
    if (cfg.atomic)
      item(18, L"Atomic breath!");
  }
  item(16, L"Replay birthday toast");
  item(17, L"Exit");
  POINT p;
  GetCursorPos(&p);
  SetForegroundWindow(win);
  int id = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, win,
                          nullptr);
  DestroyMenu(m);
  if (id == 17) {
    DestroyWindow(win);
    return;
  }
  if (id == 1)
    hidden = !hidden;
  if (id == 2) {
    DialogBox(app, MAKEINTRESOURCE(102), win, renamePet);
    icon(NIM_MODIFY);
  }
  if (id >= 3 && id <= 5) {
    cfg.size = 64 * (id - 2);
    n = cfg.size * max(1, int(GetDpiForWindow(win) + 48) / 96);
    fit();
  }
  if (id >= 6 && id <= 12) {
    if (id != 12 || startup())
      *flags[id - 6] ^= 1;
    else
      MessageBox(win, L"Could not change startup.", cfg.name, MB_OK);
  }
  if (id == 6) {
    if (!cfg.wander && (state == Walk || state == Run))
      enter(Idle);
    if (cfg.wander)
      nextWalk = tick + 1000;
  }
  if (id == 13)
    cfg.volume = cfg.volume % 100 + 25;
  if (id == 14)
    enter(Eat);
  if (id == 15)
    enter(Drowsy);
  if (id == 16) {
    dir = 1;
    hidden = false;
    fit();
    enter(Toast);
  }
  if (id == 18)
    enter(Charge);
  SetWindowPos(win, cfg.top ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0,
               SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE);
  settings(true);
  menuOpen = false;
  update();
}
LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM w, LPARAM l) {
  static UINT task = RegisterWindowMessage(L"TaskbarCreated");
  if (msg == task && win)
    icon(NIM_ADD);
  POINT p;
  GetCursorPos(&p);
  switch (msg) {
  case WM_MOUSEACTIVATE:
    return MA_NOACTIVATE;
  case WM_NCHITTEST:
    return hit({short(LOWORD(l)), short(HIWORD(l))}) ? HTCLIENT : HTTRANSPARENT;
  case WM_APP:
    if (l == WM_RBUTTONUP || l == WM_LBUTTONUP)
      menu();
    return 0;
  case WM_RBUTTONUP:
    if (!held)
      menu();
    return 0;
  case WM_LBUTTONDOWN:
  case WM_LBUTTONDBLCLK:
    if (state == Puff || state == Party || !hit(p))
      return 0;
    held = true;
    down = p;
    origin = {px, py};
    SetCapture(h);
    SetTimer(h, 1, 25, nullptr);
    return 0;
  case WM_MOUSEMOVE:
    if (held && state < Toast &&
        (state == Drag || abs(p.x - down.x) + abs(p.y - down.y) > 5)) {
      if (state != Drag)
        enter(Drag);
      px = origin.x + p.x - down.x;
      py = origin.y + p.y - down.y;
      fit(false);
      draw();
    }
    return 0;
  case WM_CAPTURECHANGED:
    if (held && state == Drag)
      enter(Fall);
    held = false;
    return 0;
  case WM_LBUTTONUP:
    if (!held)
      return 0;
    held = false;
    ReleaseCapture();
    tick = GetTickCount64();
    if (state == Toast) {
      if (hit(p) && abs(p.x - down.x) + abs(p.y - down.y) < 7) {
        cfg.done = 1;
        settings(true);
        enter(Puff);
      }
    } else if (state == Drag)
      enter(Fall);
    else {
      fit();
      hearts = tick - lastClick < 1800 ? hearts + 1 : 1;
      enter(state == Sleeping                                         ? Wake
            : hearts == 2 && tick - lastClick <= GetDoubleClickTime() ? Roar
                                                                      : Happy,
            850);
      lastClick = tick;
    }
    draw();
    SetTimer(h, 1, 100, nullptr);
    return 0;
  case WM_TIMER:
    update();
    return 0;
  case WM_DPICHANGED:
  case WM_SETTINGCHANGE:
  case WM_DISPLAYCHANGE:
    if (win) {
      if (msg == WM_DPICHANGED)
        n = cfg.size * max(1, (LOWORD(w) + 48) / 96);
      fit(state != Drag);
      draw();
    }
    return 0;
  case WM_DESTROY:
    if (!testing)
      icon(NIM_DELETE);
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProc(h, msg, w, l);
}
int test() {
  if (band(49, 0) || band(50, 0) != 1 || band(74, 1) != 1 || band(75, 1) != 2 ||
      band(89, 2) != 2 || band(90, 2) != 3 || band(88, 3) != 3 ||
      band(86, 3) != 2 || band(100, 0) != 3)
    return 2;
  for (int i = 0; i < offsets[Party + 1]; i++)
    if (none_of(atlas + i * 4096, atlas + (i + 1) * 4096,
                [](DWORD p) { return p != 0; }))
      return 3;
  for (int i = 0; i < 10000; i++)
    advance();
  // Check that the torso drops below mid-frame then returns to standing.
  frame = 22;
  // Snout touches down while the left heel is still raised.
  if (!hit({px + n * 45 / 64, py + n * 60 / 64}) ||
      !hit({px + n * 6 / 64, py + n * 14 / 64}) ||
      hit({px + n * 6 / 64, py + n * 60 / 64}))
    return 20;
  frame = 25;
  if (!draw() || hit({px + n / 2, py + n / 2}) ||
      !hit({px + n / 2, py + 5 * n / 6}))
    return 19;
  for (int i = 25; i < toastPeriod; i++)
    advance();
  if (state != Toast || !draw() || hit({px, py}) ||
      !hit({px + n / 2, py + n / 2}))
    return 4;
  wchar_t temp[MAX_PATH], path[MAX_PATH];
  if (!GetTempPath(MAX_PATH, temp) || !GetTempFileName(temp, L"RZ", 0, path))
    return 12;
  file = path;
  cfg.done = 1;
  cfg.size = 192;
  settings(true);
  cfg = {};
  settings(false);
  DeleteFile(path);
  if (!cfg.done || cfg.size != 192)
    return 13;
  enter(Puff);
  for (int i = 0; i < 12; i++)
    advance();
  if (state != Idle)
    return 5;
  // An overdue walk takes priority over blinking and random idle actions.
  if (nextWalk < tick + 3000 || nextWalk > tick + 6000)
    return 14;
  tick = nextWalk;
  lastInput = tick;
  nearby = true;
  nextBlink = nextAction = tick;
  advance();
  if ((state != Walk && state != Run) || until < tick + 3000)
    return 15;
  int startX = px;
  for (int i = 0; i < 10; i++) {
    tick += 100;
    advance();
  }
  if (px == startX)
    return 16;
  tick = until;
  advance();
  if (state != Idle || nextWalk <= tick)
    return 17;
  cfg.wander = 0;
  tick = nextWalk;
  nearby = true;
  advance();
  if (state == Walk || state == Run)
    return 18;
  py -= 150;
  enter(Fall);
  for (int i = 0; i < 15; i++)
    advance();
  if (py + n != current().rcWork.bottom)
    return 6;
  for (int i = 0; i <= Party; i++) {
    enter(Pose(i));
    if (!draw())
      return 7;
  }
  return 0;
}
int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR args, int) {
  testing = string(args) == "--test";
  app = instance;
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  struct InstanceLock {
    HANDLE h;
    ~InstanceLock() {
      if (h)
        CloseHandle(h);
    }
  } lock{
      CreateMutex(nullptr, FALSE, testing ? nullptr : L"Local\\RamzillaPet")};
  if (!lock.h || GetLastError() == ERROR_ALREADY_EXISTS)
    return 1;
  auto res = FindResource(app, MAKEINTRESOURCE(101), RT_RCDATA);
  if (!res || SizeofResource(app, res) != 1024 + offsets[Party + 1] * 4096)
    return 8;
  palette = (const DWORD *)LockResource(LoadResource(app, res));
  if (!palette)
    return 9;
  atlas = reinterpret_cast<const BYTE *>(palette + 256);
  wchar_t path[MAX_PATH];
  if (FAILED(SHGetFolderPath(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, path)))
    return 10;
  file = wstring(path) + L"\\Ramzilla.ini";
  if (!testing)
    settings(false);
  tick = GetTickCount64();
  srand(unsigned(tick));
  nextBlink = tick + 4000;
  nextRam = tick + 5000;
  nextFire = tick + 60000;
  lastInput = tick;
  n = cfg.size * max(1, int(GetDpiForSystem() + 48) / 96);
  px = current().rcWork.right - n - 150;
  fit();
  enter(cfg.done ? Idle : Toast);
  WNDCLASS wc{};
  wc.hInstance = app;
  wc.lpszClassName = L"RamzillaPet";
  wc.lpfnWndProc = proc;
  wc.hCursor = LoadCursor(nullptr, IDC_HAND);
  RegisterClass(&wc);
  win = CreateWindowEx(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE |
                           (cfg.top ? WS_EX_TOPMOST : 0),
                       wc.lpszClassName, L"Ramzilla", WS_POPUP, px, py, n, n,
                       nullptr, nullptr, app, nullptr);
  if (!win || !draw())
    return 11;
  if (testing)
    return test();
  icon(NIM_ADD);
  paused = true;
  update();
  MSG msg;
  while (GetMessage(&msg, nullptr, 0, 0) > 0) {
    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }
  return 0;
}
