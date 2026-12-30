#ifndef H2N_VIEWPORT_H
#define H2N_VIEWPORT_H

typedef struct {
  int x, y, width, height;
} Viewport;

// Keep the desktop CSS width and give wide windows a shorter scrollable
// viewport. Limit extreme aspect ratios to keep the controls usable.
static int page_height(int width, int height) {
  if (width <= 0 || height <= 0)
    return H;
  long long h = ((long long)height * W + width / 2) / width;
  return h < 480 ? 480 : h > H ? H : (int)h;
}

// Round to the closest device pixel. Use the same transform for hit testing.
static Viewport fit(int width, int height, int source_width, int source_height) {
  if (width <= 0 || height <= 0)
    return (Viewport){0};
  int w = width, h = height;
  if ((long long)width * source_height > (long long)height * source_width)
    w = ((long long)height * source_width + source_height / 2) / source_height;
  else
    h = ((long long)width * source_height + source_width / 2) / source_width;
  if (!h)
    h = 1;
  return (Viewport){(width - w) / 2, (height - h) / 2, w, h};
}

static Viewport viewport(int width, int height, int rows) {
  return fit(width, height, W, rows);
}

// Preserve the layout limits at extreme aspect ratios, then fit the device
// framebuffer into Tilefinch's memory limits without stretching either axis.
static Viewport framebuffer(int width, int height) {
  if (width <= 0 || height <= 0)
    return (Viewport){0};
  int rows = page_height(width, height);
  Viewport v = {0, 0, width, height};
  if (rows == 480 || rows == H)
    v = viewport(width, height, rows);
  if (v.width > 1920 || v.height > 1080)
    v = fit(1920, 1080, v.width, v.height);
  return v;
}

// Limit the scanlines submitted to GDI without changing the sampling
// grid. Only split at integral boundaries on both sides of the stretch.
static void paint_rows(int rows, int display, int *first, int *end) {
  int a = rows, b = display;
  while (b) {
    int r = a % b;
    a = b;
    b = r;
  }
  int unit = display / a;
  int start = *first / unit;
  int stop = (*end + unit - 1) / unit;
  // Include adjacent samples for the HALFTONE filter.
  if (rows != display && start > 0)
    --start;
  if (rows != display && stop < a)
    ++stop;
  *first = start * (rows / a);
  *end = stop * (rows / a);
}

static int unscale(int p, int span, int extent) {
  if (p < 0)
    return -1;
  if (p >= span)
    return extent;
  return (long long)p * extent / span;
}
#endif
