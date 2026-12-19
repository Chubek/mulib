# kms-pipeline

Register multi-plane framebuffers and test or apply an atomic KMS output configuration.

Use an existing DRM session. Enable atomic client capability before enumerating compatible planes. Select a connected output, CRTC and primary plane and create a mode blob with mulib_drm_atomic_blob from a drm_mode_modeinfo. Use kms-formats to select a format before registration. Supply one to four live GEM handles on the same DRM file, pitches and offsets in bytes, and a common modifier. Explicit linear is distinct from implicit layout. Driver validation decides format-specific constraints. On success remove the returned framebuffer with mulib_drm_framebuffer_remove after detaching it.

Configure a single full-size output at origin with matching mode and buffer extents up to 65535 per axis. The source rectangle uses unsigned 16.16 units. Existing unrelated planes are untouched. Pass false for a dry run. Passing true always tests before applying, but hotplug can still invalidate a successful test. No session or mode changes occur automatically on close. Save and restore prior state in the host. Destroy the caller-owned mode blob after the commit. Calls return zero or -1 with errno, including ENOTSUP when DRM headers are unavailable.

## Standalone example

Define these switches in one translation unit. Build with `cc -std=c11 -Ikernels examples/modules/kms-pipeline.c -lm`. All buffers remain caller-owned.

```c
#define MULIB_IMPL_KMS_PIPELINE
#include "mulib-kms-pipeline.h"
#include <assert.h>
int main(void){
mulib_kms_route route={1,2,3,4,5,1920,1080};
if(mulib_kms_configure(-1,&route,false)!=-1)return 1;
assert(errno==EBADF||errno==ENOTSUP);
return 0;
}
```

<!-- manual-reference -->
## Source and build reference

[Manual index](index.md) · [Integration guide](integration.md)

| Resource | Location |
| --- | --- |
| Header | [`kernels/mulib-kms-pipeline.h`](../kernels/mulib-kms-pipeline.h) |
| Implementation switch | `MULIB_IMPL_KMS_PIPELINE` |
| Repository-local includes | [mulib-drm-atomic](mulib-gfx-drm.md) |
| Complete example | [`examples/modules/kms-pipeline.c`](../examples/modules/kms-pipeline.c) |

The include list includes conditional and implementation-only includes;
it is not a minimal link recipe. Use the example (and any setup header it
includes) for a complete switch configuration. See the integration guide
for dependency placement and platform-specific linking.

Compile the example from the repository root on Linux:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Ikernels examples/modules/kms-pipeline.c -pthread -lm -ldl -o mulib-example
```
<!-- /manual-reference -->
