#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <sys/mman.h>
#include <poll.h>
#endif
#include <tilefinch/embed.h>
#include <time.h>
#include <unistd.h>
#ifdef _WIN32
#include <windows.h>
#endif
#define W 1280
#define H 900
#include "bundle.h"
extern unsigned char _binary_ui_ttf_start[], _binary_ui_ttf_end[];
#ifndef _WIN32
static unsigned char rgba[W * H * 4];
#endif
#ifdef _WIN32
#if _WIN32_WINNT < 0x0600
static int64_t ms(void) {
  // Called on the UI thread. Unsigned subtraction handles tick wrap.
  static DWORD last;
  static int64_t elapsed;
  DWORD now = GetTickCount();
  elapsed += now - last;
  last = now;
  return elapsed;
}
#else
static int64_t ms(void) { return GetTickCount64(); }
#endif
#include "win_display.h"
#else
static int64_t ms(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return 1000 * t.tv_sec + t.tv_nsec / 1000000;
}
#include "display.h"
#endif
static int run(int argc, char **argv) {
  int64_t launched = ms();
  int show = argc == 2 && !strcmp(argv[1], "--licenses");
  int headless = argc == 2 && !strcmp(argv[1], "--headless");
  if (show) {
    load_bundle(1);
    return licenses();
  }
  if (!load_bundle(0)) {
    fprintf(stderr, "Invalid or missing HTML bundle\n");
    return 1;
  }
  if (argc > 1 && !headless) {
    fprintf(stderr,
            "%s | html2native | modified Tilefinch d8ec5f1 | --licenses for "
            "terms\n",
            name);
    return strcmp(argv[1], "--about") != 0;
  }
  char error[512] = {0}, path[80], title[512] = {0}, old[512] = {0};
#ifdef _WIN32
  strcpy(path, "h2n:font");
#else
  int fd = memfd_create("sans", MFD_CLOEXEC);
  size_t n = _binary_ui_ttf_end - _binary_ui_ttf_start;
  if (fd < 0 || write(fd, _binary_ui_ttf_start, n) != n)
    return 12;
  snprintf(path, sizeof path, "/proc/self/fd/%d", fd);
#endif
  TilefinchViewConfig c;
  tilefinch_view_config_init(&c);
  // No persistent profile or built-in HTTP. Use a larger desktop content
  // budget.
  c.width = W;
  c.height = H;
  c.desktop = true;
  c.memory_bytes = 256u << 20;
  c.sans_font_path = path;
  c.defer_links = true;
  c.handle_file_inputs = true;
  c.download_actions = TILEFINCH_DOWNLOAD_GENERATED;
  TilefinchView *v = tilefinch_view_create(&c, error, sizeof error);
  if (!v) {
    fprintf(stderr, "create: %s\n", error);
    return 2;
  }
#ifndef _WIN32
  close(fd);
#endif
  TilefinchViewInfo i;
  tilefinch_view_info(v, &i);
  fprintf(stderr, "limits doc=%zu scripts=%zu per=%zu\n",
          i.maximum_document_bytes, i.maximum_script_bytes,
          i.maximum_script_file_bytes);
  if (!tilefinch_view_load_html(v, "https://app.example/", html, len)) {
    fprintf(stderr, "load: %s\n", tilefinch_view_error(v));
    return 5;
  }
  if (!headless && !display_open()) {
    fprintf(stderr, "Could not open desktop display.\n");
    return 8;
  }
  int64_t start = ms(), last = start;
  int frames = 0;
  while (1) {
    int64_t now = ms();
    if (!headless) {
      if (!display_events(v))
        break;
      if (modal) {
        wait_input(500);
        last = now;
        continue;
      }
    } else if ((frames && !strncmp(title, "done ", 5)) || now - start > 240000)
      break;
    TilefinchStep step = tilefinch_view_step(v, now - last);
    last = now;
    if (step.paint == TILEFINCH_PAINT_FAILED) {
      fprintf(stderr, "paint: %s\n", tilefinch_view_error(v));
      break;
    }
    if (step.paint == TILEFINCH_PAINT_READY) {
#ifdef _WIN32
      if (!headless)
        present(&step.frame);
#else
      TilefinchRect dirty;
      if (!tilefinch_frame_copy(&step.frame, TILEFINCH_RGBA8888, rgba, W * 4,
                                sizeof rgba, false, &dirty))
        return 6;
      if (!headless)
        display_frame();
#endif
      if (!frames)
        fprintf(stderr, "first frame %lld ms\n", (long long)(ms() - launched));
      frames++;
    }
    if (tilefinch_view_title(v, title, sizeof title) && strcmp(title, old)) {
      fprintf(stderr, "%lld ms: %s\n", (long long)(now - start), title);
      strcpy(old, title);
    }
    if (!headless)
      requests(v);
    // A paint is split into tile batches. Return through the message pump
    // between batches, without sleeping or advancing a synthetic frame.
    if (step.paint == TILEFINCH_PAINT_PENDING)
      continue;
    if (headless)
      usleep(10000);
    else {
      unsigned wait = step.next_wakeup_ms;
      int64_t spent = ms() - now;
      if (spent < wait)
        wait_input(wait - spent);
    }
  }
  fprintf(stderr, "frames=%d error=%s\n", frames, tilefinch_view_error(v));
#ifndef _WIN32
  if (!headless)
    xcb_disconnect(conn);
#endif
  tilefinch_view_destroy(v);
  return frames ? 0 : 7;
}
#ifndef _WIN32
// musl can report only the currently mapped portion of the main stack.
// Give WAMR an explicit boundary for its guard pages.
#include <pthread.h>
struct arguments {
  int count;
  char **values;
};
static void *worker(void *data) {
  struct arguments *a = data;
  return (void *)(intptr_t)run(a->count, a->values);
}
int main(int argc, char **argv) {
  if (!OPENSSL_init_crypto(OPENSSL_INIT_NO_LOAD_CONFIG, NULL))
    return 1;
  pthread_attr_t attr;
  pthread_t thread;
  struct arguments args = {argc, argv};
  void *result;
  if (pthread_attr_init(&attr) || pthread_attr_setstacksize(&attr, 16 << 20) ||
      pthread_create(&thread, &attr, worker, &args))
    return 1;
  pthread_attr_destroy(&attr);
  if (pthread_join(thread, &result))
    return 1;
  return (int)(intptr_t)result;
}

#else
int main(int argc, char **argv) {
  if (_fileno(stdout) >= 0)
    _setmode(_fileno(stdout), _O_BINARY);
  if (_fileno(stderr) >= 0)
    _setmode(_fileno(stderr), _O_BINARY);
  if (!OPENSSL_init_crypto(OPENSSL_INIT_NO_LOAD_CONFIG, NULL))
    return 1;
  return run(argc, argv);
}
#endif
