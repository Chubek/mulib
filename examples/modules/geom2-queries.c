#define MULIB_IMPL_GEOM2_QUERIES
#include "mulib-geom2-queries.h"
#include <assert.h>
int main(void) {
  mulib_geom2_point p[] = {{0, 0}, {3, 0}, {0, 4}}, c;
  double area;
  if (!mulib_q2_moments(p, 3, &area, &c))
    return 1;
  assert(area == 6 && c.x == 1);
  return 0;
}
