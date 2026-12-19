/* One local client and one display server sharing a test process.
 * The client publishes pixels through a file descriptor. The server snapshots
 * them with pread, composites the window and returns a pointer event. */
#define _POSIX_C_SOURCE 200809L
#define MULIB_IMPL_DISPLAY_CHANNEL
#define MULIB_IMPL_DISPLAY_LAYERS
#include "mulib-display-channel.h"
#include "mulib-display-layers.h"
#include <stdio.h>
#include <unistd.h>
#if defined(__linux__) && defined(MSG_CMSG_CLOEXEC)
enum { ATTACH = 1, POINTER = 2 };
static int client_attach(int fd) {
  FILE *pixels = tmpfile();
  if (!pixels)
    return -1;
  const uint32_t image[] = {0xffff0000, 0xff00ff00, 0xff0000ff, 0};
  mulib_display_packet request = {1, ATTACH, 42, 2, fileno(pixels), {2, 2}};
  int rc = -1;
  if (fwrite(image, 1, sizeof image, pixels) == sizeof image && !fflush(pixels))
    rc = mulib_display_send(fd, &request);
  fclose(pixels);
  return rc;
}
static int server_frame(int fd) {
  mulib_display_packet request;
  if (mulib_display_receive(fd, &request) || request.fd < 0)
    return -1;
  uint32_t image[4], frame[16];
  bool valid =
      request.object == 1 && request.opcode == ATTACH && request.length == 2 &&
      request.payload[0] == 2 && request.payload[1] == 2 &&
      pread(request.fd, image, sizeof image, 0) == (ssize_t)sizeof image;
  close(request.fd);
  if (!valid)
    return -1;
  mgx_surface dst = {frame, 4, 4, 4, 0, {0, 0, 4, 4}},
              src = {image, 2, 2, 2, 0, {0, 0, 2, 2}};
  mulib_display_layer window = {request.object, &src, 1, 1, 255, false};
  if (!mulib_display_repaint(&dst, dst.clip, 0xff202020, &window, 1))
    return -1;
  int x, y;
  uint32_t id = mulib_display_pick(&window, 1, 2, 1, &x, &y);
  if (!id || frame[6] != 0xff00ff00 || frame[10] != 0xff202020)
    return -1;
  mulib_display_packet reply = {id, POINTER, request.serial,
                                2,  -1,      {(uint8_t)x, (uint8_t)y}};
  return mulib_display_send(fd, &reply);
}
#endif
int main(void) {
#if defined(__linux__) && defined(MSG_CMSG_CLOEXEC)
  int pair[2];
  if (socketpair(AF_UNIX, SOCK_SEQPACKET, 0, pair))
    return 1;
  mulib_display_packet event;
  int failed = client_attach(pair[0]) || server_frame(pair[1]) ||
               mulib_display_receive(pair[0], &event) ||
               event.opcode != POINTER || event.serial != 42 ||
               event.object != 1 || event.length != 2 ||
               event.payload[0] != 1 || event.payload[1] != 0;
  close(pair[0]);
  close(pair[1]);
  if (failed)
    return 1;
  puts("Window 1 received pointer at local (1, 0)");
#else
  puts("SKIP Linux sequenced packets unavailable");
#endif
  return 0;
}
