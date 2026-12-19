#define MULIB_IMPL_DISPLAY_CHANNEL
#include "mulib-display-channel.h"
#include <assert.h>
int main(void) {
#if defined(__linux__) && defined(MSG_CMSG_CLOEXEC)
  int pair[2];
  if (socketpair(AF_UNIX, SOCK_SEQPACKET, 0, pair))
    return 1;
  mulib_display_packet p = {1, 2, 3, 1, -1, {42}}, q;
  if (mulib_display_send(pair[0], &p) || mulib_display_receive(pair[1], &q))
    return 1;
  assert(q.serial == 3 && q.payload[0] == 42 && q.fd == -1);
  close(pair[0]);
  close(pair[1]);
#endif
  return 0;
}
