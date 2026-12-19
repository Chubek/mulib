# render-gles

Submit render-pass operations to a current OpenGL ES 3 context.

Load library/archml/render-gles.am and compile the two strings returned by mulib_pass_shaders. Link once per context. Supply the corresponding gl functions through mulib_pass_gl (use wrappers on platforms with different calling conventions). Bind a complete RGBA8 texture at unit zero and a distinct same-sized RGBA8 framebuffer. Set the viewport to the entire destination, enable all channels and disable depth, stencil, blending, scissor, culling and dithering. No CPU readback is required between passes. Swap textures to chain passes.

mulib_pass_draw checks the ArchML features, operation, function table, program handle, uniform locations and GL errors. It consumes error state and leaves the program and uniforms active. A true result means submission succeeded. Synchronization, context creation, resource lifetimes and restoration of GL state belong to the caller. The example checks source selection without a context. Run tests/run-render-gles.sh on Linux with Mesa EGL and GLES libraries for a full draw and readback.

## Standalone example

Define these switches in one translation unit. Build with `cc -std=c11 -Ikernels examples/modules/render-gles.c -lm`. All buffers remain caller-owned.

```c
#define MULIB_IMPL_PARSEC
#define MULIB_IMPL_ARCHML
#define MULIB_IMPL_RENDER_PASS
#define MULIB_IMPL_RENDER_GLES
#include "mulib-render-gles.h"
#include <assert.h>
int main(void){
static const char profile[]="(archml 1 render-gles\n (target render-gles (bits 32) (endian little)\n   (default-features (ref feature rgba8) (ref feature gles3)))\n (feature rgba8)\n (feature gles3 (requires (ref feature rgba8))))";
mulib_archml_t *p=NULL;
if(mulib_archml_parse(profile,sizeof profile-1,NULL,&p,NULL)!=MULIB_ARCHML_OK)return 1;
const char *v,*f;
if(!mulib_pass_shaders(p,&v,&f))return 1;
assert(*v&&*f);
mulib_archml_destroy(p);
return 0;
}
```

<!-- manual-reference -->
## Source and build reference

[Manual index](index.md) · [Integration guide](integration.md)

| Resource | Location |
| --- | --- |
| Header | [`kernels/mulib-render-gles.h`](../kernels/mulib-render-gles.h) |
| Implementation switch | `MULIB_IMPL_RENDER_GLES` |
| Repository-local includes | [mulib-render-pass](mulib-render-pass.md) |
| Complete example | [`examples/modules/render-gles.c`](../examples/modules/render-gles.c) |

The include list includes conditional and implementation-only includes;
it is not a minimal link recipe. Use the example (and any setup header it
includes) for a complete switch configuration. See the integration guide
for dependency placement and platform-specific linking.

Compile the example from the repository root on Linux:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Ikernels examples/modules/render-gles.c -pthread -lm -ldl -o mulib-example
```
<!-- /manual-reference -->
