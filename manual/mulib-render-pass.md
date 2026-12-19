# render-pass

ArchML dispatch and paired scalar and GLSL ES 3.00 rendering passes.

Load library/archml/render-cpu.am or render-gles.am with mulib_archml_load. The default features must enable rgba8 and exactly one of scalar or gles3 with satisfied dependencies (up to 64 defaults). The description selects a supported execution path. It does not probe hardware. A mismatched entry point returns false before writing.

## Pixel contract

Use separate tightly packed RGBA8 frames, 1 to 65536 pixels per axis subject to size_t and device limits. Coordinates are pixel centers (i+0.5,j+0.5) relative to (cx,cy). Rows follow texture storage order. Neighbors clamp to the edge. RGB is normalized without transfer conversion. Alpha is preserved except for reflections which move all channels. Shapes paint RGB with opacity and a one-pixel coverage ramp on the existing alpha plane. Use opaque input for an opaque canvas. No allocation. The operation and input must stay immutable during execution.

All fields must be initialized. Paint and opacity lie in [0,1]. Other parameters have magnitude at most 65536. Shape dimensions are nonnegative, sphere radius and gamma at least 0.0001, exposure within 64 stops, posterization intervals integral. CPU and GPU floating point can differ near thresholds.

## Operations

| Enum suffix | Meaning |
|---|---|
| COPY | Identity |
| INVERT | Negative |
| GRAY | Rec.709 luma |
| THRESHOLD | Binary luma cutoff a |
| SATURATE | Saturation factor a |
| CONTRAST | Contrast about midgray |
| EXPOSE | Exposure in stops |
| REINHARD | Reinhard mapping |
| GAMMA | Positive power a |
| PREMULTIPLY | Multiply RGB by coverage |
| UNPREMULTIPLY | Recover straight color |
| POSTERIZE | Round to a intervals, a >= 1 |
| SOLARIZE | Invert above a |
| TINT | Multiply by paint |
| SCREEN | Screen with paint |
| OVERLAY | Overlay paint |
| SOFTMASK | Radial vignette, inverse radius a |
| BOX | 3 by 3 average |
| GAUSS | Binomial blur |
| SHARPEN | Four-neighbor unsharp |
| LAPLACE | Absolute Laplacian |
| SOBEL | Sobel magnitude |
| EMBOSS | Diagonal relief |
| DILATE | Cross maximum |
| ERODE | Cross minimum |
| MIRROR_X | Reflect horizontally |
| MIRROR_Y | Reflect vertically |
| DISK | Disk radius a |
| RING | Ring radius a, half width b |
| BOX_FILL | Box half extents a,b |
| DIAMOND | Diamond radius a |
| CAPSULE | Horizontal segment half length a, radius b |
| CROSS | Cross with arm length a and half width b |
| SPHERE | Orthographic sphere radius a with headlight |

## OpenGL ES

Use render-gles for submission or compile the returned static sources yourself. Bind image0 as a normalized RGBA8 sampler, op as int, param as (a,b,cx,cy), ink as (red,green,blue,opacity). Use a zero-origin matching viewport and draw three vertices starting at zero. No vertex attributes are needed.

## Standalone example

Define these switches in one translation unit. Build with `cc -std=c11 -Ikernels examples/modules/render-pass.c -lm`. All buffers remain caller-owned.

```c
#define MULIB_IMPL_PARSEC
#define MULIB_IMPL_ARCHML
#define MULIB_IMPL_RENDER_PASS
#include "mulib-render-pass.h"
#include <assert.h>
int main(void){
static const char profile[]="(archml 1 render-cpu\n (target render-cpu (bits 32) (endian little)\n   (default-features (ref feature rgba8) (ref feature scalar)))\n (feature rgba8)\n (feature scalar (requires (ref feature rgba8))))";
mulib_archml_t *p=NULL;
if(mulib_archml_parse(profile,sizeof profile-1,NULL,&p,NULL)!=MULIB_ARCHML_OK)return 1;
mulib_pass pass={MULIB_PASS_INVERT,0,0,0,0,0,0,0,0};
uint8_t in[4]={1,2,3,255},out[4];
if(!mulib_pass_run(p,&pass,1,1,in,4,out,4))return 1;
assert(out[0]==254);
mulib_archml_destroy(p);
return 0;
}
```

<!-- manual-reference -->
## Source and build reference

[Manual index](index.md) · [Integration guide](integration.md)

| Resource | Location |
| --- | --- |
| Header | [`kernels/mulib-render-pass.h`](../kernels/mulib-render-pass.h) |
| Implementation switch | `MULIB_IMPL_RENDER_PASS` |
| Repository-local includes | [mulib-archml](mulib-archml.md) |
| Complete example | [`examples/modules/render-pass.c`](../examples/modules/render-pass.c) |

The include list includes conditional and implementation-only includes;
it is not a minimal link recipe. Use the example (and any setup header it
includes) for a complete switch configuration. See the integration guide
for dependency placement and platform-specific linking.

Compile the example from the repository root on Linux:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Ikernels examples/modules/render-pass.c -pthread -lm -ldl -o mulib-example
```
<!-- /manual-reference -->
