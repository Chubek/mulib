/** @file mulib-geom2-queries.h
 * @brief Allocation-free 2D projection, intersection and measurement kernels.
 */
#ifndef MULIB_GEOM2_QUERIES_H
#define MULIB_GEOM2_QUERIES_H
#include "mulib-geom2-core.h"
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/** Project onto a closed segment, including a zero-length segment. */
bool mulib_q2_segment(mulib_geom2_point p, mulib_geom2_point a,
                      mulib_geom2_point b, mulib_geom2_point *out);
/** Find a unique nonparallel segment crossing, including endpoints. */
bool mulib_q2_crossing(mulib_geom2_point a, mulib_geom2_point b,
                       mulib_geom2_point c, mulib_geom2_point d,
                       mulib_geom2_point *out);
/** Clip a segment to an inclusive axis-aligned rectangle in traversal order. */
bool mulib_q2_clip(mulib_geom2_point a, mulib_geom2_point b,
                   mulib_geom2_box box, mulib_geom2_point *start,
                   mulib_geom2_point *end);
/** Compute the circumcenter of a noncollinear triangle. */
bool mulib_q2_circumcenter(mulib_geom2_point a, mulib_geom2_point b,
                           mulib_geom2_point c, mulib_geom2_point *out);
/** Compute the incenter of a noncollinear triangle. */
bool mulib_q2_incenter(mulib_geom2_point a, mulib_geom2_point b,
                       mulib_geom2_point c, mulib_geom2_point *out);
/** Return signed area and area centroid of a simple polygon. */
bool mulib_q2_moments(const mulib_geom2_point *p, size_t n, double *area,
                      mulib_geom2_point *center);
/** Sample an open polyline by absolute arc length, skipping repeated vertices.
 */
bool mulib_q2_walk(const mulib_geom2_point *p, size_t n, double distance,
                   mulib_geom2_point *out);
/** Compute the tight axis-aligned bounds of a rotated ellipse. */
bool mulib_q2_ellipse(mulib_geom2_point c, double rx, double ry, double radians,
                      mulib_geom2_box *out);
/** Reflect a point about an infinite line through two distinct points. */
bool mulib_q2_reflect(mulib_geom2_point p, mulib_geom2_point a,
                      mulib_geom2_point b, mulib_geom2_point *out);

#ifdef MULIB_IMPL_GEOM2_QUERIES

#include <stdint.h>
static bool mulib_q2ok(mulib_geom2_point p) {
  return fabs(p.x) <= 1e30 && fabs(p.y) <= 1e30;
}
static bool mulib_q2put(mulib_geom2_point *out, double x, double y) {
  mulib_geom2_point p = {x, y};
  if (!mulib_q2ok(p))
    return false;
  *out = p;
  return true;
}
static bool mulib_q2slab(double origin, double d, double a, double b,
                         double *lo, double *hi) {
  if (!d)
    return origin >= a && origin <= b;
  double t = (a - origin) / d, u = (b - origin) / d;
  *lo = fmax(*lo, fmin(t, u));
  *hi = fmin(*hi, fmax(t, u));
  return *lo <= *hi;
}

bool mulib_q2_segment(mulib_geom2_point p, mulib_geom2_point a,
                      mulib_geom2_point b, mulib_geom2_point *out) {
  if (!out || !mulib_q2ok(p) || !mulib_q2ok(a) || !mulib_q2ok(b))
    return false;
  double x = b.x - a.x, y = b.y - a.y, d = x * x + y * y;
  double t = d ? fmin(1, fmax(0, ((p.x - a.x) * x + (p.y - a.y) * y) / d)) : 0;
  return mulib_q2put(out, a.x + x * t, a.y + y * t);
}

bool mulib_q2_crossing(mulib_geom2_point a, mulib_geom2_point b,
                       mulib_geom2_point c, mulib_geom2_point d,
                       mulib_geom2_point *out) {
  if (!out || !mulib_q2ok(a) || !mulib_q2ok(b) || !mulib_q2ok(c) ||
      !mulib_q2ok(d))
    return false;
  double x = b.x - a.x, y = b.y - a.y, u = d.x - c.x, v = d.y - c.y,
         det = x * v - y * u;
  if (det == 0)
    return false;
  double t = ((c.x - a.x) * v - (c.y - a.y) * u) / det,
         s = ((c.x - a.x) * y - (c.y - a.y) * x) / det;
  return t >= 0 && t <= 1 && s >= 0 && s <= 1 &&
         mulib_q2put(out, a.x + t * x, a.y + t * y);
}

