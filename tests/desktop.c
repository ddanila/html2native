// Exercise a real Win32 window on both Windows CI and Wine.
#define UNICODE
#include <windows.h>
#include <dlgs.h>
#include <stdio.h>
#include <stdlib.h>
#include <psapi.h>
#define W 1280
#define H 900
#include "../src/viewport.h"
static HWND app;
static PROCESS_INFORMATION proc;
static void check(int ok, const char *label) {
  if (!ok) {
    fprintf(stderr, "failed %s, error %lu\n", label, GetLastError());
    if (proc.hProcess)
      TerminateProcess(proc.hProcess, 1);
    exit(1);
  }
}
static HWND find(const wchar_t *cls, const wchar_t *title) {
  for (int i = 0; i < 200; i++) {
    HWND w = FindWindowW(cls, title);
    DWORD id = 0;
    if (w)
      GetWindowThreadProcessId(w, &id);
    if (w && id == proc.dwProcessId && IsWindowVisible(w))
      return w;
    if (WaitForSingleObject(proc.hProcess, 100) == WAIT_OBJECT_0)
      break;
  }
  return NULL;
}
static void shot(const char *file) {
  RECT r;
  GetClientRect(app, &r);
  HDC dc = GetDC(app), mem = CreateCompatibleDC(dc);
  HBITMAP image = CreateCompatibleBitmap(dc, r.right, r.bottom);
  HGDIOBJ old = SelectObject(mem, image);
  BitBlt(mem, 0, 0, r.right, r.bottom, dc, 0, 0, SRCCOPY);
  SelectObject(mem, old);
  BITMAPINFO b = {0};
  b.bmiHeader = (BITMAPINFOHEADER){
      sizeof(BITMAPINFOHEADER), r.right, r.bottom, 1, 32, BI_RGB};
  int size = r.right * r.bottom * 4;
  BITMAPFILEHEADER h = {0x4d42, sizeof(h) + 40 + size, 0, 0, sizeof(h) + 40};
  void *data = malloc(size);
  check(GetDIBits(mem, image, 0, r.bottom, data, &b, DIB_RGB_COLORS) != 0,
        "pixels");
  FILE *f = fopen(file, "wb");
  check(f != NULL, "screenshot");
  fwrite(&h, sizeof h, 1, f);
  fwrite(&b, 40, 1, f);
  fwrite(data, 1, size, f);
  fclose(f);
  free(data);
  DeleteObject(image);
  DeleteDC(mem);
  ReleaseDC(app, dc);
}
static void key(int k) {
  PostMessage(app, WM_KEYDOWN, k, 0);
  PostMessage(app, WM_KEYUP, k, 0);
  Sleep(400);
}
static void post_click(int x, int y) {
  RECT r;
  GetClientRect(app, &r);
  int h = page_height(r.right, r.bottom);
  Viewport b = viewport(r.right, r.bottom, h);
  LPARAM p = MAKELPARAM(b.x + x * b.width / W, b.y + y * b.height / h);
  PostMessage(app, WM_MOUSEMOVE, 0, p);
  PostMessage(app, WM_LBUTTONDOWN, MK_LBUTTON, p);
  PostMessage(app, WM_LBUTTONUP, 0, p);
}
static void click(int x, int y) {
  post_click(x, y);
  Sleep(900);
}
// Sample the counter, away from the button and focus ring. A successful
// PostMessage alone says nothing about when the user saw the new state.
static DWORD counter(void) {
  RECT r;
  GetClientRect(app, &r);
  int h = page_height(r.right, r.bottom);
  Viewport b = viewport(r.right, r.bottom, h);
  HDC dc = GetDC(app), mem = CreateCompatibleDC(dc);
  BITMAPINFO info = {.bmiHeader = {sizeof(BITMAPINFOHEADER), 160, -30, 1, 32, BI_RGB}};
  DWORD *pixels = NULL;
  HBITMAP image = CreateDIBSection(dc, &info, DIB_RGB_COLORS, (void **)&pixels, NULL, 0);
  check(image != NULL, "counter bitmap");
  HGDIOBJ old = SelectObject(mem, image);
  check(BitBlt(mem, 0, 0, 160, 30, dc, b.x + 1020 * b.width / W,
               b.y + 380 * b.height / h, SRCCOPY), "counter capture");
  GdiFlush();
  DWORD hash = 0;
  for (int i = 0; i < 160 * 30; ++i)
    hash = hash * 31 + (pixels[i] & 0xffffff);
  SelectObject(mem, old);
  DeleteObject(image);
  DeleteDC(mem);
  ReleaseDC(app, dc);
  return hash;
}
static void response(void) {
  MoveWindow(app, 0, 0, 960, 550, TRUE);
  Sleep(2000);
  shot("build/wide.bmp");
  for (int i = 0; i < 5; ++i) {
    DWORD before = counter(), start = GetTickCount();
    post_click(340, 400);
    while (counter() == before) {
      check(GetTickCount() - start < 3000, "Step tact update");
      Sleep(8);
    }
    fprintf(stderr, "Step tact visible in %lu ms\n", GetTickCount() - start);
    Sleep(200);
  }
  MoveWindow(app, 0, 0, 760, 700, TRUE);
  Sleep(800);
  shot("build/tall.bmp");
  click(424, 400); // reset
}
static void scroll(int dir) {
  for (int i = 0; i < 11; i++) {
    PostMessage(app, WM_MOUSEWHEEL, MAKEWPARAM(0, dir * 120), 0);
    Sleep(180);
  }
  Sleep(2200);
}
static BOOL CALLBACK find_edit(HWND child, LPARAM result) {
  wchar_t cls[64];
  if (GetClassNameW(child, cls, 64) && !lstrcmpiW(cls, L"Edit") &&
      IsWindowVisible(child) && IsWindowEnabled(child)) {
    *(HWND *)result = child;
    return FALSE;
  }
  return TRUE;
}
static void dialog(int save, const wchar_t *path) {
  fprintf(stderr, "dialog request %d %d\n", save, !!path);
  HWND current = FindWindowW(L"#32770", save ? L"Save new file" : L"Open file");
  if (!current)
    key(VK_RETURN);
  HWND w = find(L"#32770", save ? L"Save new file" : L"Open file");
  check(w != NULL, "file dialog");
  Sleep(400);
  if (!path)
    PostMessage(w, WM_COMMAND, IDCANCEL, 0);
  else {
    wchar_t full[1024];
    GetFullPathNameW(path, 1024, full, NULL);
    HWND input = GetDlgItem(w, cmb13);
    if (!input)
      input = GetDlgItem(w, edt1);
    // Vista-style dialogs nest the filename edit under DirectUI.
    for (int i = 0; !input && i < 30; i++) {
      GUITHREADINFO gui = {.cbSize = sizeof gui};
      wchar_t cls[64];
      if (GetGUIThreadInfo(GetWindowThreadProcessId(w, NULL), &gui) &&
          IsChild(w, gui.hwndFocus) &&
          GetClassNameW(gui.hwndFocus, cls, 64) && !lstrcmpiW(cls, L"Edit"))
        input = gui.hwndFocus;
      else
        EnumChildWindows(w, find_edit, (LPARAM)&input);
      if (!input)
        Sleep(100);
    }
    check(input != NULL, "file name control");
    SendMessageW(input, WM_SETTEXT, 0, (LPARAM)full);
    PostMessageW(w, WM_COMMAND, IDOK, 0);
  }
  Sleep(4500);
  check(!IsWindow(w), "dismiss dialog");
}
static unsigned long long cpu(void) {
  FILETIME t, x, k, u;
  GetProcessTimes(proc.hProcess, &t, &x, &k, &u);
  return (((unsigned long long)k.dwHighDateTime + u.dwHighDateTime) << 32) +
         k.dwLowDateTime + u.dwLowDateTime;
}
int main(int argc, char **argv) {
  STARTUPINFOW si = {.cb = sizeof si};
  si.dwFlags = STARTF_USESTDHANDLES;
  si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
  si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
  si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
  check(SetHandleInformation(si.hStdError, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT),
        "inherit stderr");
#if _WIN32_WINNT >= 0x0600
  SetProcessDPIAware();
#endif
  if (argc > 1) {
    check(CreateProcessW(L"build\\limit.exe", NULL, NULL, NULL, TRUE, 0, NULL,
                         NULL, &si, &proc),
          "create file test");
    app = find(L"Html2Native", L"Limit");
    check(app != NULL, "file test window");
    Sleep(1000);
    key(VK_TAB);
    dialog(0, !strcmp(argv[1], "cancel") ? NULL : L"build\\large.txt");
    if (!strcmp(argv[1], "reject")) {
      HWND error = find(L"#32770", L"File unavailable");
      check(error != NULL, "oversize warning");
      PostMessage(error, WM_COMMAND, IDOK, 0);
      Sleep(300);
    }
    PostMessage(app, WM_CLOSE, 0, 0);
    check(WaitForSingleObject(proc.hProcess, 10000) == WAIT_OBJECT_0,
          "close file test");
    return 0;
  }
  wchar_t exe[] = L"build\\ural.exe";
  check(CreateProcessW(exe, NULL, NULL, NULL, TRUE, 0, NULL, NULL, &si, &proc),
        "create");
  app = find(L"Html2Native", L"Ural-1");
  check(app != NULL, "main window");
  Sleep(2000);
  shot("build/initial.bmp");
  unsigned long long c = cpu();
  Sleep(5000);
  PROCESS_MEMORY_COUNTERS mem = {0};
  GetProcessMemoryInfo(proc.hProcess, &mem, sizeof mem);
  fprintf(stderr, "idle %.2f%% RSS %llu KiB\n", (cpu() - c) / 500000.0,
          (unsigned long long)mem.WorkingSetSize / 1024);
#ifdef _WIN64
  response();
#endif
  MoveWindow(app, 0, 0, 960, 700, TRUE);
  Sleep(500);
  shot("build/resized.bmp");
  scroll(-1);
  shot("build/lower.bmp");
  click(92, 342);
  dialog(0, L"build\\roundtrip.upt");
  click(92, 440);
  scroll(1);
  click(95, 356);
  Sleep(16000);
  shot("build/halt.bmp");
  scroll(-1);
  click(192, 440);
  dialog(1, L"build\\тест.umt");
  click(272, 440);
  click(92, 505);
  dialog(0, L"build\\тест.umt");
  shot("build/reopened.bmp");

  PostMessage(app, WM_CLOSE, 0, 0);
  check(WaitForSingleObject(proc.hProcess, 10000) == WAIT_OBJECT_0, "close");
  DWORD status;
  GetExitCodeProcess(proc.hProcess, &status);
  check(status == 0, "app exit");
  FILE *f = _wfopen(L"build\\тест.umt", L"rb");
  check(f != NULL, "saved tape");
  char tape[100] = {0};
  fread(tape, 1, 99, f);
  fclose(f);
  check(strcmp(tape, "zone 0011\n133000000000\n160000000000\n") == 0,
        "zone bytes");
  return 0;
}
