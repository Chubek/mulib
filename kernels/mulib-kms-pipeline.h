/** @file mulib-kms-pipeline.h
 * @brief Register multi-plane framebuffers and test or apply an atomic KMS
 * output configuration.
 */
#ifndef MULIB_KMS_PIPELINE_H
#define MULIB_KMS_PIPELINE_H
#include "mulib-drm-atomic.h"
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
  uint32_t handle, pitch, offset;
} mulib_kms_component;
typedef struct {
  uint32_t connector, crtc, plane, mode_blob, fb, width, height;
} mulib_kms_route;
/** Register one to four caller-owned GEM components using ADDFB2. */
int mulib_kms_register(int fd, uint32_t width, uint32_t height, uint32_t format,
                       const mulib_kms_component *parts, size_t n,
                       bool explicit_modifier, uint64_t modifier, uint32_t *fb);
/** Resolve object properties and issue TEST_ONLY, optionally followed by a
 * blocking commit. */
int mulib_kms_configure(int fd, const mulib_kms_route *route, bool apply);

#ifdef MULIB_IMPL_KMS_PIPELINE

int mulib_kms_register(int fd, uint32_t width, uint32_t height, uint32_t format,
                       const mulib_kms_component *parts, size_t n,
                       bool explicit_modifier, uint64_t modifier,
                       uint32_t *fb) {
  if (!width || !height || !format || !parts || !n || n > 4 || !fb ||
      (!explicit_modifier && modifier)) {
    errno = EINVAL;
    return -1;
  }
  for (size_t i = 0; i < n; i++)
    if (!parts[i].handle || !parts[i].pitch) {
      errno = EINVAL;
      return -1;
    }
#if MULIB_GFX_DRM_UAPI
  struct drm_mode_fb_cmd2 q = {0};
  q.width = width;
  q.height = height;
  q.pixel_format = format;
  if (explicit_modifier)
    q.flags = DRM_MODE_FB_MODIFIERS;
  for (size_t i = 0; i < n; i++) {
    q.handles[i] = parts[i].handle;
    q.pitches[i] = parts[i].pitch;
    q.offsets[i] = parts[i].offset;
    q.modifier[i] = modifier;
  }
  if (mulib_drm_kms_ioctl(fd, DRM_IOCTL_MODE_ADDFB2, &q) < 0)
    return -1;
  *fb = q.fb_id;
  return 0;
#else
  (void)fd;
  errno = ENOTSUP;
  return -1;
#endif
}
int mulib_kms_configure(int fd, const mulib_kms_route *r, bool apply) {
  if (!r || !r->connector || !r->crtc || !r->plane || !r->mode_blob || !r->fb ||
      !r->width || !r->height || r->width > 65535 || r->height > 65535) {
    errno = EINVAL;
    return -1;
  }
#if MULIB_GFX_DRM_UAPI
  const struct {
    uint32_t object, type;
    const char *name;
    uint64_t value;
  } fields[] = {
      {r->connector, DRM_MODE_OBJECT_CONNECTOR, "CRTC_ID", r->crtc},
      {r->crtc, DRM_MODE_OBJECT_CRTC, "MODE_ID", r->mode_blob},
      {r->crtc, DRM_MODE_OBJECT_CRTC, "ACTIVE", 1},
      {r->plane, DRM_MODE_OBJECT_PLANE, "CRTC_ID", r->crtc},
      {r->plane, DRM_MODE_OBJECT_PLANE, "FB_ID", r->fb},
      {r->plane, DRM_MODE_OBJECT_PLANE, "SRC_X", 0},
      {r->plane, DRM_MODE_OBJECT_PLANE, "SRC_Y", 0},
      {r->plane, DRM_MODE_OBJECT_PLANE, "SRC_W", (uint64_t)r->width << 16},
      {r->plane, DRM_MODE_OBJECT_PLANE, "SRC_H", (uint64_t)r->height << 16},
      {r->plane, DRM_MODE_OBJECT_PLANE, "CRTC_X", 0},
      {r->plane, DRM_MODE_OBJECT_PLANE, "CRTC_Y", 0},
      {r->plane, DRM_MODE_OBJECT_PLANE, "CRTC_W", r->width},
      {r->plane, DRM_MODE_OBJECT_PLANE, "CRTC_H", r->height}};
  mulib_drm_atomic_t request = {0};
  int status = -1;
  for (size_t i = 0; i < sizeof fields / sizeof fields[0]; i++) {
    uint32_t prop;
    if (mulib_drm_atomic_property_find(fd, fields[i].object, fields[i].type,
                                       fields[i].name, &prop, NULL) < 0 ||
        !mulib_drm_atomic_add(&request, fields[i].object, prop,
                              fields[i].value))
      goto done;
  }
  status = mulib_drm_atomic_test(fd, &request);
  if (!status && apply)
    status =
        mulib_drm_atomic_commit(fd, &request, DRM_MODE_ATOMIC_ALLOW_MODESET, 0);
done:
  {
    int saved = errno;
    mulib_drm_atomic_free(&request);
    errno = saved;
  }
  return status;
#else
  (void)fd;
  (void)apply;
  errno = ENOTSUP;
  return -1;
#endif
}

#endif
#ifdef __cplusplus
}
#endif
#endif
