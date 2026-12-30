#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <tilefinch/embed.h>
#include <time.h>
#include <unistd.h>
#define W 1280
#define H 900
#include "bundle.h"
#include <poll.h>
extern unsigned char _binary_ui_ttf_start[], _binary_ui_ttf_end[];
static unsigned char rgba[W * H * 4];
static long ms(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return 1000 * t.tv_sec + t.tv_nsec / 1000000;
}
#include "display.h"
static int run(int argc, char **argv) {
  long launched = ms();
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
  int fd = memfd_create("sans", MFD_CLOEXEC);
  size_t n = _binary_ui_ttf_end - _binary_ui_ttf_start;
  if (fd < 0 || write(fd, _binary_ui_ttf_start, n) != n)
    return 12;
  snprintf(path, sizeof path, "/proc/self/fd/%d", fd);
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
  close(fd);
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
    fprintf(stderr, "Expected a local 24-bit X11 display.\n");
    return 8;
  }
  long start = ms(), last = start, painted = start;
  int frames = 0;
  while (1) {
    long now = ms();
    if (!headless) {
      if (!display_events(v))
        break;
      if (modal) {
        wait_input(500);
        last = now;
        continue;
      }
    } else if ((frames && !strncmp(title, "done ", 5)) || now - start > 120000)
      break;
    TilefinchStep step = tilefinch_view_step(v, now - last);
    last = now;
    if (step.paint == TILEFINCH_PAINT_FAILED) {
      fprintf(stderr, "paint: %s\n", tilefinch_view_error(v));
      break;
    }
    if (step.paint == TILEFINCH_PAINT_READY) {
      TilefinchRect dirty;
      if (!tilefinch_frame_copy(&step.frame, TILEFINCH_RGBA8888, rgba, W * 4,
                                sizeof rgba, false, &dirty))
        return 6;
      if (!frames)
        fprintf(stderr, "first frame %ld ms\n", ms() - launched);
      painted = now;
      frames++;
      if (!headless)
        display_frame();
    }
    if (tilefinch_view_title(v, title, sizeof title) && strcmp(title, old)) {
      fprintf(stderr, "%ld ms: %s\n", now - start, title);
      strcpy(old, title);
    }
    if (headless)
      usleep(10000);
    else {
      requests(v);
      wait_input(now - painted > 1200        ? 180
                 : step.next_wakeup_ms > 250 ? 250
                 : step.next_wakeup_ms < 16  ? 16
                                             : step.next_wakeup_ms);
    }
  }
  fprintf(stderr, "frames=%d error=%s\n", frames, tilefinch_view_error(v));
  if (!headless)
    xcb_disconnect(conn);
  tilefinch_view_destroy(v);
  return frames ? 0 : 7;
}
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
