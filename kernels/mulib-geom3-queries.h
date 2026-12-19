/** @file mulib-geom3-queries.h
 * @brief Allocation-free 3D projection, intersection and measurement kernels.
 */
#ifndef MULIB_GEOM3_QUERIES_H
#define MULIB_GEOM3_QUERIES_H
#include "mulib-mesh-core.h"
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/** Project a point onto the plane through a with normal n. */
bool mulib_q3_plane(mulib_mesh_vec3 p, mulib_mesh_vec3 a, mulib_mesh_vec3 n,
                    mulib_mesh_vec3 *out);
/** Reflect a vector about a plane with normal n. */
bool mulib_q3_reflect(mulib_mesh_vec3 v, mulib_mesh_vec3 n,
                      mulib_mesh_vec3 *out);
/** Compute a right-handed tangent frame for a nonzero normal. */
bool mulib_q3_frame(mulib_mesh_vec3 n, mulib_mesh_vec3 *t, mulib_mesh_vec3 *b);
/** Rotate a vector around an axis using Rodrigues rotation in radians. */
bool mulib_q3_rotate(mulib_mesh_vec3 v, mulib_mesh_vec3 axis, double angle,
                     mulib_mesh_vec3 *out);
/** Return barycentric weights of a point projected onto a triangle plane. */
bool mulib_q3_barycentric(mulib_mesh_vec3 p, mulib_mesh_vec3 a,
                          mulib_mesh_vec3 b, mulib_mesh_vec3 c,
                          mulib_mesh_vec3 *out);
/** Find the nearest point on a closed triangle, including collapsed triangles.
 */
bool mulib_q3_triangle(mulib_mesh_vec3 p, mulib_mesh_vec3 a, mulib_mesh_vec3 b,
                       mulib_mesh_vec3 c, mulib_mesh_vec3 *out);
/** Intersect a forward ray with a plane, rejecting parallel rays. */
bool mulib_q3_ray_plane(mulib_mesh_vec3 origin, mulib_mesh_vec3 dir,
                        mulib_mesh_vec3 a, mulib_mesh_vec3 n,
                        mulib_mesh_vec3 *out);
/** Find the nearest forward sphere hit, including inside exits. */
bool mulib_q3_ray_sphere(mulib_mesh_vec3 origin, mulib_mesh_vec3 dir,
                         mulib_mesh_vec3 center, double radius,
                         mulib_mesh_vec3 *out);
/** Find the nearest point of an axis-aligned solid box. */
bool mulib_q3_box(mulib_mesh_vec3 p, mulib_mesh_vec3 lo, mulib_mesh_vec3 hi,
                  mulib_mesh_vec3 *out);
/** Compute signed tetrahedron volume in cubic units. */
bool mulib_q3_volume(mulib_mesh_vec3 a, mulib_mesh_vec3 b, mulib_mesh_vec3 c,
                     mulib_mesh_vec3 d, double *out);
/** Test intersection of a solid sphere with a closed solid box. */
bool mulib_q3_sphere_box(mulib_mesh_vec3 center, double radius,
                         mulib_mesh_vec3 lo, mulib_mesh_vec3 hi);

#ifdef MULIB_IMPL_GEOM3_QUERIES

static bool mulib_q3ok(mulib_mesh_vec3 p) {
  return fabs(p.x) <= 1e30 && fabs(p.y) <= 1e30 && fabs(p.z) <= 1e30;
}
static bool mulib_q3put(mulib_mesh_vec3 *out, mulib_mesh_vec3 p) {
  if (!out || !mulib_q3ok(p))
    return false;
  *out = p;
  return true;
}
static bool mulib_q3normal(mulib_mesh_vec3 *n) {
  if (!mulib_q3ok(*n) || !(n->x || n->y || n->z))
    return false;
  *n = mulib_mesh_unit(*n);
  return true;
}

