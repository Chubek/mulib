# display-layers

Composite damaged regions and route pointer input through a shared layer stack.

Supply a bottom-to-top array of unique nonzero surface IDs and immutable source views. Each view must reference live native straight-alpha 0xAARRGGBB storage with a word stride. Positions are signed output coordinates. The source clip limits both drawing and input. Opacity ranges from zero to 255. Passthrough layers such as a cursor are drawn but ignored by picking.

Repaint validates all layers and rejects source and destination overlap before writing. It intersects damage with the output clip and rebuilds those pixels against the supplied background. Use the old and new bounds as damage when moving a window. An empty stack clears only the damaged region. Pick scans in reverse and writes optional local coordinates only on a hit. It returns zero on invalid input or a miss. The host owns focus, damage history, object validation and synchronization.

## Standalone example

Define these switches in one translation unit. Build with `cc -std=c11 -Ikernels examples/modules/display-layers.c -lm`. All buffers remain caller-owned.

```c
#define MULIB_IMPL_DISPLAY_LAYERS
#include "mulib-display-layers.h"
#include <assert.h>
int main(void){
uint32_t pixel=0xff112233,screen=0;
mgx_surface src={&pixel,1,1,1,0,{0,0,1,1}},dst={&screen,1,1,1,0,{0,0,1,1}};
mulib_display_layer l={7,&src,0,0,255,false};
if(!mulib_display_repaint(&dst,dst.clip,0,&l,1))return 1;
assert(screen==pixel&&mulib_display_pick(&l,1,0,0,NULL,NULL)==7);
return 0;
}
```

<!-- manual-reference -->
## Source and build reference

[Manual index](index.md) · [Integration guide](integration.md)

| Resource | Location |
| --- | --- |
| Header | [`kernels/mulib-display-layers.h`](../kernels/mulib-display-layers.h) |
| Implementation switch | `MULIB_IMPL_DISPLAY_LAYERS` |
| Repository-local includes | [mulib-glx-surface](mulib-gfx-raster.md) |
| Complete example | [`examples/modules/display-layers.c`](../examples/modules/display-layers.c) |

The include list includes conditional and implementation-only includes;
it is not a minimal link recipe. Use the example (and any setup header it
includes) for a complete switch configuration. See the integration guide
for dependency placement and platform-specific linking.

Compile the example from the repository root on Linux:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Ikernels examples/modules/display-layers.c -pthread -lm -ldl -o mulib-example
```
<!-- /manual-reference -->
