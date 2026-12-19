#define MULIB_IMPL_PARSEC
#define MULIB_IMPL_ARCHML
#define MULIB_IMPL_RENDER_PASS
#define MULIB_IMPL_RENDER_GLES
#define MULIB_IMPL_GEOM2_QUERIES
#define MULIB_IMPL_GEOM3_QUERIES
#include "mulib-geom2-queries.h"
#include "mulib-geom3-queries.h"
#include "mulib-render-gles.h"
#include <assert.h>
static void planar(void) {
  mulib_geom2_point p[] = {{0, 0}, {4, 0}, {0, 3}}, a, b, z = {0, 0},
                    q = {2, 2}, bad = {NAN, 0};
  mulib_geom2_box box = {{1, -1}, {3, 1}};
  assert(mulib_q2_segment(q, z, z, &a) && a.x == 0);
  assert(mulib_q2_segment(q, z, p[1], &a) && a.x == 2 && a.y == 0);
  assert(mulib_q2_crossing(z, q, p[1], p[2], &a) &&
         fabs(a.x - 12.0 / 7) < 1e-12);
  assert(!mulib_q2_crossing(z, q, z, q, &a));
  assert(mulib_q2_clip(z, p[1], box, &a, &b) && a.x == 1 && b.x == 3);
  assert(!mulib_q2_clip(z, p[2], box, &a, &b) && a.x == 1 && b.x == 3);
  assert(mulib_q2_circumcenter(z, p[1], p[2], &a) && a.x == 2 && a.y == 1.5);
  assert(!mulib_q2_circumcenter(z, z, q, &a));
  assert(mulib_q2_incenter(z, p[1], p[2], &a) && a.x == 1 && a.y == 1);
  double area;
  assert(mulib_q2_moments(p, 3, &area, &a) && area == 6 && a.y == 1);
  assert(!mulib_q2_moments(NULL, 0, &area, &a));
  assert(mulib_q2_walk(p, 3, 6.5, &a) && a.x == 2 && a.y == 1.5);
  assert(!mulib_q2_walk(p, 3, 10, &a));
  assert(mulib_q2_ellipse(q, 2, 3, 0, &box) && box.lo.x == 0 && box.hi.y == 5);
  assert(mulib_q2_reflect(q, z, p[1], &a) && a.y == -2);
  assert(!mulib_q2_reflect(bad, z, p[1], &a) && a.y == -2);
}
static void spatial(void) {
  mulib_mesh_vec3 o = {0, 0, 0}, x = {1, 0, 0}, y = {0, 1, 0}, z = {0, 0, 1},
                  p = {1, 1, 1}, a, b;
  assert(mulib_q3_plane(p, o, z, &a) && a.z == 0);
  assert(mulib_q3_reflect(p, z, &a) && a.z == -1);
  assert(!mulib_q3_frame(o, &a, &b));
  assert(mulib_q3_frame(z, &a, &b) && mulib_mesh_cross(a, b).z == 1);
  assert(mulib_q3_rotate(x, z, acos(-1) / 2, &a) && fabs(a.y - 1) < 1e-12);
  assert(mulib_q3_barycentric(p, o, x, y, &a) && a.x == -1 && a.y == 1 &&
         a.z == 1);
  assert(mulib_q3_triangle(p, o, x, y, &a) && a.x == 0.5 && a.y == 0.5);
  assert(mulib_q3_triangle(p, o, o, o, &a) && mulib_mesh_length(a) == 0);
  assert(mulib_q3_ray_plane(o, z, p, z, &a) && a.z == 1);
  assert(!mulib_q3_ray_plane(o, y, p, z, &a));
  assert(mulib_q3_ray_sphere(o, z, o, 2, &a) && a.z == 2);
  assert(!mulib_q3_ray_sphere(o, z, x, 0.5, &a) && a.z == 2);
  assert(mulib_q3_box(p, o, x, &a) && a.x == 1 && a.y == 0);
  assert(!mulib_q3_box(o, x, o, &a));
  double volume;
  assert(mulib_q3_volume(o, x, y, z, &volume) && volume == 1.0 / 6);
  assert(mulib_q3_sphere_box(z, 1, o, x) && !mulib_q3_sphere_box(z, 0.9, o, x));
}
static void rendering(void) {
  const char text[] = "(archml 1 custom (target custom (bits 32) (endian "
                      "little) (default-features (ref feature scalar) (ref "
                      "feature rgba8))) (feature scalar) (feature rgba8))";
  mulib_archml_t *cpu = NULL;
  assert(mulib_archml_parse(text, sizeof text - 1, NULL, &cpu, NULL) == 1);
  assert(mulib_pass_device(cpu) == MULIB_PASS_CPU);
  assert(mulib_pass_device(NULL) == MULIB_PASS_INVALID);
  mulib_pass p = {MULIB_PASS_INVERT, 1, 1, 0.5f, 0.5f, 1, 0, 0, 1};
  uint8_t src[] = {0, 128, 255, 255, 64, 16, 128, 0}, dst[8] = {0};
  assert(!mulib_pass_run(cpu, &p, 2, 1, src, 8, dst, 7) && !dst[0]);
  assert(!mulib_pass_run(cpu, &p, 1, 1, src, 8, src + 1, 7));
  assert(!mulib_pass_run(cpu, &p, 0, 1, src, 8, dst, 8));
  assert(!mulib_pass_draw(cpu, &p, NULL, 0));
  assert(mulib_pass_run(cpu, &p, 2, 1, src, 8, dst, 8) && dst[0] == 255 &&
         dst[1] == 127 && dst[2] == 0);
  p.op = MULIB_PASS_MIRROR_X;
  assert(mulib_pass_run(cpu, &p, 2, 1, src, 8, dst, 8) && dst[0] == 64 &&
         dst[3] == 0 && dst[7] == 255);
  p.op = MULIB_PASS_DISK;
  assert(mulib_pass_run(cpu, &p, 1, 1, src, 4, dst, 4) && dst[0] == 255 &&
         dst[1] == 0);
  p.op = MULIB_PASS_GAUSS;
  assert(mulib_pass_run(cpu, &p, 1, 1, src, 4, dst, 4) && !memcmp(dst, src, 4));
  p.a = NAN;
  assert(!mulib_pass_valid(&p));
  mulib_archml_destroy(cpu);
}
int main(void) {
  planar();
  spatial();
  rendering();
  return 0;
}
