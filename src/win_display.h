#if _WIN32_WINNT < 0x0600
#define H2N_UTF_FLAGS 0
#else
#define H2N_UTF_FLAGS WC_ERR_INVALID_CHARS
#endif
#include "viewport.h"
#include <windowsx.h>
#include <commdlg.h>
#include <tilefinch/transfers.h>

static HWND window;
static TilefinchView *page;
static int modal;
static uint16_t pixels[W * H];
static int shown_height = H;
static int resize_pending;
static int wheel;
static wchar_t high;

static void keyboard(WPARAM key) {
  static const struct {
    UINT code;
    TilefinchKey key;
  } keys[] = {
      {VK_TAB, TILEFINCH_KEY_TAB},        {VK_RETURN, TILEFINCH_KEY_ENTER},
      {VK_BACK, TILEFINCH_KEY_BACKSPACE}, {VK_DELETE, TILEFINCH_KEY_DELETE},
      {VK_UP, TILEFINCH_KEY_UP},          {VK_DOWN, TILEFINCH_KEY_DOWN},
      {VK_LEFT, TILEFINCH_KEY_LEFT},      {VK_RIGHT, TILEFINCH_KEY_RIGHT},
      {VK_PRIOR, TILEFINCH_KEY_PAGE_UP},  {VK_NEXT, TILEFINCH_KEY_PAGE_DOWN},
      {VK_HOME, TILEFINCH_KEY_HOME},      {VK_END, TILEFINCH_KEY_END},
      {VK_ESCAPE, TILEFINCH_KEY_ESCAPE}};
  if (GetKeyState(VK_CONTROL) < 0) {
    int zoom = tilefinch_view_zoom_percent(page);
    if (key == VK_OEM_PLUS || key == VK_ADD)
      tilefinch_view_zoom(page, zoom + 10);
    if (key == VK_OEM_MINUS || key == VK_SUBTRACT)
      tilefinch_view_zoom(page, zoom - 10);
    if (key == '0')
      tilefinch_view_zoom(page, 100);
    if (key == 'A')
      tilefinch_view_key(page, TILEFINCH_KEY_SELECT_ALL, false);
    return;
  }
  for (size_t i = 0; i < sizeof keys / sizeof *keys; i++)
    if (key == keys[i].code) {
      tilefinch_view_key(page, keys[i].key, GetKeyState(VK_SHIFT) < 0);
      return;
    }
}
static void insert(wchar_t c) {
  if (c >= 0xd800 && c <= 0xdbff) {
    high = c;
    return;
  }
  wchar_t pair[] = {high, c};
  high = 0;
  if (c < 32 || c == 127)
    return;
  int two = pair[0] && c >= 0xdc00 && c < 0xe000;
  char utf[4];
  int n = WideCharToMultiByte(CP_UTF8, H2N_UTF_FLAGS, pair + !two,
                              1 + two, utf, sizeof utf, NULL, NULL);
  if (n)
    tilefinch_view_insert_text(page, utf, n);
}
static LRESULT CALLBACK procedure(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
  RECT r;
  switch (msg) {
  case WM_DESTROY:
    PostQuitMessage(0);
    return 0;
  case WM_SIZE:
    resize_pending = wp != SIZE_MINIMIZED;
    return 0;
  case WM_ERASEBKGND:
    return 1;
#ifdef WM_DPICHANGED
  case WM_DPICHANGED: {
    RECT *suggest = (RECT *)lp;
    SetWindowPos(w, NULL, suggest->left, suggest->top,
                 suggest->right - suggest->left, suggest->bottom - suggest->top,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    return 0;
  }
#endif
  case WM_PAINT: {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(w, &ps);
    struct {
      BITMAPINFOHEADER header;
      DWORD masks[3];
    } b = {{sizeof(BITMAPINFOHEADER), W, -shown_height, 1, 16, BI_BITFIELDS},
           {0xf800, 0x07e0, 0x001f}};
    GetClientRect(w, &r);
    Viewport box = viewport(r.right, r.bottom, shown_height);
    if (box.width != r.right || box.height != r.bottom) {
      int saved = SaveDC(dc);
      if (saved) {
        ExcludeClipRect(dc, box.x, box.y, box.x + box.width, box.y + box.height);
        FillRect(dc, &r, GetStockObject(BLACK_BRUSH));
        RestoreDC(dc, saved);
      }
    }
    SetStretchBltMode(dc, HALFTONE);
    SetBrushOrgEx(dc, 0, 0, NULL);
    StretchDIBits(dc, box.x, box.y, box.width, box.height, 0, 0, W, shown_height, pixels,
                  (BITMAPINFO *)&b, DIB_RGB_COLORS, SRCCOPY);
    EndPaint(w, &ps);
    return 0;
  }
  }
  if (!page || modal)
    return DefWindowProcW(w, msg, wp, lp);
  switch (msg) {
  case WM_KILLFOCUS:
    high = 0;
    tilefinch_view_cancel_input(page);
    return 0;
  case WM_KEYDOWN:
    keyboard(wp);
    return 0;
  case WM_CHAR:
    insert(wp);
    return 0;
  case WM_MOUSEWHEEL:
    wheel += GET_WHEEL_DELTA_WPARAM(wp);
    if (abs(wheel) >= WHEEL_DELTA) {
      tilefinch_view_scroll(page, -120 * (wheel / WHEEL_DELTA));
      wheel %= WHEEL_DELTA;
    }
    return 0;
  case WM_LBUTTONDOWN:
  case WM_LBUTTONUP:
  case WM_MOUSEMOVE:
    GetClientRect(w, &r);
    if (!r.right || !r.bottom)
      return 0;
    Viewport box = viewport(r.right, r.bottom, shown_height);
    int x = unscale(GET_X_LPARAM(lp) - box.x, box.width, W);
    int y = unscale(GET_Y_LPARAM(lp) - box.y, box.height, shown_height);
    if (msg == WM_LBUTTONDOWN) {
      if (x < 0 || y < 0 || x >= W || y >= shown_height)
        return 0;
      SetFocus(w);
      SetCapture(w);
    }
    tilefinch_view_pointer(page,
                           msg == WM_LBUTTONDOWN ? TILEFINCH_POINTER_DOWN
                           : msg == WM_LBUTTONUP ? TILEFINCH_POINTER_UP
                                                 : TILEFINCH_POINTER_MOVE,
                           x, y);
    if (msg == WM_LBUTTONUP)
      ReleaseCapture();
    return 0;
  }
  return DefWindowProcW(w, msg, wp, lp);
}
static int display_open(void) {
  HINSTANCE module = GetModuleHandleW(NULL);
  WNDCLASSW cls = {.lpfnWndProc = procedure,
                   .style = CS_HREDRAW | CS_VREDRAW,
                   .hInstance = module,
                   .hIcon = LoadIconW(module, MAKEINTRESOURCEW(1)),
                   .hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512)),
                   .lpszClassName = L"Html2Native"};
  wchar_t title[128];
  if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name, -1, title,
                           128) ||
      !RegisterClassW(&cls))
    return 0;
  RECT work;
  if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0))
    return 0;
  RECT r = {0, 0, W, H};
  AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
  int width = r.right - r.left, height = r.bottom - r.top;
  if (width > work.right - work.left)
    width = work.right - work.left;
  if (height > work.bottom - work.top)
    height = work.bottom - work.top;
  window = CreateWindowExW(0, cls.lpszClassName, title, WS_OVERLAPPEDWINDOW,
                           work.left + (work.right - work.left - width) / 2,
                           work.top + (work.bottom - work.top - height) / 2,
                           width, height, NULL,
                           NULL, module, NULL);
  return window != NULL;
}
static void present(const TilefinchFrame *frame) {
  // GDI accepts the engine's native, top-down RGB565 pixels directly.
  shown_height = frame->height;
  for (int y = 0; y < shown_height; ++y)
    memcpy(pixels + y * W, frame->pixels + y * frame->stride_pixels,
           W * sizeof(*pixels));
  if (!IsWindowVisible(window))
    ShowWindow(window, SW_SHOW);
  InvalidateRect(window, NULL, FALSE);
  UpdateWindow(window);
}
static int display_events(TilefinchView *v) {
  page = v;
  MSG msg;
  for (int i = 0; i < 128 && PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE); i++) {
    if (msg.message == WM_QUIT)
      return 0;
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  // Resize only outside Win32 callbacks, never during a captured drag.
  if (resize_pending && IsWindowVisible(window) && GetCapture() != window) {
    RECT r;
    GetClientRect(window, &r);
    int h = page_height(r.right, r.bottom);
    resize_pending = 0;
    if (h != shown_height)
      tilefinch_view_resize(v, W, h);
  }
  return 1;
}
static void wait_input(int ms) {
  MsgWaitForMultipleObjectsEx(0, NULL, ms, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
}
static int transfer(TilefinchView *v, uint64_t id, const wchar_t *path,
                    int save) {
  HANDLE f = CreateFileW(path, save ? GENERIC_WRITE : GENERIC_READ,
                         save ? 0 : FILE_SHARE_READ, NULL,
                         save ? CREATE_NEW : OPEN_EXISTING,
                         FILE_FLAG_OPEN_REPARSE_POINT, NULL);
  if (f == INVALID_HANDLE_VALUE)
    return 0;
  BY_HANDLE_FILE_INFORMATION info;
  if (GetFileType(f) != FILE_TYPE_DISK ||
      !GetFileInformationByHandle(f, &info) ||
      (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
    CloseHandle(f);
    return 0;
  }
  DWORD count = 0;
  if (save) {
    const void *bytes;
    size_t n;
    int ok = tilefinch_view_request_bytes(v, id, &bytes, &n) &&
             n <= TILEFINCH_FILE_LIMIT &&
             WriteFile(f, bytes, n, &count, NULL) && count == n &&
             FlushFileBuffers(f);
    if (!CloseHandle(f) || !ok)
      return 0;
    return tilefinch_view_answer_request(v, id, true);
  }
  char base[256];
  const wchar_t *p = wcsrchr(path, L'\\');
  LARGE_INTEGER n;
  int valid =
      WideCharToMultiByte(CP_UTF8, H2N_UTF_FLAGS, p ? p + 1 : path, -1,
                          base, sizeof base, NULL, NULL) &&
      GetFileSizeEx(f, &n) && n.QuadPart >= 0 &&
      n.QuadPart <= TILEFINCH_FILE_LIMIT;
  char *bytes = valid ? malloc(n.QuadPart + 1) : NULL;
  int ok = bytes && ReadFile(f, bytes, n.QuadPart + 1, &count, NULL) &&
           count == n.QuadPart &&
           tilefinch_view_answer_file(v, id, base, "text/plain", bytes, count);
  CloseHandle(f);
  free(bytes);
  return ok;
}
static void requests(TilefinchView *v) {
  TilefinchEvent ev;
  while (tilefinch_view_poll_event(v, &ev)) {
    uint64_t id = ev.request_id;
    if (!id)
      continue;
    int save = ev.kind == TILEFINCH_EVENT_DOWNLOAD;
    if (save || ev.kind == TILEFINCH_EVENT_FILE_INPUT) {
      wchar_t path[32768] = {0};
      OPENFILENAMEW dialog = {
          .lStructSize = sizeof dialog,
          .hwndOwner = window,
          .lpstrFile = path,
          .nMaxFile = 32768,
          .lpstrFilter = L"All files\0*.*\0\0",
          .lpstrTitle = save ? L"Save new file" : L"Open file",
          .Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST |
                   OFN_DONTADDTORECENT | (save ? 0 : OFN_FILEMUSTEXIST)};
      modal = 1;
      fprintf(stderr, "dialog %s\n", save ? "save" : "open");
      int chosen = save ? GetSaveFileNameW(&dialog) : GetOpenFileNameW(&dialog);
      int ok = chosen && transfer(v, id, path, save);
      if (chosen && !ok)
        MessageBoxW(window,
                    save ? L"Choose a new, writable file name."
                         : L"Choose a readable file up to 4,000,000 bytes.",
                    L"File unavailable", MB_OK | MB_ICONWARNING);
      modal = 0;
      if (ok) {
        fprintf(stderr, "transfer complete\n");
        continue;
      }
    }
    tilefinch_view_answer_request(v, id, false);
  }
}
