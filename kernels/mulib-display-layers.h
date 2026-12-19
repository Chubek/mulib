/** @file mulib-display-layers.h
 * @brief Composite damaged regions and route pointer input through a shared
 * layer stack.
 */
#ifndef MULIB_DISPLAY_LAYERS_H
#define MULIB_DISPLAY_LAYERS_H
#include "mulib-glx-surface.h"
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
  uint32_t id;
  const mgx_surface *source;
  int x, y;
  uint8_t opacity;
  bool passthrough;
} mulib_display_layer;
/** Rebuild dirty pixels from bottom to top using straight-alpha source over. */
bool mulib_display_repaint(mgx_surface *dst, mgx_rect damage,
                           uint32_t background,
                           const mulib_display_layer *layers, size_t count);
/** Return the topmost nontransparent input target, or zero. */
uint32_t mulib_display_pick(const mulib_display_layer *layers, size_t count,
                            int x, int y, int *local_x, int *local_y);

#ifdef MULIB_IMPL_DISPLAY_LAYERS

static bool mulib_display_stack_ok(const mulib_display_layer *v, size_t n,
                                   const mgx_surface *dst) {
  if ((!v && n) || n > SIZE_MAX / sizeof(*v))
    return false;
  for (size_t i = 0; i < n; i++)
    if (!v[i].id || !mgx_surface_valid(v[i].source) ||
        (dst && mulib_glx_surface_overlaps(dst, v[i].source)))
      return false;
  return true;
}
static mgx_rect mulib_display_bounds(const mulib_display_layer *l) {
  mgx_rect clip = mgx_surface_clip(l->source);
  int64_t x = (int64_t)clip.x + l->x, y = (int64_t)clip.y + l->y;
  if (x > INT_MAX || y > INT_MAX)
    return (mgx_rect){0, 0, 0, 0};
  return (mgx_rect){(int)x, (int)y, clip.w, clip.h};
}
bool mulib_display_repaint(mgx_surface *dst, mgx_rect damage,
                           uint32_t background, const mulib_display_layer *v,
                           size_t n) {
  if (!mgx_surface_valid(dst) || damage.w < 0 || damage.h < 0 ||
      !mulib_display_stack_ok(v, n, dst))
    return false;
  mgx_rect area = mgx_intersect(mgx_surface_clip(dst), damage);
  for (int j = 0; j < area.h; j++)
    for (int i = 0; i < area.w; i++)
      dst->pixels[(size_t)(area.y + j) * dst->stride + area.x + i] = background;
  for (size_t k = 0; k < n; k++) {
    const mulib_display_layer *l = v + k;
    if (!l->opacity)
      continue;
    mgx_rect r = mgx_intersect(area, mulib_display_bounds(l));
    for (int j = 0; j < r.h; j++)
      for (int i = 0; i < r.w; i++) {
        int x = r.x + i, y = r.y + j;
        uint32_t color =
            l->source
                ->pixels[(size_t)(y - l->y) * l->source->stride + (x - l->x)];
        unsigned alpha = ((color >> 24) * l->opacity + 127) / 255;
        uint32_t *target = dst->pixels + (size_t)y * dst->stride + x;
        *target =
            mgx_over((color & 0xffffffu) | ((uint32_t)alpha << 24), *target);
      }
  }
  return true;
}
uint32_t mulib_display_pick(const mulib_display_layer *v, size_t n, int x,
                            int y, int *lx, int *ly) {
  if (!mulib_display_stack_ok(v, n, NULL))
    return 0;
  while (n) {
    const mulib_display_layer *l = v + --n;
    if (l->passthrough || !l->opacity)
      continue;
    mgx_rect r = mulib_display_bounds(l);
    if (x < r.x || y < r.y || (int64_t)x - r.x >= r.w ||
        (int64_t)y - r.y >= r.h)
      continue;
    int u = x - l->x, w = y - l->y;
    if ((l->source->pixels[(size_t)w * l->source->stride + u] >> 24) *
            l->opacity <
        128)
      continue;
    if (lx)
      *lx = u;
    if (ly)
      *ly = w;
    return l->id;
  }
  return 0;
}

#endif
#ifdef __cplusplus
}
#endif
#endif
