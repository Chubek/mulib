# kms-present

Map XRGB8888 scanout surfaces and track event-driven double buffering.

Initialize each noncopyable buffer with MULIB_KMS_BUFFER_INIT. Create two on one little-endian Linux DRM device, render the initial front and activate it with kms-pipeline. Get a borrowed mgx_surface with mulib_kms_view. Use opaque native 0xffRRGGBB pixels and respect the returned word stride. The high byte is ignored during scanout. Never free a view.

Initialize the queue with the active CRTC, front and back framebuffer IDs and pending zero. Only draw into back while pending is zero. Submit on the same DRM file with a unique nonzero cookie. This uses legacy page flips on an already configured primary plane. Route completion cookies from mulib_drm_pageflip_read to mulib_kms_complete. A rejected submit leaves state unchanged. Do not reuse cookies across outstanding flips or edit queue state during a flip. After completion, repaint the whole recycled back buffer or accumulate all damage since its previous use.

Drain flips and restore or disable the output before dropping buffers. Always call drop on partially initialized buffers too. On failure it retains unfreed resources for retry. Functions other than complete return zero on success or -1 with errno. Calls requiring the DRM UAPI return ENOTSUP if unavailable.

## Standalone example

Define these switches in one translation unit. Build with `cc -std=c11 -Ikernels examples/modules/kms-present.c -lm`. All buffers remain caller-owned.

```c
#define MULIB_IMPL_DRM
#define MULIB_IMPL_KMS_PRESENT
#include "mulib-kms-present.h"
#include <assert.h>
int main(void){
mulib_kms_queue q={9,11,12,45};
if(!mulib_kms_complete(&q,45))return 1;
assert(q.front==12&&q.back==11&&!q.pending);
return 0;
}
```

<!-- manual-reference -->
## Source and build reference

[Manual index](index.md) · [Integration guide](integration.md)

| Resource | Location |
| --- | --- |
| Header | [`kernels/mulib-kms-present.h`](../kernels/mulib-kms-present.h) |
| Implementation switch | `MULIB_IMPL_KMS_PRESENT` |
| Repository-local includes | [mulib-drm-framebuffer](mulib-gfx-drm.md), [mulib-drm-pageflip](mulib-gfx-drm.md), [mulib-drm](mulib-drm.md), [mulib-glx-core](mulib-gfx-raster.md) |
| Complete example | [`examples/modules/kms-present.c`](../examples/modules/kms-present.c) |

The include list includes conditional and implementation-only includes;
it is not a minimal link recipe. Use the example (and any setup header it
includes) for a complete switch configuration. See the integration guide
for dependency placement and platform-specific linking.

Compile the example from the repository root on Linux:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Ikernels examples/modules/kms-present.c -pthread -lm -ldl -o mulib-example
```
<!-- /manual-reference -->
