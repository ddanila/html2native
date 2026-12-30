#include <tilefinch/transfers.h>
#include <tilefinch/page_tools.h>
#include <X11/keysym.h>
#include <errno.h>

static uint64_t modal;
static int saving;
static char path_entry[1024];
static const char *hint;
enum { PANEL_W = 840, PANEL_H = 148 };
static uint16_t panel[PANEL_W * PANEL_H];
static void display_frame(void);

static void prompt(TilefinchView *v, const char *message) {
  TilefinchSurface s = {panel, PANEL_W, PANEL_H, PANEL_W};
  memset(panel, 0, sizeof panel);
  const char *line = saving
                         ? "Save new file   /   Enter to save     Esc to cancel"
                         : "Open file   /   Enter to open     Esc to cancel";
  tilefinch_view_draw_text(v, s, 22, 36, 0xffff, line, strlen(line), 21);
  const char *visible = path_entry;
  while (*visible &&
         tilefinch_view_text_width(v, visible, strlen(visible), 19) > 790)
    visible++;
  tilefinch_view_draw_text(v, s, 22, 81, 0x7fff, visible, strlen(visible), 19);
  tilefinch_view_draw_text(v, s, 22, 122, 0xffcf, message, strlen(message), 16);
  display_frame();
}
static void requests(TilefinchView *v) {
  TilefinchEvent ev;
  while (tilefinch_view_poll_event(v, &ev)) {
    if (!ev.request_id)
      continue;
    saving = ev.kind == TILEFINCH_EVENT_DOWNLOAD;
    if (saving || ev.kind == TILEFINCH_EVENT_FILE_INPUT) {
      modal = ev.request_id;
      path_entry[0] = 0;
      hint = saving ? "Type a path. Existing files are never replaced."
                    : "Type a path to a local file (4,000,000 bytes maximum).";
      fprintf(stderr, "dialog %s\n", saving ? "save" : "open");
      prompt(v, hint);
      return;
    }
    tilefinch_view_answer_request(v, ev.request_id, false);
  }
}
static int save_new(TilefinchView *v) {
  const void *bytes;
  size_t n;
  if (!tilefinch_view_request_bytes(v, modal, &bytes, &n) ||
      n > TILEFINCH_FILE_LIMIT)
    return 0;
  int fd = open(path_entry, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
  if (fd < 0)
    return 0;
  ssize_t written = write(fd, bytes, n);
  int error = close(fd);
  if (error || written != (ssize_t)n)
    return 0;
  return tilefinch_view_answer_request(v, modal, true);
}
static int import_file(TilefinchView *v) {
  int fd = open(path_entry, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
  if (fd < 0)
    return 0;
  struct stat st;
  int ok = 0;
  if (!fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size >= 0 &&
      st.st_size <= TILEFINCH_FILE_LIMIT) {
    char *data = malloc(st.st_size + 1);
    const char *base = strrchr(path_entry, '/');
    if (data && read(fd, data, st.st_size + 1) == st.st_size)
      ok = tilefinch_view_answer_file(v, modal, base ? base + 1 : path_entry,
                                      "text/plain", data, st.st_size);
    free(data);
  }
  close(fd);
  return ok;
}
static void dialog_key(TilefinchView *v, uint32_t key, int ctrl) {
  size_t n = strlen(path_entry);
  if (key == XK_Escape)
    tilefinch_view_answer_request(v, modal, false);
  else if (key == XK_Return) {
    if (!(saving ? save_new(v) : import_file(v))) {
      prompt(v, saving ? "Save failed. Choose an unused writable path."
                       : "Open failed. Check path, size and permissions.");
      return;
    }
  } else {
    if (ctrl && (key == 'u' || key == 'a'))
      path_entry[0] = 0;
    else if (key == XK_BackSpace && n)
      path_entry[n - 1] = 0;
    else if (key >= 32 && key <= 126 && n + 1 < sizeof path_entry) {
      path_entry[n] = key;
      path_entry[n + 1] = 0;
    }
    prompt(v, hint);
    return;
  }
  fprintf(stderr, "dialog closed\n");
  modal = 0;
  display_frame();
}
