# geom3-queries

Allocation-free 3D projection, intersection and measurement kernels.

Coordinates, directions, plane offsets and radii must be finite with magnitude at most 1e30. Use ordinary scene scales. These double-precision predicates have no adaptive tolerance or exact arithmetic. Near degeneracies and underflow may lose precision. Results outside the supported coordinate range are rejected. Boolean queries return false for invalid input, undefined results or misses and leave outputs untouched. Pass distinct live output objects.

Normals, axes and ray directions are normalized internally and must be nonzero. Rays include their origin. Barycentric weights correspond to a,b,c respectively and can be negative. Volume is positive for the origin followed by the positive x,y,z basis. Every query takes constant time and space.

## Functions

- plane — Project a point onto the plane through a with normal n.
- reflect — Reflect a vector about a plane with normal n.
- frame — Compute a right-handed tangent frame for a nonzero normal.
- rotate — Rotate a vector around an axis using Rodrigues rotation in radians.
- barycentric — Return barycentric weights of a point projected onto a triangle plane.
- triangle — Find the nearest point on a closed triangle, including collapsed triangles.
- ray_plane — Intersect a forward ray with a plane, rejecting parallel rays.
- ray_sphere — Find the nearest forward sphere hit, including inside exits.
- box — Find the nearest point of an axis-aligned solid box.
- volume — Compute signed tetrahedron volume in cubic units.
- sphere_box — Test intersection of a solid sphere with a closed solid box.

## Standalone example

Define these switches in one translation unit. Build with `cc -std=c11 -Ikernels examples/modules/geom3-queries.c -lm`. All buffers remain caller-owned.

```c
#define MULIB_IMPL_GEOM3_QUERIES
#include "mulib-geom3-queries.h"
#include <assert.h>
int main(void){
mulib_mesh_vec3 o={0,0,0},z={0,0,1},hit;
if(!mulib_q3_ray_sphere(o,z,o,2,&hit))return 1;
assert(hit.z==2);
return 0;
}
```

<!-- manual-reference -->
## Source and build reference

[Manual index](index.md) · [Integration guide](integration.md)

| Resource | Location |
| --- | --- |
| Header | [`kernels/mulib-geom3-queries.h`](../kernels/mulib-geom3-queries.h) |
| Implementation switch | `MULIB_IMPL_GEOM3_QUERIES` |
| Repository-local includes | [mulib-mesh-core](mulib-mesh-core.md) |
| Complete example | [`examples/modules/geom3-queries.c`](../examples/modules/geom3-queries.c) |

The include list includes conditional and implementation-only includes;
it is not a minimal link recipe. Use the example (and any setup header it
includes) for a complete switch configuration. See the integration guide
for dependency placement and platform-specific linking.

Compile the example from the repository root on Linux:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Ikernels examples/modules/geom3-queries.c -pthread -lm -ldl -o mulib-example
```
<!-- /manual-reference -->
