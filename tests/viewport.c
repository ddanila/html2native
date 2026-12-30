#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#define W 1280
#define H 900
#include "../src/viewport.h"

int main(void) {
  assert(page_height(1920,1080) == 720);
  assert(page_height(1024,768) == 900);
  assert(page_height(3000,600) == 480);
  assert(!viewport(0,0,H).width);
  assert(framebuffer(1366,768).width == 1366);
  assert(framebuffer(2560,1440).width == 1920);
  assert(framebuffer(2560,1440).height == 1080);
  assert(framebuffer(1001,620).width == 1001);
  assert(!framebuffer(0,0).width);
  for (int w = 1; w <= 3840; w += 13) {
    for (int h = 1; h <= 2160; h += 11) {
      Viewport fb = framebuffer(w,h);
      assert(fb.width > 0 && fb.height > 0 && fb.width <= 1920 && fb.height <= 1080);
      assert(fb.width <= w && fb.height <= h);
      int rows = page_height(w,h);
      Viewport v = viewport(w,h,rows);
      assert(v.x >= 0 && v.y >= 0 && v.x + v.width <= w && v.y + v.height <= h);
      assert(v.width == w || v.height == h);
      assert(abs(v.width * rows - v.height * W) < W);
      assert(unscale(-1,v.width,W) < 0 && unscale(v.width,v.width,W) == W);
      if (v.width >= 300 && v.height >= 240) {
        int x = v.width * 340 / W, y = v.height * 400 / rows;
        assert(abs(unscale(x,v.width,W) - 340) <= 5);
        assert(abs(unscale(y,v.height,rows) - 400) <= 5);
      }
    }
  }
}
