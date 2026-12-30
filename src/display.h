#include "dialog.h"
static int width = W, height = H;
#include <xcb/xcb.h>
static xcb_connection_t *conn;
static xcb_window_t win;
static xcb_gcontext_t gc;
static xcb_atom_t quit_atom;
static xcb_atom_t atom(const char *s) {
  xcb_intern_atom_reply_t *r =
      xcb_intern_atom_reply(conn, xcb_intern_atom(conn, 0, strlen(s), s), NULL);
  if (!r)
    return 0;
  xcb_atom_t id = r->atom;
  free(r);
  return id;
}
static int display_open(void) {
  int sn = 0;
  const char *d = getenv("DISPLAY");
  if (!d || d[0] != 58)
    return 0;
  conn = xcb_connect(NULL, &sn);
  if (xcb_connection_has_error(conn))
    return 0;
  xcb_screen_iterator_t it = xcb_setup_roots_iterator(xcb_get_setup(conn));
  while (sn-- > 0)
    xcb_screen_next(&it);
  xcb_screen_t *s = it.data;
  if (!s || s->root_depth != 24)
    return 0;
  if (s->width_in_pixels < W)
    width = s->width_in_pixels;
  if (s->height_in_pixels < H)
    height = s->height_in_pixels;
  win = xcb_generate_id(conn);
  gc = xcb_generate_id(conn);
  uint32_t mask = XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_POINTER_MOTION |
                  XCB_EVENT_MASK_BUTTON_PRESS | XCB_EVENT_MASK_BUTTON_RELEASE |
                  XCB_EVENT_MASK_KEY_PRESS | XCB_EVENT_MASK_STRUCTURE_NOTIFY |
                  XCB_EVENT_MASK_FOCUS_CHANGE;
  xcb_create_window(conn, 24, win, s->root, 0, 0, width, height, 0,
                    XCB_WINDOW_CLASS_INPUT_OUTPUT, s->root_visual,
                    XCB_CW_EVENT_MASK, &mask);
  xcb_create_gc(conn, gc, win, 0, NULL);
  xcb_change_property(conn, 0, win, XCB_ATOM_WM_NAME, XCB_ATOM_STRING, 8,
                      strlen(name), name);
  quit_atom = atom("WM_DELETE_WINDOW");
  xcb_change_property(conn, 0, win, atom("WM_PROTOCOLS"), XCB_ATOM_ATOM, 32, 1,
                      &quit_atom);
  xcb_map_window(conn, win);
  xcb_flush(conn);
  return 1;
}
static void display_frame(void) {
  static uint32_t strip[60000];
  int rows = 60000 / width;
  for (int y = 0; y < height; y += rows) {
    int h = height - y < rows ? height - y : rows;
    for (int j = 0; j < h; j++) {
      int sy = (y + j) * H / height;
      for (int x = 0; x < width; x++) {
        int sx = x * W / width;
        unsigned char *p = rgba + 4 * (sy * W + sx);
        uint32_t color = p[0] << 16 | p[1] << 8 | p[2];
        int dx = sx - (W - PANEL_W) / 2, dy = sy - (H - PANEL_H) / 2;
        if (modal && (unsigned)dx < PANEL_W && (unsigned)dy < PANEL_H) {
          uint16_t q = panel[dy * PANEL_W + dx];
          color = ((q & 0xf800) << 8) | ((q & 0x7e0) << 5) | ((q & 31) << 3);
        }
        strip[j * width + x] = color;
      }
    }
    xcb_put_image(conn, XCB_IMAGE_FORMAT_Z_PIXMAP, win, gc, width, h, 0, y, 0,
                  24, h * width * 4, (void *)strip);
  }
  xcb_flush(conn);
}
static void keyboard(TilefinchView *v, xcb_key_press_event_t *e) {
  xcb_get_keyboard_mapping_reply_t *r = xcb_get_keyboard_mapping_reply(
      conn, xcb_get_keyboard_mapping(conn, e->detail, 1), NULL);
  if (!r)
    return;
  int shift = e->state & 1, ctrl = e->state & 4;
  uint32_t *symbols = xcb_get_keyboard_mapping_keysyms(r);
  uint32_t key = shift && r->keysyms_per_keycode > 1 && symbols[1] ? symbols[1]
                                                                   : symbols[0];
  free(r);
  if (modal) {
    dialog_key(v, key, ctrl);
    return;
  }
  if (ctrl && (key == '+' || key == '=' || key == '-' || key == '0')) {
    int zoom = tilefinch_view_zoom_percent(v);
    tilefinch_view_zoom(v, key == '0' ? 100 : zoom + (key == '-' ? -10 : 10));
    return;
  }
  if (ctrl && key == 'a') {
    tilefinch_view_key(v, TILEFINCH_KEY_SELECT_ALL, 0);
    return;
  }
  static const struct {
    uint32_t key;
    TilefinchKey action;
  } keys[] = {{XK_Tab, TILEFINCH_KEY_TAB},
              {XK_ISO_Left_Tab, TILEFINCH_KEY_TAB},
              {XK_Return, TILEFINCH_KEY_ENTER},
              {XK_BackSpace, TILEFINCH_KEY_BACKSPACE},
              {XK_Delete, TILEFINCH_KEY_DELETE},
              {XK_Up, TILEFINCH_KEY_UP},
              {XK_Down, TILEFINCH_KEY_DOWN},
              {XK_Left, TILEFINCH_KEY_LEFT},
              {XK_Right, TILEFINCH_KEY_RIGHT},
              {XK_Page_Up, TILEFINCH_KEY_PAGE_UP},
              {XK_Page_Down, TILEFINCH_KEY_PAGE_DOWN},
              {XK_Home, TILEFINCH_KEY_HOME},
              {XK_End, TILEFINCH_KEY_END},
              {XK_Escape, TILEFINCH_KEY_ESCAPE}};
  for (unsigned i = 0; i < sizeof keys / sizeof *keys; i++)
    if (key == keys[i].key) {
      tilefinch_view_key(v, keys[i].action, shift);
      return;
    }
  if (!ctrl && key >= 32 && key <= 126) {
    char c = key;
    tilefinch_view_insert_text(v, &c, 1);
  }
}
static int display_events(TilefinchView *v) {
  xcb_generic_event_t *ev;
  int paint = 0;
  while ((ev = xcb_poll_for_event(conn))) {
    int type = ev->response_type & 127;
    xcb_button_press_event_t *b = (void *)ev;
    if (type == XCB_CLIENT_MESSAGE &&
        ((xcb_client_message_event_t *)ev)->data.data32[0] == quit_atom) {
      free(ev);
      return 0;
    }
    if (type == XCB_CONFIGURE_NOTIFY) {
      xcb_configure_notify_event_t *c = (void *)ev;
      width = c->width;
      height = c->height;
      paint = 1;
    } else if (type == XCB_EXPOSE)
      paint = 1;
    else if (type == XCB_FOCUS_OUT)
      tilefinch_view_cancel_input(v);
    else if (type == XCB_KEY_PRESS) {
      if (!modal && (b->state & 4) && b->detail == 24) {
        free(ev);
        return 0;
      }
      keyboard(v, (void *)ev);
    } else if (!modal &&
               (type == XCB_MOTION_NOTIFY || type == XCB_BUTTON_PRESS ||
                type == XCB_BUTTON_RELEASE)) {
      int x = b->event_x * W / width, y = b->event_y * H / height;
      if (type == XCB_MOTION_NOTIFY)
        tilefinch_view_pointer(v, TILEFINCH_POINTER_MOVE, x, y);
      else if (b->detail == 1)
        tilefinch_view_pointer(v,
                               type == XCB_BUTTON_PRESS ? TILEFINCH_POINTER_DOWN
                                                        : TILEFINCH_POINTER_UP,
                               x, y);
      else if (type == XCB_BUTTON_PRESS && (b->detail == 4 || b->detail == 5))
        tilefinch_view_scroll(v, b->detail == 4 ? -120 : 120);
    }
    free(ev);
  }
  if (paint)
    display_frame();
  return !xcb_connection_has_error(conn);
}
static void wait_input(int ms) {
  struct pollfd f = {xcb_get_file_descriptor(conn), POLLIN, 0};
  poll(&f, 1, ms);
}
