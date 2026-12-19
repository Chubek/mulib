#define MULIB_IMPL_DISPLAY_LAYERS
#include "mulib-display-layers.h"
#include <assert.h>
int main(void) {
  uint32_t pixel = 0xff112233, screen = 0;
  mgx_surface src = {&pixel, 1, 1, 1, 0, {0, 0, 1, 1}},
              dst = {&screen, 1, 1, 1, 0, {0, 0, 1, 1}};
  mulib_display_layer l = {7, &src, 0, 0, 255, false};
  if (!mulib_display_repaint(&dst, dst.clip, 0, &l, 1))
    return 1;
  assert(screen == pixel && mulib_display_pick(&l, 1, 0, 0, NULL, NULL) == 7);
  return 0;
}
