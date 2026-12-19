# geom2-queries

Allocation-free 2D projection, intersection and measurement kernels.

Coordinates, directions, plane offsets and radii must be finite with magnitude at most 1e30. Use ordinary scene scales. These double-precision predicates have no adaptive tolerance or exact arithmetic. Near degeneracies and underflow may lose precision. Results outside the supported coordinate range are rejected. Boolean queries return false for invalid input, undefined results or misses and leave outputs untouched. Pass distinct live output objects.

Polygon loops close implicitly. Counterclockwise area is positive in Cartesian coordinates. Supply a simple loop, as self-intersection is not checked. Angles are in radians. Arrays must contain n live points. Linear walks and polygon moments take O(n) time and constant space. Other queries run in constant time.

## Functions

- segment — Project onto a closed segment, including a zero-length segment.
- crossing — Find a unique nonparallel segment crossing, including endpoints.
- clip — Clip a segment to an inclusive axis-aligned rectangle in traversal order.
- circumcenter — Compute the circumcenter of a noncollinear triangle.
- incenter — Compute the incenter of a noncollinear triangle.
- moments — Return signed area and area centroid of a simple polygon.
- walk — Sample an open polyline by absolute arc length, skipping repeated vertices.
- ellipse — Compute the tight axis-aligned bounds of a rotated ellipse.
- reflect — Reflect a point about an infinite line through two distinct points.

## Standalone example

Define these switches in one translation unit. Build with `cc -std=c11 -Ikernels examples/modules/geom2-queries.c -lm`. All buffers remain caller-owned.

```c
#define MULIB_IMPL_GEOM2_QUERIES
#include "mulib-geom2-queries.h"
#include <assert.h>
int main(void){
mulib_geom2_point p[]={{0,0},{3,0},{0,4}},c;
double area;
if(!mulib_q2_moments(p,3,&area,&c))return 1;
assert(area==6&&c.x==1);
return 0;
}
```

<!-- manual-reference -->
## Source and build reference

[Manual index](index.md) · [Integration guide](integration.md)

| Resource | Location |
| --- | --- |
| Header | [`kernels/mulib-geom2-queries.h`](../kernels/mulib-geom2-queries.h) |
| Implementation switch | `MULIB_IMPL_GEOM2_QUERIES` |
| Repository-local includes | [mulib-geom2-core](engineering-kernels.md) |
| Complete example | [`examples/modules/geom2-queries.c`](../examples/modules/geom2-queries.c) |

The include list includes conditional and implementation-only includes;
it is not a minimal link recipe. Use the example (and any setup header it
includes) for a complete switch configuration. See the integration guide
for dependency placement and platform-specific linking.

Compile the example from the repository root on Linux:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Ikernels examples/modules/geom2-queries.c -pthread -lm -ldl -o mulib-example
```
<!-- /manual-reference -->
