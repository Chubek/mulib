/** @file mulib-kms-formats.h
 * @brief Validate DRM IN_FORMATS blobs and negotiate a preferred fourcc and
 * modifier.
 */
#ifndef MULIB_KMS_FORMATS_H
#define MULIB_KMS_FORMATS_H
#include "mulib-drm-kms.h"
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
  uint32_t fourcc;
  uint64_t modifier;
} mulib_kms_format;
/** Return 1 on match, 0 on miss or -1 on invalid input. Native endian,
 * unaligned data allowed. */
int mulib_kms_choose(const void *blob, size_t bytes,
                     const mulib_kms_format *preferences, size_t count,
                     mulib_kms_format *out);
/** Read a DRM property blob into caller storage. NULL with zero capacity
 * queries length. */
int mulib_kms_blob_read(int fd, uint32_t id, void *data, size_t capacity,
                        size_t *length);

#ifdef MULIB_IMPL_KMS_FORMATS

static int mulib_kms_fmt_error(int e) {
  errno = e;
  return -1;
}
int mulib_kms_blob_read(int fd, uint32_t id, void *data, size_t capacity,
                        size_t *length) {
  if (!id || !length || (!data && capacity) || capacity > UINT32_MAX)
    return mulib_kms_fmt_error(EINVAL);
#if MULIB_GFX_DRM_UAPI
  struct drm_mode_get_blob q = {0};
  q.blob_id = id;
  q.data = (uintptr_t)data;
  q.length = (uint32_t)capacity;
  if (mulib_drm_kms_ioctl(fd, DRM_IOCTL_MODE_GETPROPBLOB, &q) < 0)
    return -1;
  *length = q.length;
  if (data && q.length != capacity)
    return mulib_kms_fmt_error(EAGAIN);
  return 0;
#else
  (void)fd;
  return mulib_kms_fmt_error(ENOTSUP);
#endif
}
int mulib_kms_choose(const void *blob, size_t bytes,
                     const mulib_kms_format *preferences, size_t count,
                     mulib_kms_format *out) {
  uint32_t header[6];
  const unsigned char *p = blob;
  if (!p || !out || (!preferences && count) || bytes < sizeof header)
    return mulib_kms_fmt_error(EINVAL);
  memcpy(header, p, sizeof header);
  size_t nf = header[2], f = header[3], nm = header[4], m = header[5];
  if (header[0] != 1 || header[1] || f < 24 || m < 24 || f > bytes ||
      m > bytes || nf > (bytes - f) / 4 || nm > (bytes - m) / 24 ||
      (nf && nm && f < m + nm * 24 && m < f + nf * 4))
    return mulib_kms_fmt_error(EPROTO);
  size_t best = count;
  for (size_t j = 0; j < nm; j++) {
    const unsigned char *entry = p + m + j * 24;
    uint64_t bits, modifier;
    uint32_t offset, pad;
    memcpy(&bits, entry, 8);
    memcpy(&offset, entry + 8, 4);
    memcpy(&pad, entry + 12, 4);
    memcpy(&modifier, entry + 16, 8);
    if (pad || offset > nf || (nf - offset < 64 && (bits >> (nf - offset))))
      return mulib_kms_fmt_error(EPROTO);
    for (unsigned k = 0; bits; k++, bits >>= 1) {
      if (!(bits & 1))
        continue;
      uint32_t format;
      memcpy(&format, p + f + ((size_t)offset + k) * 4, 4);
      for (size_t i = 0; i < best; i++)
        if (preferences[i].modifier == modifier &&
            preferences[i].fourcc == format) {
          best = i;
          break;
        }
    }
  }
  if (best == count)
    return 0;
  *out = preferences[best];
  return 1;
}

#endif
#ifdef __cplusplus
}
#endif
#endif
