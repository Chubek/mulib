/** @file mulib-kms-present.h
 * @brief Map XRGB8888 scanout surfaces and track event-driven double buffering.
 */
#ifndef MULIB_KMS_PRESENT_H
#define MULIB_KMS_PRESENT_H
#include "mulib-drm-framebuffer.h"
#include "mulib-drm-pageflip.h"
#include "mulib-drm.h"
#include "mulib-glx-core.h"
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
  mulib_drm_dumb_t memory;
  uint32_t fb;
} mulib_kms_buffer;
#define MULIB_KMS_BUFFER_INIT {MULIB_DRM_DUMB_INIT, 0}
typedef struct {
  uint32_t crtc, front, back;
  uint64_t pending;
} mulib_kms_queue;
/** Allocate a mapped dumb buffer and register its framebuffer. */
int mulib_kms_buffer_create(const mulib_drm_device_t *device, int w, int h,
                            mulib_kms_buffer *buffer);
/** Borrow a word-stride surface until the buffer is dropped. */
int mulib_kms_view(const mulib_kms_buffer *buffer, mgx_surface *surface);
/** Remove the inactive framebuffer and free its backing storage. Retry on
 * failure. */
int mulib_kms_drop(mulib_kms_buffer *buffer);
/** Queue the back framebuffer on a configured CRTC. */
int mulib_kms_submit(int fd, mulib_kms_queue *queue, uint64_t cookie);
/** Swap on matching nonzero completion only. Return one when consumed. */
int mulib_kms_complete(mulib_kms_queue *queue, uint64_t cookie);

#ifdef MULIB_IMPL_KMS_PRESENT

static int mulib_kms_dumb_error(int status) {
  if (status == MULIB_DRM_OK)
    return 0;
  if (status != MULIB_DRM_EIO)
    errno = status == MULIB_DRM_EOVERFLOW ? EOVERFLOW : EINVAL;
  return -1;
}
int mulib_kms_drop(mulib_kms_buffer *b) {
  if (!b) {
    errno = EINVAL;
    return -1;
  }
  if (b->fb) {
#if MULIB_GFX_DRM_UAPI
    if (mulib_drm_framebuffer_remove(b->memory.fd, b->fb) < 0)
      return -1;
    b->fb = 0;
#else
    errno = ENOTSUP;
    return -1;
#endif
  }
  return mulib_kms_dumb_error(mulib_drm_dumb_destroy(&b->memory));
}
int mulib_kms_buffer_create(const mulib_drm_device_t *device, int w, int h,
                            mulib_kms_buffer *b) {
  if (!device || !b || b->fb || w <= 0 || h <= 0) {
    errno = EINVAL;
    return -1;
  }
#if MULIB_GFX_DRM_UAPI
  mulib_drm_dumb_t *d = &b->memory;
  const uint16_t endian = 1;
  if (*(const unsigned char *)&endian != 1) {
    errno = ENOTSUP;
    return -1;
  }
  if (mulib_kms_dumb_error(
          mulib_drm_dumb_create(device, (uint32_t)w, (uint32_t)h, 32, d)))
    return -1;
  if (d->pitch % 4) {
    errno = EPROTO;
    goto fail;
  }
  if (mulib_kms_dumb_error(mulib_drm_dumb_map(d)) ||
      mulib_drm_framebuffer_add(d->fd, d->width, d->height, DRM_FORMAT_XRGB8888,
                                d->handle, d->pitch, &b->fb) < 0)
    goto fail;
  return 0;
fail:
  {
    int saved = errno;
    mulib_kms_drop(b);
    errno = saved;
    return -1;
  }
#else
  errno = ENOTSUP;
  return -1;
#endif
}
int mulib_kms_view(const mulib_kms_buffer *b, mgx_surface *surface) {
  if (!b || !surface || !b->fb) {
    errno = EINVAL;
    return -1;
  }
  const mulib_drm_dumb_t *d = &b->memory;
  if (d->width > INT_MAX || d->height > INT_MAX || d->bpp != 32 ||
      d->pitch % 4 || (uint64_t)d->pitch * d->height > d->mapped_size) {
    errno = EINVAL;
    return -1;
  }
  mgx_surface s = {(uint32_t *)d->data,
                   d->pitch / 4,
                   (int)d->width,
                   (int)d->height,
                   0,
                   {0, 0, (int)d->width, (int)d->height}};
  if (!mgx_surface_valid(&s)) {
    errno = EINVAL;
    return -1;
  }
  *surface = s;
  return 0;
}
int mulib_kms_submit(int fd, mulib_kms_queue *q, uint64_t cookie) {
  if (!q || !q->front || !q->back || q->front == q->back || !q->crtc ||
      !cookie) {
    errno = EINVAL;
    return -1;
  }
  if (q->pending) {
    errno = EBUSY;
    return -1;
  }
#if MULIB_GFX_DRM_UAPI
  if (mulib_drm_pageflip(fd, q->crtc, q->back, cookie) < 0)
    return -1;
  q->pending = cookie;
  return 0;
#else
  (void)fd;
  errno = ENOTSUP;
  return -1;
#endif
}
int mulib_kms_complete(mulib_kms_queue *q, uint64_t cookie) {
  if (!q || !cookie || cookie != q->pending)
    return 0;
  uint32_t previous = q->front;
  q->front = q->back;
  q->back = previous;
  q->pending = 0;
  return 1;
}

#endif
#ifdef __cplusplus
}
#endif
#endif
