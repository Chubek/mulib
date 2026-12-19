/** @file mulib-display-channel.h
 * @brief Exchange framed display requests and optional descriptors over Unix
 * sequenced packets.
 */
#ifndef MULIB_DISPLAY_CHANNEL_H
#define MULIB_DISPLAY_CHANNEL_H
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#include <stdint.h>
typedef struct {
  uint32_t object, opcode, serial, length;
  int fd;
  uint8_t payload[4096];
} mulib_display_packet;
/** Send one complete request, borrowing packet and optional descriptor. */
int mulib_display_send(int socket_fd, const mulib_display_packet *packet);
/** Receive one request and transfer ownership of its optional descriptor. */
int mulib_display_receive(int socket_fd, mulib_display_packet *packet);

#ifdef MULIB_IMPL_DISPLAY_CHANNEL

#include <errno.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#if defined(__linux__) && defined(MSG_CMSG_CLOEXEC)
static int mulib_display_check_socket(int fd) {
  int type = 0;
  socklen_t len = sizeof type;
  if (getsockopt(fd, SOL_SOCKET, SO_TYPE, &type, &len) < 0)
    return -1;
  if (type != SOCK_SEQPACKET) {
    errno = EPROTOTYPE;
    return -1;
  }
  return 0;
}
static void mulib_display_encode(uint8_t *p, uint32_t value) {
  for (unsigned i = 0; i < 4; i++)
    p[i] = (uint8_t)(value >> (8 * i));
}
static uint32_t mulib_display_decode(const uint8_t *p) {
  uint32_t v = 0;
  for (unsigned i = 0; i < 4; i++)
    v |= (uint32_t)p[i] << (8 * i);
  return v;
}
#endif
int mulib_display_send(int fd, const mulib_display_packet *p) {
  if (!p || !p->object || !p->opcode || p->length > sizeof p->payload ||
      p->fd < -1) {
    errno = EINVAL;
    return -1;
  }
#if defined(__linux__) && defined(MSG_CMSG_CLOEXEC)
  if (mulib_display_check_socket(fd) < 0)
    return -1;
  uint8_t bytes[24 + 4096] = {'M', 'D', 'P', 1};
  mulib_display_encode(bytes + 4, p->object);
  mulib_display_encode(bytes + 8, p->opcode);
  mulib_display_encode(bytes + 12, p->serial);
  mulib_display_encode(bytes + 16, p->length);
  mulib_display_encode(bytes + 20, p->fd >= 0);
  memcpy(bytes + 24, p->payload, p->length);
  struct iovec vec = {bytes, 24 + p->length};
  struct msghdr msg = {0};
  msg.msg_iov = &vec;
  msg.msg_iovlen = 1;
  union {
    max_align_t align;
    unsigned char data[CMSG_SPACE(sizeof(int))];
  } ctrl;
  if (p->fd >= 0) {
    memset(&ctrl, 0, sizeof ctrl);
    msg.msg_control = ctrl.data;
    msg.msg_controllen = sizeof ctrl.data;
    struct cmsghdr *c = CMSG_FIRSTHDR(&msg);
    c->cmsg_level = SOL_SOCKET;
    c->cmsg_type = SCM_RIGHTS;
    c->cmsg_len = CMSG_LEN(sizeof(int));
    memcpy(CMSG_DATA(c), &p->fd, sizeof(int));
  }
  ssize_t n;
  do {
    n = sendmsg(fd, &msg, MSG_NOSIGNAL);
  } while (n < 0 && errno == EINTR);
  if (n < 0)
    return -1;
  if ((size_t)n != vec.iov_len) {
    errno = EIO;
    return -1;
  }
  return 0;
#else
  (void)fd;
  errno = ENOTSUP;
  return -1;
#endif
}
int mulib_display_receive(int fd, mulib_display_packet *out) {
  if (!out) {
    errno = EINVAL;
    return -1;
  }
#if defined(__linux__) && defined(MSG_CMSG_CLOEXEC)
  if (mulib_display_check_socket(fd) < 0)
    return -1;
  uint8_t bytes[24 + 4096];
  struct iovec vec = {bytes, sizeof bytes};
  union {
    max_align_t align;
    unsigned char data[CMSG_SPACE(4 * sizeof(int))];
  } ctrl;
  struct msghdr msg = {0};
  msg.msg_iov = &vec;
  msg.msg_iovlen = 1;
  msg.msg_control = ctrl.data;
  msg.msg_controllen = sizeof ctrl.data;
  ssize_t n;
  do {
    n = recvmsg(fd, &msg, MSG_CMSG_CLOEXEC);
  } while (n < 0 && errno == EINTR);
  if (n < 0)
    return -1;
  int received = -1;
  bool bad = (msg.msg_flags & (MSG_TRUNC | MSG_CTRUNC)) != 0;
  for (struct cmsghdr *c = CMSG_FIRSTHDR(&msg); c; c = CMSG_NXTHDR(&msg, c)) {
    if (c->cmsg_level != SOL_SOCKET || c->cmsg_type != SCM_RIGHTS) {
      bad = true;
      continue;
    }
    size_t size = c->cmsg_len - CMSG_LEN(0);
    for (size_t pos = 0; pos + sizeof(int) <= size; pos += sizeof(int)) {
      int item;
      memcpy(&item, CMSG_DATA(c) + pos, sizeof item);
      if (received >= 0) {
        close(item);
        bad = true;
      } else
        received = item;
    }
  }
  if (bad || n < 24 || memcmp(bytes, "MDP\1", 4) ||
      !mulib_display_decode(bytes + 4) || !mulib_display_decode(bytes + 8) ||
      mulib_display_decode(bytes + 16) != (uint32_t)(n - 24) ||
      mulib_display_decode(bytes + 20) != (uint32_t)(received >= 0)) {
    if (received >= 0)
      close(received);
    errno = n ? EPROTO : ECONNRESET;
    return -1;
  }
  mulib_display_packet p = {0};
  p.object = mulib_display_decode(bytes + 4);
  p.opcode = mulib_display_decode(bytes + 8);
  p.serial = mulib_display_decode(bytes + 12);
  p.length = (uint32_t)(n - 24);
  p.fd = received;
  memcpy(p.payload, bytes + 24, p.length);
  *out = p;
  return 0;
#else
  (void)fd;
  errno = ENOTSUP;
  return -1;
#endif
}

#endif
#ifdef __cplusplus
}
#endif
#endif
