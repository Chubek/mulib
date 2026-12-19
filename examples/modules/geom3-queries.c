#define MULIB_IMPL_GEOM3_QUERIES
#include "mulib-geom3-queries.h"
#include <assert.h>
int main(void) {
  mulib_mesh_vec3 o = {0, 0, 0}, z = {0, 0, 1}, hit;
  if (!mulib_q3_ray_sphere(o, z, o, 2, &hit))
    return 1;
  assert(hit.z == 2);
  return 0;
}