bool mulib_q3_plane(mulib_mesh_vec3 p, mulib_mesh_vec3 a, mulib_mesh_vec3 n,
                    mulib_mesh_vec3 *out) {
  if (!mulib_q3ok(p) || !mulib_q3ok(a) || !mulib_q3normal(&n))
    return false;
  return mulib_q3put(
      out, mulib_mesh_sub(p, mulib_mesh_scale(
                                 n, mulib_mesh_dot(mulib_mesh_sub(p, a), n))));
}

bool mulib_q3_reflect(mulib_mesh_vec3 v, mulib_mesh_vec3 n,
                      mulib_mesh_vec3 *out) {
  if (!mulib_q3ok(v) || !mulib_q3normal(&n))
    return false;
  return mulib_q3put(
      out, mulib_mesh_sub(v, mulib_mesh_scale(n, 2 * mulib_mesh_dot(v, n))));
}

bool mulib_q3_frame(mulib_mesh_vec3 n, mulib_mesh_vec3 *t, mulib_mesh_vec3 *b) {
  if (!t || !b || t == b || !mulib_q3normal(&n))
    return false;
  mulib_mesh_vec3 axis =
      fabs(n.z) < 0.9 ? mulib_mesh_v(0, 0, 1) : mulib_mesh_v(1, 0, 0);
  *t = mulib_mesh_unit(mulib_mesh_cross(axis, n));
  *b = mulib_mesh_cross(n, *t);
  return true;
}

bool mulib_q3_rotate(mulib_mesh_vec3 v, mulib_mesh_vec3 axis, double angle,
                     mulib_mesh_vec3 *out) {
  if (!mulib_q3ok(v) || !mulib_q3normal(&axis) || !isfinite(angle))
    return false;
  double c = cos(angle);
  return mulib_q3put(
      out, mulib_mesh_add(
               mulib_mesh_add(
                   mulib_mesh_scale(v, c),
                   mulib_mesh_scale(mulib_mesh_cross(axis, v), sin(angle))),
               mulib_mesh_scale(axis, (1 - c) * mulib_mesh_dot(v, axis))));
}

bool mulib_q3_barycentric(mulib_mesh_vec3 p, mulib_mesh_vec3 a,
                          mulib_mesh_vec3 b, mulib_mesh_vec3 c,
                          mulib_mesh_vec3 *out) {
  if (!mulib_q3ok(p) || !mulib_q3ok(a) || !mulib_q3ok(b) || !mulib_q3ok(c))
    return false;
  mulib_mesh_vec3 u = mulib_mesh_sub(b, a), v = mulib_mesh_sub(c, a),
                  w = mulib_mesh_sub(p, a), n = mulib_mesh_cross(u, v);
  double d = mulib_mesh_dot(n, n);
  if (!d)
    return false;
  double y = mulib_mesh_dot(mulib_mesh_cross(w, v), n) / d,
         z = mulib_mesh_dot(mulib_mesh_cross(u, w), n) / d;
  return mulib_q3put(out, mulib_mesh_v(1 - y - z, y, z));
}

bool mulib_q3_triangle(mulib_mesh_vec3 p, mulib_mesh_vec3 a, mulib_mesh_vec3 b,
                       mulib_mesh_vec3 c, mulib_mesh_vec3 *out) {
  if (!mulib_q3ok(p) || !mulib_q3ok(a) || !mulib_q3ok(b) || !mulib_q3ok(c))
    return false;
  mulib_mesh_vec3 weights;
  if (mulib_q3_barycentric(p, a, b, c, &weights) && weights.x >= 0 &&
      weights.y >= 0 && weights.z >= 0)
    return mulib_q3put(
        out, mulib_mesh_add(
                 a, mulib_mesh_add(
                        mulib_mesh_scale(mulib_mesh_sub(b, a), weights.y),
                        mulib_mesh_scale(mulib_mesh_sub(c, a), weights.z))));
  mulib_mesh_vec3 corners[3] = {a, b, c}, best = a;
  double distance = mulib_mesh_length(mulib_mesh_sub(p, a));
  for (int i = 0; i < 3; i++) {
    mulib_mesh_vec3 u = corners[i], v = mulib_mesh_sub(corners[(i + 1) % 3], u);
    double d = mulib_mesh_dot(v, v);
    if (!d)
      continue;
    mulib_mesh_vec3 q = mulib_mesh_add(
        u,
        mulib_mesh_scale(
            v, fmax(0, fmin(1, mulib_mesh_dot(mulib_mesh_sub(p, u), v) / d))));
    double l = mulib_mesh_length(mulib_mesh_sub(p, q));
    if (l < distance) {
      distance = l;
      best = q;
    }
  }
  return mulib_q3put(out, best);
}

