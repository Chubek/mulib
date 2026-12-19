#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#define MULIB_DRM_IOCTL(fd, op, arg) driver(fd, op, arg)
static int driver(int, unsigned long, void *);
#include "mulib-drm-kms.h"
#define MULIB_IMPL_DRM
#define MULIB_IMPL_KMS_FORMATS
#define MULIB_IMPL_KMS_PIPELINE
#define MULIB_IMPL_KMS_PRESENT
#define MULIB_IMPL_DISPLAY_LAYERS
#define MULIB_IMPL_DISPLAY_CHANNEL
#include "mulib-display-channel.h"
#include "mulib-display-layers.h"
#include "mulib-kms-formats.h"
#include "mulib-kms-pipeline.h"
#include "mulib-kms-present.h"
static void formats(void) {
  uint32_t blob[] = {1, 0, 2, 24, 1, 32, 12, 34, 0, 0, 0, 0, 0, 0};
  uint64_t bits = 3;
  memcpy(blob + 8, &bits, 8);
  unsigned char unaligned[sizeof blob + 1];
  memcpy(unaligned + 1, blob, sizeof blob);
  mulib_kms_format pref[] = {{34, 0}, {12, 0}}, out = {0, 0};
  assert(mulib_kms_choose(unaligned + 1, sizeof blob, pref, 2, &out) == 1 &&
         out.fourcc == 34);
  assert(!mulib_kms_choose(blob, sizeof blob, NULL, 0, &out));
  for (size_t n = 0; n < sizeof blob; n++)
    assert(mulib_kms_choose(blob, n, pref, 2, &out) == -1);
  blob[10] = 1;
  assert(mulib_kms_choose(blob, sizeof blob, pref, 2, &out) == -1 &&
         out.fourcc == 34);
  blob[10] = 0;
  blob[5] = 24;
  assert(mulib_kms_choose(blob, sizeof blob, pref, 2, &out) == -1);
}
static void layers(void) {
  uint32_t pixels[6] = {0}, sprite[] = {0xffff0000, 0, 0xff00ff00, 0xffffffff};
  mgx_surface dst = {pixels, 3, 3, 2, 0, {0, 0, 3, 2}},
              src = {sprite, 2, 2, 2, 0, {0, 0, 2, 2}};
  mulib_display_layer stack[] = {{4, &src, -1, 0, 255, false},
                                 {8, &src, 0, 0, 255, false}};
  assert(mulib_display_repaint(&dst, (mgx_rect){0, 0, 2, 2}, 0xff000000, stack,
                               2));
  assert(pixels[0] == sprite[0] && pixels[1] == 0xff000000 && pixels[2] == 0);
  int x, y;
  assert(mulib_display_pick(stack, 2, 0, 1, &x, &y) == 8 && x == 0 && y == 1);
  stack[1].passthrough = true;
  assert(mulib_display_pick(stack, 2, 0, 1, &x, &y) == 4 && x == 1 && y == 1);
  assert(!mulib_display_pick(stack, 2, 0, 0, NULL, NULL));
  stack[1].source = &dst;
  assert(!mulib_display_repaint(&dst, dst.clip, 0, stack, 2) &&
         pixels[0] == sprite[0]);
  stack[1].source = &src;
  stack[1].x = INT_MIN;
  assert(mulib_display_repaint(&dst, dst.clip, 0, stack, 2));
  assert(mulib_display_repaint(&dst, dst.clip, 0, NULL, 0) && !pixels[0]);
}
static void channel(void) {
#if defined(__linux__) && defined(MSG_CMSG_CLOEXEC)
  int pair[2], pipefd[2];
  assert(!socketpair(AF_UNIX, SOCK_SEQPACKET, 0, pair) && !pipe(pipefd));
  mulib_display_packet p = {1, 2, 3, 4096, pipefd[0], {7}}, q;
  p.payload[4095] = 42;
  assert(!mulib_display_send(pair[0], &p) &&
         !mulib_display_receive(pair[1], &q));
  assert(q.fd >= 0 && q.fd != p.fd && q.payload[4095] == 42 && q.serial == 3);
  assert(fcntl(q.fd, F_GETFD) == FD_CLOEXEC);
  close(p.fd);
  assert(write(pipefd[1], "Z", 1) == 1);
  char c;
  assert(read(q.fd, &c, 1) == 1 && c == 'Z');
  close(q.fd);
  close(pipefd[1]);
  q.fd = -1;
  assert(send(pair[0], "bad", 3, 0) == 3);
  assert(mulib_display_receive(pair[1], &q) < 0 && errno == EPROTO &&
         q.serial == 3);
  p.length = 4097;
  assert(mulib_display_send(pair[0], &p) < 0);
  close(pair[0]);
  assert(mulib_display_receive(pair[1], &q) < 0 && errno == ECONNRESET);
  close(pair[1]);
#endif
}
#if MULIB_GFX_DRM_UAPI
static int tests, applied, reject, removed, destroyed;
static int driver(int fd, unsigned long op, void *arg) {
  assert(fd >= 0);
  if (op == DRM_IOCTL_MODE_CREATE_DUMB) {
    mulib_drm_create_request_t *r = arg;
    r->handle = 5;
    r->pitch = 16;
    r->size = 32;
  } else if (op == DRM_IOCTL_MODE_MAP_DUMB) {
    mulib_drm_map_request_t *r = arg;
    r->offset = 0;
  } else if (op == DRM_IOCTL_MODE_DESTROY_DUMB) {
    destroyed++;
  } else if (op == DRM_IOCTL_MODE_ADDFB2) {
    struct drm_mode_fb_cmd2 *r = arg;
    if (r->flags) {
      assert(r->handles[1] == 6 && r->modifier[1] == 13 &&
             r->offsets[1] == 128);
    } else
      assert(r->pixel_format == DRM_FORMAT_XRGB8888 && r->pitches[0] == 16);
    r->fb_id = 77;
  } else if (op == DRM_IOCTL_MODE_RMFB) {
    assert(*(uint32_t *)arg == 77);
    removed++;
  } else if (op == DRM_IOCTL_MODE_PAGE_FLIP) {
    struct drm_mode_crtc_page_flip *r = arg;
    assert(r->fb_id == 77 && r->user_data == 24);
  } else if (op == DRM_IOCTL_MODE_OBJ_GETPROPERTIES) {
    struct drm_mode_obj_get_properties *r = arg;
    uint32_t *ids = (void *)(uintptr_t)r->props_ptr;
    static const unsigned counts[] = {0, 1, 2, 10}, base[] = {0, 1, 2, 4};
    assert(r->obj_id >= 1 && r->obj_id <= 3);
    r->count_props = counts[r->obj_id];
    if (ids)
      for (unsigned i = 0; i < r->count_props; i++)
        ids[i] = base[r->obj_id] + i;
  } else if (op == DRM_IOCTL_MODE_GETPROPERTY) {
    struct drm_mode_get_property *r = arg;
    const char *names[] = {"",       "CRTC_ID", "MODE_ID", "ACTIVE", "CRTC_ID",
                           "FB_ID",  "SRC_X",   "SRC_Y",   "SRC_W",  "SRC_H",
                           "CRTC_X", "CRTC_Y",  "CRTC_W",  "CRTC_H"};
    assert(r->prop_id <= 13);
    strcpy(r->name, names[r->prop_id]);
  } else if (op == DRM_IOCTL_MODE_ATOMIC) {
    struct drm_mode_atomic *r = arg;
    const uint64_t *v = (void *)(uintptr_t)r->prop_values_ptr;
    assert(r->count_objs == 3 && v[4] == 77 && v[7] == (3u << 16) &&
           v[8] == (2u << 16) && v[11] == 3);
    if (r->flags & DRM_MODE_ATOMIC_TEST_ONLY) {
      tests++;
      if (reject) {
        errno = EINVAL;
        return -1;
      }
    } else
      applied++;
  } else if (op == DRM_IOCTL_MODE_GETPROPBLOB) {
    struct drm_mode_get_blob *r = arg;
    if (r->length == 4)
      memcpy((void *)(uintptr_t)r->data, "test", 4);
    r->length = 4;
  } else
    assert(0);
  return 0;
}
static void pipeline(void) {
  FILE *f = tmpfile();
  assert(f);
  int fd = fileno(f);
  assert(!ftruncate(fd, 32));
  mulib_drm_device_t device = {fd};
  mulib_kms_buffer buffer = MULIB_KMS_BUFFER_INIT;
  assert(!mulib_kms_buffer_create(&device, 3, 2, &buffer) && buffer.fb == 77);
  mgx_surface view;
  assert(!mulib_kms_view(&buffer, &view) && view.stride == 4);
  assert(mulib_display_repaint(&view, view.clip, 0xffabcdef, NULL, 0));
  uint32_t word;
  assert(pread(fd, &word, 4, 16) == 4 && word == 0xffabcdef);
  mulib_kms_route route = {1, 2, 3, 4, 77, 3, 2};
  reject = 1;
  assert(mulib_kms_configure(fd, &route, true) < 0 && tests == 1 && !applied);
  reject = 0;
  assert(!mulib_kms_configure(fd, &route, false) && tests == 2 && !applied);
  assert(!mulib_kms_configure(fd, &route, true) && tests == 3 && applied == 1);
  mulib_kms_queue queue = {2, 76, 77, 0};
  assert(!mulib_kms_submit(fd, &queue, 24) && queue.pending == 24);
  assert(mulib_kms_submit(fd, &queue, 25) < 0 && errno == EBUSY);
  assert(!mulib_kms_complete(&queue, 25) && queue.front == 76);
  assert(mulib_kms_complete(&queue, 24) && queue.front == 77 &&
         queue.back == 76);
  assert(!mulib_kms_complete(&queue, 24));
  mulib_kms_component parts[] = {{5, 8, 0}, {6, 8, 128}};
  uint32_t fb;
  assert(
      !mulib_kms_register(fd, 8, 8, DRM_FORMAT_NV12, parts, 2, true, 13, &fb) &&
      fb == 77);
  char bytes[4];
  size_t n;
  assert(!mulib_kms_blob_read(fd, 1, NULL, 0, &n) && n == 4);
  assert(mulib_kms_blob_read(fd, 1, bytes, 2, &n) < 0 && errno == EAGAIN);
  assert(!mulib_kms_blob_read(fd, 1, bytes, 4, &n) &&
         !memcmp(bytes, "test", 4));
  assert(!mulib_kms_drop(&buffer) && !mulib_kms_drop(&buffer) && removed == 1 &&
         destroyed == 1);
  fclose(f);
}
#else
static int driver(int fd, unsigned long op, void *arg) {
  (void)fd;
  (void)op;
  (void)arg;
  errno = ENOTSUP;
  return -1;
}
static void pipeline(void) {
  mulib_kms_route route = {1, 2, 3, 4, 5, 6, 7};
  assert(mulib_kms_configure(0, &route, false) < 0 && errno == ENOTSUP);
}
#endif
int main(void) {
  formats();
  layers();
  channel();
  pipeline();
  return 0;
}
