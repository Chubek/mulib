# display-channel

Exchange framed display requests and optional descriptors over Unix sequenced packets.

Use connected Linux AF_UNIX SOCK_SEQPACKET sockets. The envelope is specific to this library. Each datagram begins with ASCII MDP and version byte 1 followed by five little-endian uint32 fields for nonzero object ID, nonzero opcode, serial, payload size (0 through 4096) and descriptor count (0 or 1). Payload bytes are application-defined. Supply fd -1 for no descriptor. Avoid other ancillary options such as automatic credential passing on this socket.

Both functions return 0 or -1 with errno. Nonblocking EAGAIN propagates. The sender retains ownership. On success the receiver owns a close-on-exec descriptor when present and must close it before reusing the packet. On malformed or truncated input the decoder closes received rights and leaves output unchanged. Zero-length reads are treated as disconnect. Authenticate peers and validate the object, opcode and descriptor type before use. Platforms lacking Linux MSG_CMSG_CLOEXEC report ENOTSUP.

## Standalone example

Define these switches in one translation unit. Build with `cc -std=c11 -Ikernels examples/modules/display-channel.c -lm`. All buffers remain caller-owned.

```c
#define MULIB_IMPL_DISPLAY_CHANNEL
#include "mulib-display-channel.h"
#include <assert.h>
int main(void){
#if defined(__linux__) && defined(MSG_CMSG_CLOEXEC)
int pair[2];if(socketpair(AF_UNIX,SOCK_SEQPACKET,0,pair))return 1;
mulib_display_packet p={1,2,3,1,-1,{42}},q;
if(mulib_display_send(pair[0],&p)||mulib_display_receive(pair[1],&q))return 1;
assert(q.serial==3&&q.payload[0]==42&&q.fd==-1);
close(pair[0]);close(pair[1]);
#endif
return 0;
}
```

<!-- manual-reference -->
## Source and build reference

[Manual index](index.md) · [Integration guide](integration.md)

| Resource | Location |
| --- | --- |
| Header | [`kernels/mulib-display-channel.h`](../kernels/mulib-display-channel.h) |
| Implementation switch | `MULIB_IMPL_DISPLAY_CHANNEL` |
| Repository-local includes | None |
| Complete example | [`examples/modules/display-channel.c`](../examples/modules/display-channel.c) |

The include list includes conditional and implementation-only includes;
it is not a minimal link recipe. Use the example (and any setup header it
includes) for a complete switch configuration. See the integration guide
for dependency placement and platform-specific linking.

Compile the example from the repository root on Linux:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Ikernels examples/modules/display-channel.c -pthread -lm -ldl -o mulib-example
```
<!-- /manual-reference -->