bool mulib_q3_ray_plane(mulib_mesh_vec3 origin, mulib_mesh_vec3 dir,
                        mulib_mesh_vec3 a, mulib_mesh_vec3 n,
                        mulib_mesh_vec3 *out) {
  if (!mulib_q3ok(origin) || !mulib_q3ok(a) || !mulib_q3normal(&dir) ||
      !mulib_q3normal(&n))
    return false;
  double d = mulib_mesh_dot(dir, n);
  if (!d)
    return false;
  double t = mulib_mesh_dot(mulib_mesh_sub(a, origin), n) / d;
  return t >= 0 && isfinite(t) &&
         mulib_q3put(out, mulib_mesh_add(origin, mulib_mesh_scale(dir, t)));
}

bool mulib_q3_ray_sphere(mulib_mesh_vec3 origin, mulib_mesh_vec3 dir,
                         mulib_mesh_vec3 center, double radius,
                         mulib_mesh_vec3 *out) {
  if (!mulib_q3ok(origin) || !mulib_q3ok(center) || !mulib_q3normal(&dir) ||
      !(radius >= 0 && radius <= 1e30))
    return false;
  mulib_mesh_vec3 v = mulib_mesh_sub(center, origin);
  double t = mulib_mesh_dot(v, dir),
         d = mulib_mesh_length(mulib_mesh_cross(v, dir));
  if (d > radius)
    return false;
  double s = sqrt((radius - d) * (radius + d));
  t = t >= s ? t - s : t + s;
  return t >= 0 &&
         mulib_q3put(out, mulib_mesh_add(origin, mulib_mesh_scale(dir, t)));
}

bool mulib_q3_box(mulib_mesh_vec3 p, mulib_mesh_vec3 lo, mulib_mesh_vec3 hi,
                  mulib_mesh_vec3 *out) {
  if (!mulib_q3ok(p) || !mulib_q3ok(lo) || !mulib_q3ok(hi) || lo.x > hi.x ||
      lo.y > hi.y || lo.z > hi.z)
    return false;
  return mulib_q3put(out, mulib_mesh_v(fmax(lo.x, fmin(hi.x, p.x)),
                                       fmax(lo.y, fmin(hi.y, p.y)),
                                       fmax(lo.z, fmin(hi.z, p.z))));
}

bool mulib_q3_volume(mulib_mesh_vec3 a, mulib_mesh_vec3 b, mulib_mesh_vec3 c,
                     mulib_mesh_vec3 d, double *out) {
  if (!out || !mulib_q3ok(a) || !mulib_q3ok(b) || !mulib_q3ok(c) ||
      !mulib_q3ok(d))
    return false;
  *out = mulib_mesh_dot(
             mulib_mesh_cross(mulib_mesh_sub(b, a), mulib_mesh_sub(c, a)),
             mulib_mesh_sub(d, a)) /
         6;
  return true;
}

bool mulib_q3_sphere_box(mulib_mesh_vec3 center, double radius,
                         mulib_mesh_vec3 lo, mulib_mesh_vec3 hi) {
  mulib_mesh_vec3 nearest;
  return radius >= 0 && radius <= 1e30 &&
         mulib_q3_box(center, lo, hi, &nearest) &&
         mulib_mesh_length(mulib_mesh_sub(center, nearest)) <= radius;
}

#endif
#ifdef __cplusplus
}
#endif
#endif
