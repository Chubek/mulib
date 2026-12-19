# kms-formats

Validate DRM IN_FORMATS blobs and negotiate a preferred fourcc and modifier.

Resolve the plane IN_FORMATS property with mulib_drm_atomic_property_find and pass its nonzero value as the blob ID. Query the length first, impose a local memory limit, then fetch with exactly that size. The kernel can report a different length without copying. In that case the reader returns -1 with EAGAIN and updates length. The reader needs Linux DRM headers. Without them it returns ENOTSUP.

The allocation-free parser accepts the native version 1 layout with disjoint tables and checked 64-bit sliding masks. Supply a live array of preferences in priority order. The first matching choice wins independently of driver ordering. No selection is written on a miss or malformed trailer. A missing blob provides no evidence of explicit modifier support. Bound the preference count for large tables.

## Standalone example

Define these switches in one translation unit. Build with `cc -std=c11 -Ikernels examples/modules/kms-formats.c -lm`. All buffers remain caller-owned.

```c
#define MULIB_IMPL_KMS_FORMATS
#include "mulib-kms-formats.h"
#include <assert.h>
int main(void){
uint32_t words[]={1,0,1,24,1,32,42,0,0,0,0,0,0,0};
uint64_t mask=1;memcpy(words+8,&mask,8);
mulib_kms_format want={42,0},got;
if(mulib_kms_choose(words,sizeof words,&want,1,&got)!=1)return 1;
assert(got.fourcc==42);
return 0;
}
```

<!-- manual-reference -->
## Source and build reference

[Manual index](index.md) · [Integration guide](integration.md)

| Resource | Location |
| --- | --- |
| Header | [`kernels/mulib-kms-formats.h`](../kernels/mulib-kms-formats.h) |
| Implementation switch | `MULIB_IMPL_KMS_FORMATS` |
| Repository-local includes | [mulib-drm-kms](mulib-gfx-drm.md) |
| Complete example | [`examples/modules/kms-formats.c`](../examples/modules/kms-formats.c) |

The include list includes conditional and implementation-only includes;
it is not a minimal link recipe. Use the example (and any setup header it
includes) for a complete switch configuration. See the integration guide
for dependency placement and platform-specific linking.

Compile the example from the repository root on Linux:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Ikernels examples/modules/kms-formats.c -pthread -lm -ldl -o mulib-example
```
<!-- /manual-reference -->
