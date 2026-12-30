// Run each observation in a fresh process. Usage: resolution app.exe width height samples
#define main desktop_suite
#include "desktop.c"
#undef main

static double clock_ms(void) {
  LARGE_INTEGER f, t;
  QueryPerformanceFrequency(&f);
  QueryPerformanceCounter(&t);
  return t.QuadPart * 1000.0 / f.QuadPart;
}

static void size_client(int w, int h) {
  RECT a, b;
  GetWindowRect(app, &a);
  GetClientRect(app, &b);
  // CI desktops can be smaller than the window. Keep the status line
  // on screen for BitBlt even when the left side must be offscreen.
  int x = GetSystemMetrics(SM_CXSCREEN) - w - 24;
  int y = GetSystemMetrics(SM_CYSCREEN) - 440 * w / W - 50;
  // DefWindowProc clamps resizable top-level windows to the virtual
  // desktop in WM_WINDOWPOSCHANGING. The test owns this window and
  // requests a specific physical extent, independent of track limits.
  check(SetWindowPos(app, NULL, x < 0 ? x : 0, y < 0 ? y : 0,
                     w + a.right - a.left - b.right, h + a.bottom - a.top - b.bottom,
                     SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSENDCHANGING), "size");
  GetClientRect(app, &b);
  if (b.right != w || b.bottom != h) {
    // Drop the sizing frame on hosts that still impose tracking limits.
    SetWindowLongPtrW(app, GWL_STYLE, WS_POPUP | WS_VISIBLE);
    check(SetWindowPos(app, NULL, x < 0 ? x : 0, y < 0 ? y : 0, w, h,
                       SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSENDCHANGING |
                       SWP_FRAMECHANGED), "borderless size");
    GetClientRect(app, &b);
  }
  fprintf(stderr,"client %ldx%ld\n", b.right, b.bottom);
  check(b.right == w && b.bottom == h, "client extent");
}

int main(int argc, char **argv) {
  if (argc != 5) return 2;
  SetProcessDPIAware();
  int w = atoi(argv[2]), h = atoi(argv[3]), n = atoi(argv[4]);
  STARTUPINFOA si = {.cb = sizeof si};
  double start = clock_ms();
  si.dwFlags = STARTF_USESTDHANDLES;
  si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
  si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
  si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
  check(SetHandleInformation(si.hStdError, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT),
        "inherit stderr");
  check(CreateProcessA(argv[1], NULL, NULL, NULL, TRUE, 0, NULL, NULL, &si, &proc), "launch");
  app = find(L"Html2Native", L"Ural-1");
  check(app != NULL, "window");
  fprintf(stderr,"visible %.1f desktop %dx%d\n",clock_ms()-start,GetSystemMetrics(0),GetSystemMetrics(1));
  size_client(w,h);
  Sleep(1300);
  RECT pos;
  GetWindowRect(app, &pos);
  fprintf(stderr,"position %ld %ld %ld %ld\n",pos.left,pos.top,pos.right,pos.bottom);
  shot("top.bmp");
  unsigned long long c = cpu();
  start = clock_ms();
  Sleep(5500);
  fprintf(stderr,"idle %.2f\n",(cpu()-c)/((clock_ms()-start)*100));
  for (int i=0; i<=n; ++i) {
    DWORD before = counter();
    double t = clock_ms();
    post_click(340,400);
    while (counter() == before) {
      check(clock_ms()-t < 3000,"counter update");
      Sleep(5);
    }
    fprintf(stderr,"step %d %.1f\n", i, clock_ms()-t);
    Sleep(90);
  }
  PostMessage(app, WM_MOUSEWHEEL, MAKEWPARAM(0,-480), 0);
  Sleep(850);
  shot("desk.bmp");
  key(VK_HOME);
  Sleep(500);
  click(421,400);
  c = cpu();
  start = clock_ms();
  post_click(92,400);
  int changes = 0;
  DWORD before = counter();
  while (clock_ms()-start < 4000) {
    DWORD now = counter();
    if (now != before) ++changes;
    before = now;
    Sleep(12);
  }
  double spent = clock_ms()-start;
  fprintf(stderr,"active %.2f updates %.2f\n",(cpu()-c)/(spent*100),changes*1000/spent);
  shot("running.bmp");
  for(int i=0;i<6;i++) {
    size_client(i%2?w:1001,i%2?h:620);
    Sleep(550);
    PROCESS_MEMORY_COUNTERS mem = {0};
    check(GetProcessMemoryInfo(proc.hProcess,&mem,sizeof mem),"memory");
    fprintf(stderr,"memory %llu peak %llu\n",(unsigned long long)mem.WorkingSetSize/1024,
      (unsigned long long)mem.PeakWorkingSetSize/1024);
  }
  PostMessage(app,WM_CLOSE,0,0);
  check(WaitForSingleObject(proc.hProcess,10000)==WAIT_OBJECT_0,"close");
  return 0;
}