bool mulib_q2_clip(mulib_geom2_point a, mulib_geom2_point b,
                   mulib_geom2_box box, mulib_geom2_point *start,
                   mulib_geom2_point *end) {
  if (!start || !end || start == end || !mulib_q2ok(a) || !mulib_q2ok(b) ||
      !mulib_q2ok(box.lo) || !mulib_q2ok(box.hi) || !mulib_geom2_box_valid(box))
    return false;
  double lo = 0, hi = 1, x = b.x - a.x, y = b.y - a.y;
  if (!mulib_q2slab(a.x, x, box.lo.x, box.hi.x, &lo, &hi) ||
      !mulib_q2slab(a.y, y, box.lo.y, box.hi.y, &lo, &hi))
    return false;
  mulib_geom2_point first, last;
  if (!mulib_q2put(&first, a.x + lo * x, a.y + lo * y) ||
      !mulib_q2put(&last, a.x + hi * x, a.y + hi * y))
    return false;
  *start = first;
  *end = last;
  return true;
}

bool mulib_q2_circumcenter(mulib_geom2_point a, mulib_geom2_point b,
                           mulib_geom2_point c, mulib_geom2_point *out) {
  if (!out || !mulib_q2ok(a) || !mulib_q2ok(b) || !mulib_q2ok(c))
    return false;
  double x = b.x - a.x, y = b.y - a.y, u = c.x - a.x, v = c.y - a.y,
         d = 2 * (x * v - y * u), p = x * x + y * y, q = u * u + v * v;
  return d != 0 &&
         mulib_q2put(out, a.x + (p * v - q * y) / d, a.y + (q * x - p * u) / d);
}

bool mulib_q2_incenter(mulib_geom2_point a, mulib_geom2_point b,
                       mulib_geom2_point c, mulib_geom2_point *out) {
  if (!out || !mulib_q2ok(a) || !mulib_q2ok(b) || !mulib_q2ok(c) ||
      !mulib_geom2_orient(a, b, c))
    return false;
  double x = mulib_geom2_distance(b, c), y = mulib_geom2_distance(a, c),
         z = mulib_geom2_distance(a, b);
  return mulib_q2put(out, (a.x * x + b.x * y + c.x * z) / (x + y + z),
                     (a.y * x + b.y * y + c.y * z) / (x + y + z));
}

bool mulib_q2_moments(const mulib_geom2_point *p, size_t n, double *area,
                      mulib_geom2_point *center) {
  if (!p || n < 3 || n > SIZE_MAX / sizeof(*p) || !area || !center ||
      !mulib_q2ok(p[0]))
    return false;
  double sum = 0, x = 0, y = 0;
  for (size_t i = 1; i + 1 < n; i++) {
    if (!mulib_q2ok(p[i]) || !mulib_q2ok(p[i + 1]))
      return false;
    double w = mulib_geom2_orient(p[0], p[i], p[i + 1]);
    sum += w;
    x += w * ((p[i].x - p[0].x) + (p[i + 1].x - p[0].x));
    y += w * ((p[i].y - p[0].y) + (p[i + 1].y - p[0].y));
  }
  if (!sum ||
      !mulib_q2put(center, p[0].x + x / (3 * sum), p[0].y + y / (3 * sum)))
    return false;
  *area = sum / 2;
  return true;
}

bool mulib_q2_walk(const mulib_geom2_point *p, size_t n, double distance,
                   mulib_geom2_point *out) {
  if (!out || !p || !n || n > SIZE_MAX / sizeof(*p) || !isfinite(distance) ||
      distance < 0)
    return false;
  for (size_t i = 0; i < n; i++)
    if (!mulib_q2ok(p[i]))
      return false;
  if (distance == 0) {
    *out = p[0];
    return true;
  }
  for (size_t i = 1; i < n; i++) {
    double len = mulib_geom2_distance(p[i - 1], p[i]);
    if (len && distance <= len) {
      double t = distance / len;
      return mulib_q2put(out, p[i - 1].x + t * (p[i].x - p[i - 1].x),
                         p[i - 1].y + t * (p[i].y - p[i - 1].y));
    }
    distance -= len;
  }
  return false;
}

bool mulib_q2_ellipse(mulib_geom2_point c, double rx, double ry, double radians,
                      mulib_geom2_box *out) {
  if (!out || !mulib_q2ok(c) ||
      !(rx >= 0 && rx <= 1e30 && ry >= 0 && ry <= 1e30) || !isfinite(radians))
    return false;
  double s = sin(radians), t = cos(radians), x = hypot(rx * t, ry * s),
         y = hypot(rx * s, ry * t);
  mulib_geom2_box box = {{c.x - x, c.y - y}, {c.x + x, c.y + y}};
  if (!mulib_q2ok(box.lo) || !mulib_q2ok(box.hi))
    return false;
  *out = box;
  return true;
}

bool mulib_q2_reflect(mulib_geom2_point p, mulib_geom2_point a,
                      mulib_geom2_point b, mulib_geom2_point *out) {
  if (!out || !mulib_q2ok(p) || !mulib_q2ok(a) || !mulib_q2ok(b))
    return false;
  double x = b.x - a.x, y = b.y - a.y, len = hypot(x, y);
  if (!len)
    return false;
  x /= len;
  y /= len;
  double d = 2 * (x * (p.y - a.y) - y * (p.x - a.x));
  return mulib_q2put(out, p.x + d * y, p.y - d * x);
}

#endif
#ifdef __cplusplus
}
#endif
#endif
